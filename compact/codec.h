#pragma once
#include <stdint.h>
#ifdef __cplusplus
#include <algorithm>
#endif
#include "../include/compact_layout.h"
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
// ARM7 publishes a whole number of cache lines before ARM9 reads the archive.
// ARM7 先写完完整缓存行，再通知 ARM9 开始读取。
enum { PREFIX_BYTES = 0xc000 };
#ifdef COMPACT_ARM9
static void drainWrites(void);
static void resumeImages(void (*draw)(unsigned));
#endif
typedef struct {
    u32 pixels, glyphs, mapList, bytes;
} Font;
typedef struct {
    u32 magic, bytes, crc, codeBytes, dataBytes, resourceAddress;
    u32 size[5], small;
    Font fonts[2]; /* Korean, then optional iQue / 韩版及可选神游字库 */
    u32 directoryCrc, prefixCrc;
} Header;
// Exclude the two new CRCs from the directory check. The full CRC covers both.
// 目录校验不含两项分段校验值，整包校验覆盖两者。
enum { DIRECTORY_END = __builtin_offsetof(Header, directoryCrc) };
#ifdef COMPACT_ARM9
#define COLD_DRAW , 0
#else
#define COLD_DRAW
#endif
#include "lz.h"
#if defined(COMPACT_ARM9) || defined(__cplusplus)
#include "../include/compact_warning.h"
#endif
#include "glyph.h"
typedef union {
    struct { Model model; Mixer mix; } lz;
    Work work;
} Workspace;
#ifdef COMPACT_ARM9
#define SAVE_DATA ((Workspace *)0x020b0100)
#define SAVE_LZ ((Workspace *)0x02080000)
#define LZ_SIZE ((sizeof(SAVE_LZ->lz) + 31) & ~31u)
_Static_assert(LZ_SIZE + 31 <= sizeof(Workspace) && sizeof(Work) % 32 == 0, "unsafe model clear");
_Static_assert(0x02080000 + LZ_SIZE <= 0x020b0000, "saved LZ model overlaps registers");
#endif
enum { MAGIC = 0x36353250, PAYLOAD = 0x2720, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
// Keep the cold CRC and glyph setup in Thumb so both bootstrap streams fit.
// 校验和字形准备使用 Thumb，给引导区内的解码循环留出空间。
#ifdef COMPACT_ARM9
__attribute__((target("thumb")))
#endif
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

// Small Korean glyphs start one row lower. Restore the blank row and
// discard all padding bits above the last pixel of the 9x9 cell.
// 韩版小字比神游低一行。补回空白顶行，并清除 9×9 点阵末尾的填充位。
static inline void lowerGlyph(u16 *to, const u16 *from)
{
    u32 bits = 511;
    for (int i = 0; i < 6; i++) {
        bits |= (u32)from[i] << 9;
        to[i] = bits;
        bits >>= 16;
    }
    to[5] &= 1;
}

#ifdef COMPACT_ARM9
// Copies support halfword-aligned font boundaries. / 支持半字对齐的字形边界。
void copyBackward(u8 *dst, const u8 *src, u32 bytes);
#endif

// BMG message tables contain ascending offsets. Store differences for
// compression, then undo them before P5 is handed to the original firmware.
// 消息表改存相邻字符串的偏移差，交给原固件前还原绝对偏移。
static inline void messageOffsets(u8 *data, u32 bytes, int encode)
{
    u32 *w = (u32 *)data;
    u32 words = bytes / 4;
    // The language banks are at the end. Limit the scan to the final 64 KiB.
    // 只处理末尾 64 KiB 内的消息表，避免重复读取前面的图像和音效。
    u32 start = words > 16384 ? words - 16384 : 0;
    for (u32 i = start; i + 12 < words; i++) {
        if (w[i] != 0x4753454d || w[i + 1] != 0x31676d62)
            continue;
        u32 count = w[i + 10] & 65535;
        if (w[i + 8] != 0x31464e49 || (w[i + 10] >> 16) != 4 || count > words - i - 12)
            continue;
        u32 *p = w + i + 12;
        if (encode) {
            for (u32 j = count; j > 1; --j)
                p[j - 1] -= p[j - 2];
        } else {
            for (u32 j = 1; j < count; ++j)
                p[j] += p[j - 1];
        }
        i += 11 + count;
    }
}

// The iQue 9x9 header and width table immediately follow the Korean bitmaps.
// 韩版小字点阵后紧接神游 9×9 字头和宽度表，偏移以半字为单位。
enum { SMALL_ZH = 503 * 6 + 5 + 680, SMALL_END = SMALL_ZH + 680 * 6 };

static inline int restoreSmall(const Header *h, u8 *dst)
{
    u32 other = h->size[4];
    if (h->small) {
        if ((h->small & 1) || h->small > other || other - h->small < 2 * SMALL_END)
            return 6;
        u16 *p = (u16 *)(dst + h->small);
        for (unsigned n = 0; n < 503 * 6; n += 6, p += 6) {
            // Only bit 0 of the final word belongs to an ordinary glyph.
            // 原始字形末半字只使用最低位，较大值为神游点阵的半字偏移。
            unsigned d = p[5];
            if (d <= 1)
                continue;
            unsigned off = n + d - SMALL_ZH;
            if (off >= 680 * 6 || off % 6)
                return 6;
            lowerGlyph(p, p + d);
        }
    }
    return 0;
}

#ifdef COMPACT_ARM9
static __attribute__((noinline)) void drainWrites(void)
{
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r"(0) : "memory");
}

static __attribute__((target("thumb"), noinline))
#else
static inline
#endif
int expand(Header *h, u8 *dst, Workspace *w)
{
    if (h->magic != MAGIC || h->bytes > MAX_PACKED || h->bytes < PREFIX_BYTES ||
        checksum((u8 *)h + 12, DIRECTORY_END - 12) != h->directoryCrc ||
        checksum((u8 *)(h + 1), PREFIX_BYTES - sizeof(Header)) != h->prefixCrc)
        return 1;
#ifndef COMPACT_ARM9
    if (checksum((u8 *)h + 12, h->bytes - 12) != h->crc)
        return 1;
#endif
    if (((h->size[0] | h->size[1] | h->size[2] | h->size[3]) & 3) ||
        h->size[0] > COMPACT_STREAMS - 0x02320000 || h->size[1] > 0x13800 ||
        h->size[2] > COMPACT_CAPACITY || h->size[3] > 0x14000 ||
        h->resourceAddress != COMPACT_P5 || h->size[4] > 0x023f8000 - COMPACT_P5)
        return 1;
    u8 *src = (u8 *)(h + 1);
    u32 program = h->size[0] + h->size[1] + h->size[2] + h->size[3];
    u32 other = h->size[4], encoded = h->bytes - sizeof(Header);
    if (!h->size[2] || h->codeBytes > encoded || h->dataBytes > encoded - h->codeBytes)
        return 1;
    encoded -= h->codeBytes + h->dataBytes;
#ifdef COMPACT_ARM9
    const Font *ko = h->fonts, *zh = ko + 1;
    if ((u32)EXPANDED + program > (u32)COMPACT_FLAT ||
        ko->glyphs != WARNING_NATIVE || zh->glyphs != 7226 ||
        ko->bytes < 12 + HANGUL_TAGS || zh->bytes < 12 ||
        ko->bytes > encoded || zh->bytes != encoded - ko->bytes ||
        other <= COMPACT_MESSAGES + COMPACT_PLANES || (other & 3) ||
        h->small > COMPACT_PANELS - COMPACT_P5 - 2 * SMALL_END)
        return 1;
    other -= COMPACT_PLANES;
#else
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (h->fonts[0].glyphs != KOREAN_MAP_FIRST + KOREAN_MAP_COUNT ||
            (font->glyphs ? font->bytes < (i ? 12 : 12 + HANGUL_TAGS) : font->bytes != 0) ||
            font->glyphs > 65535 || font->glyphs * 18 > other || font->bytes > encoded)
            return 1;
        other -= font->glyphs * 18;
        encoded -= font->bytes;
    }
    if ((h->size[4] & 1) || encoded)
        return 2;
#endif
    if (unpack(dst, program, src, &w->lz.model, &w->lz.mix, 1 COLD_DRAW))
        return 2;
#ifdef COMPACT_ARM9
    // P5 will reuse DTCM. Save the program model before decoding resources.
    // 解压资源前先保存程序模型，供开机动画期间续解 P3 和 P4。
    drainWrites();
    SYNC = 0xd00;
    copyBackward((u8 *)SAVE_LZ, (u8 *)w, LZ_SIZE);
    dst = COMPACT_FLAT;
#else
    dst += program;
#endif
    src += h->codeBytes;
    if (unpack(dst, other, src, &w->lz.model, &w->lz.mix, 0 COLD_DRAW))
        return 3;
#ifdef COMPACT_ARM9
    copyBackward((u8 *)SAVE_DATA, (u8 *)w, LZ_SIZE);
    // Scatter the prefix once, leaving both main glyph planes for later.
    // 对照两套点阵的位置分段复制，不再两次原地搬移 P5。
    dst = (u8 *)COMPACT_P5;
    u32 start = 0, skipped = 0;
    for (const Font *f = ko; f <= zh; ++f) {
        if (((f->pixels | f->mapList) & 1) || f->pixels < start ||
            f->pixels - skipped > COMPACT_PREFIX || ko->pixels < 4 ||
            f->mapList > ko->pixels - 4 || h->small < f->pixels + 18 * f->glyphs ||
            (f == zh && f->mapList < ko->mapList + 4 + 2 * KOREAN_MAP_COUNT))
            return 4;
        copyBackward(dst + start, COMPACT_FLAT + (start - skipped), f->pixels - start);
        u16 *p = (u16 *)(dst + f->mapList);
        u32 count = p[0];
        if ((f == ko && count != KOREAN_MAP_COUNT) || f->mapList + 4 + 2 * count > ko->pixels)
            return 4;
        for (p += 2; count; --count, ++p)
            *p += p[-1];
        start = f->pixels + 18 * f->glyphs;
        skipped += 18 * f->glyphs;
    }
    copyBackward(dst + start, COMPACT_FLAT + (start - skipped), COMPACT_PANELS - COMPACT_P5 - start);
    copyBackward((u8 *)COMPACT_MAPS, COMPACT_FLAT + COMPACT_PREFIX, COMPACT_MAP_BYTES);
    copyBackward((u8 *)COMPACT_LOGOS, COMPACT_FLAT + COMPACT_PREFIX + COMPACT_MAP_BYTES, COMPACT_LOGO_BYTES);
    drainWrites();
    SYNC = 0xe00;
    return 0;
#else
    messageOffsets(dst, other, 0);
#ifdef __cplusplus
    if (other <= COMPACT_MESSAGES)
        return 4;
    u8 *first = dst + COMPACT_PREFIX;
    std::rotate(first + COMPACT_MAP_BYTES, dst + COMPACT_EARLY, dst + COMPACT_MESSAGES);
    std::rotate(first, first + COMPACT_MAP_BYTES, first + COMPACT_MAP_BYTES + COMPACT_PANEL_BYTES);
#endif
    src += h->dataBytes;
    /* Insert the two planes in link order. All offsets refer to the final P5. */
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (!font->glyphs)
            break;
        u32 pixels = font->glyphs * 18;
        if (((font->pixels | font->mapList | other) & 1) ||
            font->pixels > other || font->pixels < 4 || font->mapList > font->pixels - 4 ||
            (i && (font->pixels < h->fonts[0].pixels + 18 * (KOREAN_MAP_FIRST + KOREAN_MAP_COUNT) ||
                   font->mapList < h->fonts[0].mapList + 4 + 2 * KOREAN_MAP_COUNT)) ||
            (h->small && h->small < font->pixels + pixels))
            return 4;
        u16 *p = (u16 *)(dst + font->mapList);
        int count = *p;
        if ((!i && count != KOREAN_MAP_COUNT) || font->mapList + 4 + 2 * count > font->pixels)
            return 4;
        p += 2;
        const u16 *map = p;
        for (int j = 0; j < count; j++, p++)
            *p += p[-1];
        u16 *words = (u16 *)dst;
        for (u32 j = other / 2; j > font->pixels / 2; j--)
            words[j + pixels / 2 - 1] = words[j - 1];
        clearDecoder(w, sizeof(*w));
        if (fontcodec(dst + font->pixels, src, &w->work, 0, font->glyphs,
                      dst + h->fonts[0].pixels, i ? h->fonts[0].glyphs : 0,
                      font->bytes, map) != font->bytes)
            return 5;
#ifdef __cplusplus
        if (i) {
            if (font->glyphs != 7226)
                return 5;
            SwapWarningGlyphs((u16 *)(dst + font->pixels));
        }
#endif
        other += pixels;
        src += font->bytes;
    }
    return restoreSmall(h, dst);
#endif
}
