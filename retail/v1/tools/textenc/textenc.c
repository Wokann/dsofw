#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Keys are Unicode characters or named glyphs. Values use storage byte order.
 * 键是单个字符或命名字形，值按固件中的字节顺序记录。 */
typedef struct {
    char *key;
    unsigned char *bytes;
    size_t count;
} Entry;

typedef struct {
    Entry *entries;
    size_t count, capacity;
    int width;
} Map;

static const char *file;
static unsigned line;

static void fail(const char *message)
{
    fprintf(stderr, "%s:%u: %s\n", file, line, message);
    exit(EXIT_FAILURE);
}

static void *resize(void *p, size_t size)
{
    p = realloc(p, size);
    if (!p)
        fail("out of memory");
    return p;
}

static char *load(const char *name)
{
    file = name;
    line = 1;
    FILE *in = fopen(name, "rb");
    if (!in || fseek(in, 0, SEEK_END))
        fail("cannot open input");
    long len = ftell(in);
    if (len < 0)
        fail("cannot read input size");
    rewind(in);
    char *data = resize(NULL, (size_t)len + 1);
    if (fread(data, 1, len, in) != (size_t)len || fclose(in))
        fail("cannot read input");
    data[len] = 0;
    return data;
}

static int hex(int c)
{
    if ('0' <= c && c <= '9') return c - '0';
    if ('A' <= c && c <= 'F') return c - 'A' + 10;
    if ('a' <= c && c <= 'f') return c - 'a' + 10;
    fail("expected hexadecimal digit");
    return 0;
}

static char *space(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    return s;
}

