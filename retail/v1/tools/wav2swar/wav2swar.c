#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SOUND_CLOCK 16756991u

static uint16_t u16(const unsigned char *p)
{
    return p[0] | (p[1] << 8);
}

static uint32_t u32(const unsigned char *p)
{
    return u16(p) | ((uint32_t)u16(p + 2) << 16);
}

static void put16(FILE *out, uint16_t v)
{
    fputc(v & 255, out);
    fputc(v >> 8, out);
}

static void put32(FILE *out, uint32_t v)
{
    put16(out, v);
    put16(out, v >> 16);
}

/* A mono IMA block and a DS sample share the predictor, index and nibble order.
 * 单声道 IMA 块与 DS 采样的预测值、步长索引和半字节次序一致。 */
static int append_wave(FILE *out, const unsigned char *wav, size_t size)
{
    const unsigned char *fmt = NULL, *data = NULL, *smpl = NULL, *fact = NULL;
    uint32_t bytes = 0, loop = 0, start = 1;
    if (size < 12 || memcmp(wav, "RIFF", 4) || memcmp(wav + 8, "WAVE", 4) ||
        u32(wav + 4) != size - 8)
        return 0;
    for (size_t pos = 12; pos < size; ) {
        if (size - pos < 8)
            return 0;
        const unsigned char *id = wav + pos, *p = id + 8;
        uint32_t len = u32(id + 4);
        if (len > size - pos - 8 || (len & 1) > size - pos - 8 - len)
            return 0;
        if (!memcmp(id, "fmt ", 4)) {
            if (fmt || len < 20 || u16(p + 16) != 2)
                return 0;
            fmt = p;
        } else if (!memcmp(id, "data", 4)) {
            if (data)
                return 0;
            data = p;
            bytes = len;
        } else if (!memcmp(id, "fact", 4)) {
            if (fact || len < 4)
                return 0;
            fact = p;
        } else if (!memcmp(id, "smpl", 4)) {
            if (smpl || len < 36 || u32(p + 28) > 1 || (u32(p + 28) && len < 60))
                return 0;
            smpl = p;
        }
        pos += 8 + len + (len & 1);
    }
    if (!fmt || !data || bytes < 8 || bytes % 4 || u16(fmt) != 0x11 ||
        u16(fmt + 2) != 1 || u16(fmt + 12) != bytes || u16(fmt + 14) != 4 ||
        data[2] > 88 || data[3])
        return 0;
    uint32_t rate = u32(fmt + 4), samples = 1 + 2 * (bytes - 4);
    if (!rate || rate > UINT16_MAX || SOUND_CLOCK / rate > UINT16_MAX ||
        u16(fmt + 18) != samples || (fact && u32(fact) != samples))
        return 0;

    /* WAV counts the predictor as sample 0. DS loop offsets count 32-bit words.
     * WAV 第 0 个样本是预测值，DS 的循环偏移按 32 位字计。 */
    if (smpl && u32(smpl + 28)) {
        uint32_t first = u32(smpl + 44);
        if (u32(smpl + 40) || first >= samples || first % 8 != 1 ||
            u32(smpl + 48) != samples - 1 || u32(smpl + 52) || u32(smpl + 56))
            return 0;
        start = 1 + (first - 1) / 8;
        loop = 1;
    }
    fputc(2, out);
    fputc(loop, out);
    put16(out, rate);
    put16(out, SOUND_CLOCK / rate);
    put16(out, start);
    put32(out, bytes / 4 - start);
    return fwrite(data, 1, bytes, out) == bytes && !ferror(out);
}

static int add_file(FILE *out, const char *path)
{
    FILE *in = fopen(path, "rb");
    if (!in) {
        perror(path);
        return 0;
    }
    long size = fseek(in, 0, SEEK_END) ? -1 : ftell(in);
    rewind(in);
    unsigned char *wav = size > 0 ? malloc((size_t)size) : NULL;
    int ok = wav && fread(wav, 1, size, in) == (size_t)size && append_wave(out, wav, size);
    free(wav);
    fclose(in);
    if (!ok)
        fprintf(stderr, "%s: expected a single mono IMA ADPCM block with an optional DS-aligned loop\n", path);
    return ok;
}

static int pack(FILE *out, int count, char **files)
{
    fwrite("SWAR", 1, 4, out);
    put16(out, 0xfeff);
    put16(out, 0x0100);
    put32(out, 0);
    put16(out, 16);
    put16(out, 1);
    fwrite("DATA", 1, 4, out);
    put32(out, 0);
    for (int i = 0; i < 8; i++)
        put32(out, 0);
    put32(out, count);
    for (int i = 0; i < count; i++)
        put32(out, 0);

    for (int i = 0; i < count; i++) {
        long offset = ftell(out);
        if (offset < 0 || (unsigned long)offset > UINT32_MAX || fseek(out, 60 + 4L * i, SEEK_SET))
            return 0;
        put32(out, offset);
        if (fseek(out, offset, SEEK_SET) || !add_file(out, files[i]))
            return 0;
    }
    long size = ftell(out);
    if (size < 0 || (unsigned long)size > UINT32_MAX || fseek(out, 8, SEEK_SET))
        return 0;
    put32(out, size);
    if (fseek(out, 20, SEEK_SET))
        return 0;
    put32(out, size - 16);
    return !ferror(out);
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Usage: wav2swar output.swar sample0.wav [sample1.wav ...]\n");
        return 1;
    }
    FILE *out = fopen(argv[1], "wb");
    if (!out) {
        perror(argv[1]);
        return 1;
    }
    int ok = pack(out, argc - 2, argv + 2);
    if (fclose(out) || !ok) {
        remove(argv[1]);
        return 1;
    }
    return 0;
}
