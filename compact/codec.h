#pragma once
#include <stdint.h>
#include "../include/compact_layout.h"
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
// ARM7 publishes a whole number of cache lines before ARM9 reads the archive.
// ARM7 先写完完整缓存行，再通知 ARM9 开始读取。
enum { PREFIX_BYTES = 0xc000 };
#ifdef COMPACT_ARM9
static int finishRead(void);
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
#include "lz.h"
#include "glyph.h"
typedef union {
    struct { Model model; Mixer mix; } lz;
    Work work;
} Workspace;
enum { MAGIC = 0x36353249, PAYLOAD = 0x2300, LIMIT = 0x3fa00, MAX_PACKED = LIMIT - PAYLOAD };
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
#ifdef COMPACT_ARM9
static int finishRead(void)
{
    const Header *h = ARCHIVE;
    while ((SYNC & 15) != 10) {
    }
    // Only now may later archive cache lines be fetched.
    // 收到全部传输完成的通知后才可读取后续缓存行。
    __asm__ volatile("" ::: "memory");
    return checksum((const u8 *)h + 12, h->bytes - 12) != h->crc;
}
#endif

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
// The source and destination must be halfword aligned. P5 shifts right
// in place, so copy high addresses first and load each block before writing.
// P5 就地右移，必须从高地址向低地址复制。首尾按半字对齐，整块先读后写。
static void copyBackward(u8 *dst, const u8 *src, u32 bytes)
{
    dst += bytes;
    src += bytes;
    while (bytes >= 32 && !(((u32)src | (u32)dst) & 3)) {
        __asm__ volatile("ldmdb %1!, {r2-r9}\n"
                         "stmdb %0!, {r2-r9}"
                         : "+&r"(dst), "+&r"(src)
                         : : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "memory");
        bytes -= 32;
    }
    while (bytes >= 2) {
        dst -= 2;
        src -= 2;
        *(u16 *)dst = *(const u16 *)src;
        bytes -= 2;
    }
}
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

static inline int expand(Header *h, u8 *dst, Workspace *w)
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
    if (h->codeBytes > encoded || h->dataBytes > encoded - h->codeBytes)
        return 1;
    encoded -= h->codeBytes + h->dataBytes;
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (!h->fonts[0].glyphs || font->glyphs > other / 18 || font->bytes > encoded)
            return 1;
        other -= font->glyphs * 18;
        encoded -= font->bytes;
    }
    if ((h->size[4] & 1) || encoded ||
        unpack(dst, program, src, &w->lz.model, &w->lz.mix, 1))
        return 2;
#ifdef COMPACT_ARM9
    // P1-P4 are now final and uncached. Release ARM7 before decoding P5.
    // P1-P4 已写入不缓存的主存。立即通知 ARM7，与 P5 解码并行。
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r"(0) : "memory");
    SYNC = 0x800;
#endif
    dst += program;
    src += h->codeBytes;
    if (unpack(dst, other, src, &w->lz.model, &w->lz.mix, 0))
        return 3;
    messageOffsets(dst, other, 0);
    src += h->dataBytes;
    /* Insert the two planes in link order. All offsets refer to the final P5. */
    for (unsigned i = 0; i < 2; i++) {
        const Font *font = h->fonts + i;
        if (!font->glyphs)
            continue;
        u32 pixels = font->glyphs * 18;
        if (((font->pixels | font->mapList | other) & 1) ||
            font->pixels > other || font->pixels < 4 || font->mapList > font->pixels - 4)
            return 4;
        u16 *p = (u16 *)(dst + font->mapList);
        int count = *p;
        if (font->mapList + 4 + 2 * count > font->pixels)
            return 4;
        p += 2;
        for (int j = 0; j < count; j++, p++)
            *p += p[-1];
#ifdef COMPACT_ARM9
        copyBackward(dst + font->pixels + pixels, dst + font->pixels, other - font->pixels);
#else
        u16 *words = (u16 *)dst;
        for (u32 j = other / 2; j > font->pixels / 2; j--)
            words[j + pixels / 2 - 1] = words[j - 1];
#endif
        clearDecoder(w, sizeof(*w));
        if (font->bytes < 10 ||
            fontcodec(dst + font->pixels, src, &w->work, 0, font->glyphs,
                      dst + h->fonts[0].pixels, i ? h->fonts[0].glyphs : 0,
                      font->bytes) != font->bytes)
            return 5;
        other += pixels;
        src += font->bytes;
    }
    if (h->small) {
        if ((h->small & 1) || h->small > other || other - h->small < 503 * 12)
            return 6;
        u16 *p = (u16 *)(dst + h->small);
        for (int n = 0; n < 503; n++, p += 6) {
            // Only bit 0 of the final word belongs to an ordinary glyph.
            // 原始字形末半字只使用最低位，较大值为神游点阵的半字偏移。
            unsigned d = p[5];
            if (d <= 1)
                continue;
            if (d < 6 || d > (other - h->small - 503 * 12) / 2)
                return 6;
            lowerGlyph(p, p + d);
        }
    }
    return 0;
}