/* Decode the quoted literal in place. / 原位解析引号内的转义字符。 */
static char *literal(char *src, char **dest)
{
    char quote = *src++;
    char *p = *dest;
    while (*src && *src != quote) {
        if (*src != '\\') {
            *p++ = *src++;
            continue;
        }
        src++;
        if (*src == 'u' || *src == 'U' || *src == 'x') {
            int digits = *src == 'u' ? 4 : *src == 'U' ? 8 : 2;
            uint32_t c = 0;
            src++;
            while (digits--)
                c = (c << 4) | hex(*src++);
            if (!c || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
                fail("invalid Unicode escape");
            if (c < 128) {
                *p++ = (char)c;
            } else {
                int n = c < 0x800 ? 1 : c < 0x10000 ? 2 : 3;
                *p++ = (char)((n == 1 ? 0xc0 : n == 2 ? 0xe0 : 0xf0) | (c >> (6 * n)));
                while (n--)
                    *p++ = (char)(0x80 | ((c >> (6 * n)) & 63));
            }
        } else {
            const char *esc = "abfnrtv\\\"'?", *match = strchr(esc, *src);
            if (!*src || !match)
                fail("unsupported escape");
            *p++ = "\a\b\f\n\r\t\v\\\"'?"[match - esc];
            src++;
        }
    }
    if (!*src)
        fail("unterminated literal");
    *dest = p;
    return src + 1;
}

static size_t token(const char *p)
{
    if (*p == '{') {
        size_t n = strspn(p + 1, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_+");
        if (n && p[n + 1] == '}')
            return n + 2;
    }
    size_t n = 1;
    while (((unsigned char)p[n] & 0xc0) == 0x80)
        n++;
    return n;
}

static int compare(const void *a, const void *b)
{
    return strcmp(((const Entry *)a)->key, ((const Entry *)b)->key);
}

static const Entry *lookup(const Map *map, char *key)
{
    Entry item = {key, NULL, 0};
    const Entry *found = bsearch(&item, map->entries, map->count, sizeof(item), compare);
    if (!found) {
        fprintf(stderr, "%s:%u: unmapped character %s\n", file, line, key);
        exit(EXIT_FAILURE);
    }
    return found;
}

static Map read_map(char *data, int width)
{
    Map map = {NULL, 0, 0, width};
    for (char *next; *data; data = next, line++) {
        next = strchr(data, '\n');
        if (next)
            *next++ = 0;
        else
            next = data + strlen(data);
        char *p = space(data);
        if (!*p || *p == '#')
            continue;
        if (*p != '"' && *p != '\'')
            fail("expected quoted key");
        char *key = p, *end = p;
        p = space(literal(p, &end));
        *end = 0;
        if (!*key || token(key) != strlen(key) || *p++ != '=')
            fail("invalid key");
        unsigned char *bytes = (unsigned char *)p;
        size_t count = 0;
        while (*(p = space(p))) {
            int hi = hex(*p++);
            bytes[count++] = (unsigned char)(hi * 16 + hex(*p++));
        }
        if (!count || count % width)
            fail("invalid encoding length");
        if (map.count == map.capacity) {
            map.capacity = map.capacity ? 2 * map.capacity : 256;
            map.entries = resize(map.entries, map.capacity * sizeof(Entry));
        }
        map.entries[map.count++] = (Entry){key, bytes, count};
    }
    if (!map.count)
        fail("empty character map");
    qsort(map.entries, map.count, sizeof(Entry), compare);
    for (size_t i = 1; i < map.count; i++)
        if (!compare(&map.entries[i - 1], &map.entries[i]))
            fail("duplicate key");
    const Entry *nul = lookup(&map, "{NUL}");
    if (nul->count != (size_t)width || memcmp(nul->bytes, "\0\0", width))
        fail("invalid {NUL}");
    return map;
}

enum Kind { UTF8, UTF16, CHAR16, UNITS16, OTHER };

static void encode(FILE *out, const Map *map, enum Kind kind, char *p)
{
    unsigned count = 0;
    if (kind == UTF8) fputc('"', out);
    if (kind == UTF16) fputs("L\"", out);
    if (kind == UNITS16) fputs("{ ", out);
    while (*p) {
        size_t n = token(p);
        char saved = p[n];
        p[n] = 0;
        const Entry *entry = lookup(map, p);
        p[n] = saved;
        for (size_t i = 0; i < entry->count; i += map->width) {
            unsigned value = entry->bytes[i];
            if (map->width == 2)
                value |= (unsigned)entry->bytes[i + 1] << 8;
            if (kind == UTF8 || kind == UTF16)
                fprintf(out, "\\x%0*X", map->width * 2, value);
            else
                fprintf(out, "%s0x%04X", count ? ", " : "", value);
            count++;
        }
        p += n;
    }
    if (kind == CHAR16 && count != 1)
        fail("expected one UTF-16 unit");
    if (kind == UNITS16) fputs(" }", out);
    if (kind == UTF8 || kind == UTF16) fputc('"', out);
}

/* Keep comments, regular literals and preprocessor line markers intact.
 * 跳过注释、普通字面量和预处理行标记，只转换文本指令。 */
static void translate(FILE *out, char *src, const Map *bytes, const Map *wide)
{
    static const char *names[] = {"UTF8", "UTF16", "CHAR16", "UNITS16"};
    char *start = src;
    while (*src) {
        if (!strncmp(src, "//", 2)) {
            src += strcspn(src, "\n");
        } else if (!strncmp(src, "/*", 2)) {
            char *end = strstr(src + 2, "*/");
            if (!end) fail("unterminated comment");
            while (src < end + 2)
                line += *src++ == '\n';
        } else if (*src == '"' || *src == '\'') {
            char quote = *src++;
            while (*src && *src != quote) {
                if (*src == '\\' && src[1]) src++;
                line += *src++ == '\n';
            }
            if (*src) src++;
        } else if (isalnum((unsigned char)*src) || *src == '_') {
            char *id = src++;
            while (isalnum((unsigned char)*src) || *src == '_')
                src++;
            enum Kind kind;
            for (kind = UTF8; kind < OTHER; kind++)
                if (strlen(names[kind]) == (size_t)(src - id) &&
                    !memcmp(names[kind], id, src - id))
                    break;
            if (kind == OTHER)
                continue;
            char *p = space(src);
            if (*p != '(' || *(p = space(p + 1)) != '"')
                continue;
            fwrite(start, 1, id - start, out);
            char *end = id;
            do {
                p = space(literal(p, &end));
            } while (*p == '"');
            if (*p != ')') fail("expected closing parenthesis");
            *end = 0;
            encode(out, kind == UTF8 ? bytes : wide, kind, id);
            start = src = p + 1;
        } else {
            line += *src++ == '\n';
        }
    }
    fwrite(start, 1, src - start, out);
}

int main(int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "Usage: textenc input.i output.c charmap_utf8.txt charmap_utf16.txt\n");
        return 1;
    }
    char *a = load(argv[3]);
    Map bytes = read_map(a, 1);
    char *b = load(argv[4]);
    Map wide = read_map(b, 2);
    char *source = load(argv[1]);
    FILE *out = fopen(argv[2], "wb");
    if (!out)
        fail("cannot open output");
    translate(out, source, &bytes, &wide);
    int error = ferror(out);
    if (fclose(out) || error)
        fail("cannot write output");
    free(source);
    free(bytes.entries);
    free(wide.entries);
    free(a);
    free(b);
    return 0;
}

