#pragma once
#include <stdint.h>
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
// A whole number of cache lines. / 首段必须按缓存行对齐。
enum { PREFIX_BYTES = 64 * 1024 };
#ifdef COMPACT_ARM9
static void waitArchive(void);
#endif
#include "glyph.h"
typedef struct {
    // Full CRC from byte 12, prefix CRC from byte 16. / 整包从第 12 字节偏移起算，首段从 16 起算。
    u32 magic, bytes, crc, prefixCrc, codeBytes, dataBytes, fontBytes;
    u32 size[5], fontOffset, glyphs, mapOffset, resourceAddress, fontFormat, reserved;
} Header;
#include "lz.h"
enum { MAGIC = 0x36353244, PAYLOAD = 0x2000, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
static void initCrc(u32 *table)
{
    for (u32 i = 0; i < 256; i++) {
        u32 v = i;
        for (int j = 0; j < 8; j++)
            v = (v >> 1) ^ ((0 - (v & 1)) & 0xedb88320u);
        table[i] = v;
    }
}
static u32 checksum(const u8 *p, u32 n)
{
    u32 table[256];
    initCrc(table);
    u32 crc = ~0u;
    while (n--)
        crc = (crc >> 8) ^ table[(u8)(crc ^ *p++)];
    return ~crc;
}
static inline int checkArchive(const Header *h)
{
    if (h->magic != MAGIC || h->bytes > MAX_PACKED || h->bytes < PREFIX_BYTES + 2 ||
        checksum((const u8 *)h + 16, PREFIX_BYTES - 16) != h->prefixCrc)
        return 1;
#ifndef COMPACT_ARM9
    if (checksum((const u8 *)h + 12, h->bytes - 12) != h->crc)
        return 1;
#endif
    if (h->codeBytes < PREFIX_BYTES - sizeof(Header) || h->codeBytes > h->bytes - sizeof(Header) ||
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

#ifdef COMPACT_ARM9
// Copy whole bursts only when both pointers are word aligned. A halfword
// at either boundary stays on the ARM9 side of the ARM7 bitmap interval.
// 两端均按字对齐后再批量搬运。首尾的半字必须避开 ARM7 正在写入的点阵。
static void copyBody(u8 *dst, const u8 *src, u32 n)
{
    if (n && ((u32)dst & 2)) {
        *(u16 *)dst = *(const u16 *)src;
        dst += 2;
        src += 2;
        n -= 2;
    }
    while (n >= 32 && !((u32)src & 3)) {
        __asm__ volatile("ldmia %1!, {r2-r9}\n"
                         "stmia %0!, {r2-r9}"
                         : "+&r"(dst), "+&r"(src)
                         : : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "memory");
        n -= 32;
    }
    while (n >= 2) {
        *(u16 *)dst = *(const u16 *)src;
        dst += 2;
        src += 2;
        n -= 2;
    }
}
#endif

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
#ifdef COMPACT_ARM9
    waitArchive();
#endif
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
#ifdef COMPACT_ARM9
    copyBody(resources, dst, h->fontOffset);
    copyBody(resources + h->fontOffset + pixels, dst + h->fontOffset, other - h->fontOffset);
#else
    for (u32 i = 0; i < h->fontOffset; i += 2)
        *(u16 *)(resources + i) = *(const u16 *)(dst + i);
    for (u32 i = h->fontOffset; i < other; i += 2)
        *(u16 *)(resources + pixels + i) = *(const u16 *)(dst + i);
#endif
    return 0;
}

#ifdef COMPACT_ARM7
_Static_assert(GLYPH_BITS == 132 && GLYPH_BYTES == 18 &&
               __builtin_offsetof(GlyphModel, position) == 512 &&
               sizeof(((GlyphModel *)0)->position[0]) == 16 && sizeof(GlyphModel) == 2624,
               "update ARM7 glyph offsets");
u32 decodeGlyphs(u8 *dst, const u8 *src, u32 bytes, GlyphModel *model, u32 glyphs);
#endif

// Both CRCs must pass before decoding fonts. / 两项校验都通过后才还原字形。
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
#ifdef COMPACT_ARM7
    // Fold the constant bias into the initial neighbor weights.
    // 邻域初值包含固定偏置，每个像素少做一次加法。
    for (unsigned i = 0; i < sizeof(model) / 2; i++)
        ((u16 *)&model)[i] = i < 256 ? 32 : 0;
    return decodeGlyphs(dst, src, h->fontBytes, &model, h->glyphs) != h->fontBytes;
#else
    return fontcodec(dst, src, h->fontBytes, &model, 0, h->glyphs) != h->fontBytes;
#endif
}
