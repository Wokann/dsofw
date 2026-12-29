#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned address;
    char name[256];
    int duplicate;
} Symbol;

static Symbol *symbols;
static size_t count, capacity;

static int read_map(const char *path)
{
    char line[1024];
    size_t start = count;
    FILE *map = fopen(path, "r");
    if (!map) {
        perror(path);
        return 0;
    }
    while (fgets(line, sizeof(line), map)) {
        unsigned address;
        char name[256];
        /* MWLD lists object symbols and linker labels separately.
         * MWLD 分别列出对象符号和链接脚本定义的标签。 */
        if (sscanf(line, "#>%x %255s", &address, name) != 2 &&
            sscanf(line, " %x %*x .%*s %255s", &address, name) != 2)
            continue;
        /* Exclude file offsets, sizes and assembler markers.
         * 跳过文件偏移、长度和汇编器内部标记。 */
        if (address < 0x01000000 || strchr(".$@", name[0]))
            continue;
        if (count == capacity) {
            size_t next = capacity ? capacity * 2 : 1024;
            Symbol *p = realloc(symbols, next * sizeof(*p));
            if (!p) {
                perror("realloc");
                fclose(map);
                return 0;
            }
            symbols = p;
            capacity = next;
        }
        symbols[count].address = address;
        strcpy(symbols[count].name, name);
        symbols[count++].duplicate = 0;
    }
    int failed = ferror(map);
    if (fclose(map) || failed || start == count) {
        fprintf(stderr, "%s: cannot read MWLD symbols\n", path);
        return 0;
    }
    return 1;
}

static int by_name(const void *a, const void *b)
{
    return strcmp(((const Symbol *)a)->name, ((const Symbol *)b)->name);
}

static int by_address(const void *a, const void *b)
{
    unsigned x = ((const Symbol *)a)->address, y = ((const Symbol *)b)->address;
    return x == y ? by_name(a, b) : (x < y ? -1 : 1);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: map2sym arm7.elf.xMAP arm9.elf.xMAP > firmware.sym\n");
        return 1;
    }
    if (!read_map(argv[1]) || !read_map(argv[2])) {
        free(symbols);
        return 1;
    }
    /* Qualify only names that refer to different addresses.
     * 只给同名异址的符号追加地址。 */
    qsort(symbols, count, sizeof(*symbols), by_name);
    for (size_t i = 0, end; i < count; i = end) {
        int duplicate = 0;
        for (end = i + 1; end < count && !by_name(&symbols[i], &symbols[end]); ++end)
            duplicate |= symbols[i].address != symbols[end].address;
        for (size_t j = i; j < end; ++j)
            symbols[j].duplicate = duplicate;
    }
    qsort(symbols, count, sizeof(*symbols), by_address);
    for (size_t i = 0; i < count; ++i) {
        const Symbol *s = &symbols[i];
        if (i && !by_address(s - 1, s))
            continue;
        printf("%08X %s", s->address, s->name);
        if (s->duplicate)
            printf("_%08X", s->address);
        putchar('\n');
    }
    free(symbols);
    return fclose(stdout) != 0;
}
