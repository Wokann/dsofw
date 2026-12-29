/* Rebuild DS graphics from BMP sources. / 从 BMP 源图重建 DS 图形数据。 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned width, height, bits, pitch;
    uint8_t *pixels;
} Bitmap;

static unsigned read16(const uint8_t *p)
{
    return p[0] | (unsigned)p[1] << 8;
}

static uint32_t read32(const uint8_t *p)
{
    return read16(p) | (uint32_t)read16(p + 2) << 16;
}

static void fail(const char *path, const char *message)
{
    fprintf(stderr, "%s: %s\n", path, message);
    exit(EXIT_FAILURE);
}

static unsigned number(const char *s)
{
    char *end;
    long n = strtol(s, &end, 10);
    if (*end || n < 1 || n > 65535)
        fail(s, "invalid dimension or count");
    return (unsigned)n;
}

static Bitmap load(const char *path)
{
    FILE *in = fopen(path, "rb");
    uint8_t header[54];
    if (!in || fread(header, 1, sizeof header, in) != sizeof header ||
        memcmp(header, "BM", 2) || read32(header + 14) < 40 ||
        read16(header + 26) != 1 || read32(header + 30) != 0)
        fail(path, "expected an uncompressed Windows BMP");

    uint32_t offset = read32(header + 10);
    unsigned width = read32(header + 18), height = read32(header + 22);
    unsigned bits = read16(header + 28);
    int topDown = height >> 31;
    if (topDown)
        height = 0u - height;
    if (!width || !height || width > 8192 || height > 8192 ||
        (bits != 1 && bits != 4 && bits != 8) ||
        offset > 0x7fffffff || offset < 14 || offset - 14 < read32(header + 14) ||
        fseek(in, (long)offset, SEEK_SET))
        fail(path, "invalid dimensions, bit depth or pixel offset");

    unsigned pitch = (width * bits + 31) / 32 * 4;
    Bitmap bmp = {width, height, bits, pitch, malloc(height * pitch)};
    if (!bmp.pixels)
        fail(path, "out of memory");
    for (unsigned i = 0; i < height; i++) {
        unsigned y = topDown ? i : height - 1 - i;
        if (fread(bmp.pixels + y * pitch, 1, pitch, in) != pitch)
            fail(path, "truncated pixel data");
    }
    fclose(in);
    return bmp;
}

static unsigned pixel(Bitmap b, unsigned x, unsigned y)
{
    const uint8_t *row = b.pixels + y * b.pitch;
    unsigned bit = x * b.bits;
    return (row[bit / 8] >> (8 - b.bits - bit % 8)) & ((1u << b.bits) - 1);
}

/* Store every tile in row order. / 整张位图按行写入所有 8×8 图块。 */
static unsigned tiles(Bitmap b, uint8_t *out, const char *path)
{
    if ((b.bits != 4 && b.bits != 8) || b.width % 8 || b.height % 8)
        fail(path, "expected complete 8x8 tiles in a 4/8-bit BMP");
    unsigned n = 0;
    for (unsigned ty = 0; ty < b.height; ty += 8)
        for (unsigned tx = 0; tx < b.width; tx += 8)
            for (unsigned j = ty; j < ty + 8; j++)
                for (unsigned i = tx; i < tx + 8; i += 2) {
                    unsigned left = pixel(b, i, j), right = pixel(b, i + 1, j);
                    /* BMP high nibbles select preview colors. DS maps and OAM select banks.
                     * BMP 高四位仅供预览，DS 由背景映射和精灵属性选色。 */
                    out[n++] = (left & 15) | ((right & 15) << 4);
                }
    return n;
}

static unsigned font(Bitmap b, uint8_t *out, const char *path,
                     unsigned w, unsigned h, unsigned count)
{
    /* Two white pixels on each side. / 每个字形四周各留两像素。 */
    unsigned cols = b.width / (w + 4), rows = b.height / (h + 4);
    if (b.bits != 1 || b.width % (w + 4) || b.height % (h + 4) ||
        !cols || rows != (count + cols - 1) / cols)
        fail(path, "expected a 1-bit glyph sheet with 2px margins");
    unsigned stride = (w * h + 15) / 16 * 2;
    for (unsigned g = 0; g < count; g++) {
        unsigned x = g % cols * (w + 4) + 2;
        unsigned y = g / cols * (h + 4) + 2;
        for (unsigned bit = 0; bit < w * h; bit++)
            out[g * stride + bit / 8] |= pixel(b, x + bit % w, y + bit / w) << (bit % 8);
    }
    return count * stride;
}

int main(int argc, char **argv)
{
    if (argc < 4)
        fail(argv[0], "usage: bmp2nds tiles|font input.bmp output [options]");
    Bitmap b = load(argv[2]);
    uint8_t *out = calloc(b.width * b.height + 512, 1);
    if (!out)
        fail(argv[2], "out of memory");
    unsigned n;
    if (argc == 4 && !strcmp(argv[1], "tiles"))
        n = tiles(b, out, argv[2]);
    else if (argc == 7 && !strcmp(argv[1], "font"))
        n = font(b, out, argv[2], number(argv[4]), number(argv[5]), number(argv[6]));
    else
        fail(argv[1], "expected tiles or font <w> <h> <count>");

    FILE *dest = fopen(argv[3], "wb");
    if (!dest || fwrite(out, 1, n, dest) != n || fclose(dest))
        fail(argv[3], "could not write output");
    free(b.pixels);
    free(out);
    return 0;
}
