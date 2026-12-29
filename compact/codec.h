#pragma once
#include <stdint.h>
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#include "lz.h"
#include "glyph.h"
typedef struct {
    u32 magic, bytes, crc, codeBytes, dataBytes, fontBytes;
    u32 size[5], fontOffset, glyphs, mapOffset, resourceAddress, fontFormat;
} Header;
enum { MAGIC = 0x36353244, PAYLOAD = 0x2000, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
static u32 checksum(const u8 *p, u32 n)
{
    u32 table[256];
    for (u32 i = 0; i < 256; i++) {
        u32 v = i;
        for (int j = 0; j < 8; j++)
            v = (v >> 1) ^ ((0 - (v & 1)) & 0xedb88320u);
        table[i] = v;
    }
    u32 crc = ~0u;
    while (n--)
        crc = (crc >> 8) ^ table[(u8)(crc ^ *p++)];
    return ~crc;
}
static inline int checkArchive(const Header *h)
{
    if (h->magic != MAGIC || h->bytes > MAX_PACKED || h->bytes < sizeof(Header) ||
        checksum((const u8 *)h + 12, h->bytes - 12) != h->crc)
        return 1;
    if (h->codeBytes > h->bytes - sizeof(Header) ||
        h->dataBytes > h->bytes - sizeof(Header) - h->codeBytes ||
        h->fontBytes != h->bytes - sizeof(Header) - h->codeBytes - h->dataBytes ||
        !h->glyphs || h->glyphs > h->size[4] / GLYPH_BYTES)
        return 1;
    u32 pixels = h->glyphs * GLYPH_BYTES, other = h->size[4] - pixels;
    if (h->fontOffset > other || ((h->fontOffset | other) & 1) ||
        h->resourceAddress < 0x2370000 || h->resourceAddress > 0x23fe000 ||
        (h->resourceAddress & 3) || h->size[4] > 0x23fe000 - h->resourceAddress)
        return 1;
    if (h->fontFormat == FONT_RAW)
        return h->fontBytes != pixels;
    return h->fontFormat != FONT_RANGE || h->fontBytes < 4;
}

// ARM9 unpacks the non-bitmap data into temporary RAM. The two copies must
// leave the complete bitmap interval to ARM7, even at halfword boundaries.
// ARM9 暂存非点阵数据。字形边界可能只按半字对齐，前后两段均不能写入 ARM7 的范围。
static inline int expandBody(Header *h, u8 *dst, u8 *resources, Model *model)
{
    u8 *src = (u8 *)(h + 1);
    u32 program = h->size[0] + h->size[1] + h->size[2] + h->size[3];
    u32 pixels = h->glyphs * GLYPH_BYTES, other = h->size[4] - pixels;
    if (unpack(dst, program, src, model, 1))
        return 2;
    dst += program;
    src += h->codeBytes;
    if (unpack(dst, other, src, model, 0))
        return 3;
    u8 *map = dst + h->mapOffset;
    u16 *p = (u16 *)(map + 8 + *(u32 *)(map + 12));
    int count = *p;
    p += 2;
    for (int i = 0; i < count; i++, p++)
        *p += p[-1];
    for (u32 i = 0; i < h->fontOffset; i += 2)
        *(u16 *)(resources + i) = *(const u16 *)(dst + i);
    for (u32 i = h->fontOffset; i < other; i += 2)
        *(u16 *)(resources + pixels + i) = *(const u16 *)(dst + i);
    return 0;
}

// Called only after ARM9 has checked the archive. / ARM9 校验通过后才可调用。
static inline int expandFont(Header *h, u8 *resources)
{
    u8 *dst = resources + h->fontOffset;
    u8 *src = (u8 *)(h + 1) + h->codeBytes + h->dataBytes;
    if (h->fontFormat == FONT_RAW) {
        for (u32 i = 0; i < h->fontBytes; i++)
            dst[i] = src[i];
        return 0;
    }
    GlyphModel model;
    return fontcodec(dst, src, h->fontBytes, &model, 0, h->glyphs) != h->fontBytes;
}
