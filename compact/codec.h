#pragma once
#include <stdint.h>
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#include "lz.h"
#include "glyph.h"
typedef union {
    Model model;
    GlyphModel glyph;
} Workspace;
typedef struct {
    u32 magic, bytes, crc, codeBytes, dataBytes, fontBytes;
    u32 size[5], fontOffset, glyphs, mapOffset, resourceAddress, fontFormat;
} Header;
enum { MAGIC = 0x36353244, PAYLOAD = 0x2000, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
static u32 checksum(const u8 *p, u32 n)
{
    u32 crc = ~0u;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ ((0 - (crc & 1)) & 0xedb88320u);
    }
    return ~crc;
}
static inline int expand(Header *h, u8 *dst, Workspace *w)
{
    if (h->magic != MAGIC || h->bytes > MAX_PACKED || h->bytes < sizeof(Header) ||
        checksum((u8 *)h + 12, h->bytes - 12) != h->crc)
        return 1;
    u8 *src = (u8 *)(h + 1);
    u32 program = h->size[0] + h->size[1] + h->size[2] + h->size[3];
    if (h->codeBytes > h->bytes - sizeof(Header) ||
        h->dataBytes > h->bytes - sizeof(Header) - h->codeBytes ||
        h->fontBytes != h->bytes - sizeof(Header) - h->codeBytes - h->dataBytes ||
        !h->glyphs || h->glyphs > h->size[4] / GLYPH_BYTES)
        return 1;
    u32 pixels = h->glyphs * GLYPH_BYTES, other = h->size[4] - pixels;
    if (h->fontOffset > other)
        return 1;
    if (unpack(dst, program, src, &w->model, 1))
        return 2;
    dst += program;
    src += h->codeBytes;
    if (unpack(dst, other, src, &w->model, 0))
        return 3;
    u8 *map = dst + h->mapOffset;
    u16 *p = (u16 *)(map + 8 + *(u32 *)(map + 12));
    int count = *p;
    p += 2;
    for (int i = 0; i < count; i++, p++)
        *p += p[-1];
    for (u32 i = other; i > h->fontOffset; i--)
        dst[i + pixels - 1] = dst[i - 1];
    dst += h->fontOffset;
    src += h->dataBytes;
    if (h->fontFormat == FONT_RAW && h->fontBytes == pixels) {
        for (u32 i = 0; i < pixels; i++)
            dst[i] = src[i];
        return 0;
    }
    if (h->fontFormat != FONT_RANGE || h->fontBytes < 4)
        return 4;
    return fontcodec(dst, src, h->fontBytes, &w->glyph, 0, h->glyphs) != h->fontBytes;
}
