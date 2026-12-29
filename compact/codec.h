#pragma once
#include <stdint.h>
#include "../include/compact_layout.h"
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#include "lz.h"
#include "glyph.h"
typedef union {
    struct { Model model; Mixer mix; } lz;
    Work work;
} Workspace;
typedef struct {
    u32 pixels, glyphs, mapList, bytes;
} Font;
typedef struct {
    u32 magic, bytes, crc, codeBytes, dataBytes, resourceAddress;
    u32 size[5], reserved;
    Font fonts[2]; /* Korean, then optional iQue / 韩版及可选神游字库 */
} Header;
enum { MAGIC = 0x36353245, PAYLOAD = 0x2000, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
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
    if (h->size[0] > COMPACT_STREAMS - 0x02320000 || h->size[1] > 0x13800 ||
        h->size[2] > COMPACT_CAPACITY || h->size[3] > 0x14000 ||
        h->resourceAddress != COMPACT_P5 || h->size[4] > 0x023f8000 - COMPACT_P5)
        return 1;
    u8 *src = (u8 *)(h + 1);
    u32 program = h->size[0] + h->size[1] + h->size[2] + h->size[3];
    u32 other = h->size[4], encoded = h->bytes - sizeof(Header);
    if (h->codeBytes > encoded || h->dataBytes > encoded - h->codeBytes)
        return 1;
    encoded -= h->codeBytes + h->dataBytes;
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (font->glyphs > other / 18 || font->bytes > encoded)
            return 1;
        other -= font->glyphs * 18;
        encoded -= font->bytes;
    }
    if (encoded || unpack(dst, program, src, &w->lz.model, &w->lz.mix, 1))
        return 2;
    dst += program;
    src += h->codeBytes;
    if (unpack(dst, other, src, &w->lz.model, &w->lz.mix, 0))
        return 3;
    src += h->dataBytes;
    /* Insert the two planes in link order. All offsets refer to the final P5. */
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (!font->glyphs)
            continue;
        u32 pixels = font->glyphs * 18;
        if (font->pixels > other || font->pixels < 4 || font->mapList > font->pixels - 4)
            return 4;
        u16 *p = (u16 *)(dst + font->mapList);
        int count = *p;
        if (font->mapList + 4 + 2 * count > font->pixels)
            return 4;
        p += 2;
        for (int j = 0; j < count; j++, p++)
            *p += p[-1];
        for (u32 j = other; j > font->pixels; j--)
            dst[j + pixels - 1] = dst[j - 1];
        for (u32 j = 0; j < pixels; j++)
            dst[font->pixels + j] = 0;
        for (unsigned j = 0; j < sizeof(Work); j++)
            ((u8 *)w)[j] = 0;
        if (fontcodec(dst + font->pixels, src, &w->work, 0, font->glyphs) != font->bytes)
            return 5;
        other += pixels;
        src += font->bytes;
    }
    return 0;
}
