#include "nitro/mi.h"
#include "types.h"
#include "arm9/cache.h"
#include "text_chars.h"
#include "graphics_resources.h"
#include "ui_sound.h"
#include "byte_memory.h"
#include "chat_names.h"
#include "pictochat.h"
#include "messages.h"
#include "bg_control.h"
#include "graphics_load.h"
#include "cell_layouts.h"
#include "message_box.h"
#include "ui_controls.h"
#include "page_icons.h"
#include "font.h"
#include "text_layouts.h"
#include "room_wireless.h"
#include "utf16.h"

enum {
    HISTORY_ROWS = 1024, ROW_PIXELS = 8,
    HISTORY_LIMIT = 896, HISTORY_HEIGHT = HISTORY_ROWS * ROW_PIXELS,
    TILE_BYTES = 32 * 32, MAP_BYTES = 32 * 2,
    VIEW_ROWS = 192 / ROW_PIXELS + 1
};

struct NameTag {
    struct MessageBox *box;
};

struct HistoryRow {
    /* Every row of a message points to its first row of ink.
     * 同一条消息的各行都指向笔迹起始行。 */
    u8 *message;
    unsigned short name[11];
    u8 palette, lines;
};

#define BG1_SCROLL (*(volatile u32 *)0x04000014)
#define BG2_SCROLL (*(volatile u32 *)0x04000018)

#define HISTORY_CELL &ChatCells, &CellLayouts.pageIcons

int GetRoomIconIndex(int value);

u8 *HistoryTiles;
int HistoryEnd;
int HistoryRowCount;
struct HistoryRow *HistoryRows;
u16 (*HistoryTilemap)[32];
unsigned short (*HistoryMap)[32];
int HistoryY;
int HistoryTarget;
int HistoryCursor;
struct {
    int offset, target;
} HistoryIcons;
u8 NoticePixels[256 * 80 / 2];

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define MAIN_BG0 (*(volatile u16 *)0x04000008)
#define MAIN_BG1 (*(volatile u16 *)0x0400000a)
#define MAIN_BG2 (*(volatile u16 *)0x0400000c)
#define MAIN_BG3 (*(volatile u16 *)0x0400000e)
#define BG3_SCROLL (*(volatile u32 *)0x0400001c)
#define MAIN_OBJ_TILES ((void *)0x06400000)

void CleanAndInvalidateDataCacheRange(void *data, u32 size);
void AllocateChatHistory(void);
void InitHistoryIcons(void);
void *AllocUiMemory(int size);
void MergeChatText(u32 *dst, const u32 *src, int bytes);
void DrawHistoryNames(void);
void GetHistoryRange(int *first, int *last);
void DrawHistoryMarkers(int mode);
void DrawHistoryMarker(int i, int row, int mode, int visible);
void UpdateHistoryCursor(void);
int GetMarkerRange(int *first, int *last);
void GetVisibleHistoryRange(int *first, int *last);
int IsHistoryMessageVisible(int row, int height);

void DrawColorNotice(struct TextSurface *surface, const struct TextEntry *entry, const u16 *text, int color);
u8 *TrimChatLines(u8 *pixels, int *lines, int reserveName);
void StartVibration(int pattern, int playOnce);

static inline void ClearBuffer(void *dst, u32 size)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, dst, size);
}

static inline void ClearMainObjTiles(void)
{
    ClearBuffer(MAIN_OBJ_TILES, 0x20000);
}

void InitChatHistory(void)
{
    int index;
    u16 (*rightMap)[32];
    int scanline, column, color;
    u32 *alternate;
    u16 (*leftMap)[32];
    int row, x, y;
    u32 *tiles;

    AllocateChatHistory();
    MAIN_DISPLAY = (MAIN_DISPLAY & ~0x1f00) | 0x100;
    MAIN_BG0 = (MAIN_BG0 & 0x43) | 0xf10;
    MAIN_BG1 = (MAIN_BG1 & 0x43) | 0x208;
    MAIN_BG2 = (MAIN_BG2 & 0x43) | 0x8404;
    MAIN_BG3 = (MAIN_BG3 & 0x43) | 0x4604;
    MAIN_BG0 = (MAIN_BG0 & ~3) | 3;
    MAIN_BG1 = (MAIN_BG1 & ~3) | 1;
    MAIN_BG2 = (MAIN_BG2 & ~3) | 2;
    MAIN_BG3 = (MAIN_BG3 & ~3) | 2;

    ClearMainObjTiles();
    BG3_SCROLL = 5;
    LoadMainObjPalette(Palette2, 0, 0xc0);
    for (color = 0; color < 16; color++)
        LoadMainObjPalette(Palette2 + 256 + color * 16, color * 32 + 16, 16);
    LoadMainBgPalette(Palette1, 0, (u32)Palette1_End - (u32)Palette1);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Override the main background backdrop after loading the palette.
     * 加载主屏背景色板后，单独更新第 0 色。 */
    LoadMainBgPalette(&ChatBackdrop, 0, sizeof(ChatBackdrop));
#endif
    LoadMainBg2Tiles(BgTiles1, 0, (u32)AsciiTiles - (u32)BgTiles1);

    /* Each palette bank holds two sets of eight colors. Keep transparent pixels clear.
     * 每组调色板含两套 8 色，复制图块时保留透明像素。 */
    tiles = (u32 *)TryGetMainBg2CharacterBase();
    alternate = tiles + 32 * 8;
    for (index = 0; index < 32; index++) {
        for (scanline = 0; scanline < 32 / sizeof(*tiles); scanline++) {
            u32 mask = 0;
            u32 pixels = tiles[scanline] & 0x77777777;
            if (pixels & 0xf0000000) mask |= 0x80000000;
            if (pixels & 0x0f000000) mask |= 0x08000000;
            if (pixels & 0x00f00000) mask |= 0x00800000;
            if (pixels & 0x000f0000) mask |= 0x00080000;
            if (pixels & 0x0000f000) mask |= 0x00008000;
            if (pixels & 0x00000f00) mask |= 0x00000800;
            if (pixels & 0x000000f0) mask |= 0x00000080;
            if (pixels & 0x0000000f) mask |= 0x00000008;
            alternate[scanline] = mask + tiles[scanline];
        }
        tiles += 8;
        alternate += 8;
    }

    /* BG3 spans two screen blocks. Only the first column of the right one is visible.
     * BG3 横跨两个屏幕块，右侧块只需填充第一列。 */
    leftMap = (u16 (*)[32])ResolveMainBg3TilemapAddress();
    for (row = 0; row < 24; row++) {
        for (column = 0; column < 3; column++)
            leftMap[row][column] = 0x701a;
        for (column = 3; column < 32; column++)
            leftMap[row][column] = 0x7019;
    }
    rightMap = (u16 (*)[32])ResolveMainBg3TilemapAddress() + 32;
    for (index = 0; index < 24; index++)
        rightMap[index][0] = 0x7019;

    ClearBuffer(HistoryTiles, HISTORY_ROWS * TILE_BYTES);
    ClearBuffer(HistoryTilemap, MAP_BYTES);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++)
            HistoryTilemap[y][x] = x + y * 32;
    }
    CleanAndInvalidateDataCacheRange(HistoryTilemap, 0x1000);
    LoadMainBg1Tilemap(HistoryTilemap, 0, 0x1000);
    LoadMainBg0Tiles(BgTiles0, 0, (u32)BgTiles0_End - (u32)BgTiles0);
    LoadMainBg0Tilemap(BgMap0, 0, (u32)BgMap0_End - (u32)BgMap0);

    ClearBuffer(HistoryMap, (HISTORY_ROWS + 2) * MAP_BYTES);
    ClearBuffer(HistoryRows, HISTORY_ROWS * sizeof(*HistoryRows));
    HistoryEnd = 0;
    HistoryRowCount = 0;
    HistoryY = 0;
    HistoryTarget = 0;
    HistoryCursor = 0;
    InitSpriteList(GetMainSpriteList());
    LoadSpriteResource(GetMainSpriteList(), &ChatCells);
    InitTextContext(ResetMainTextContext(), GetMainSpriteList()->size);
    InitHistoryNames();
    InitHistoryIcons();
}

void ShowHistoryIcons(void)
{
    HistoryIcons.target = 0;
}

void HideHistoryIcons(void)
{
    HistoryIcons.target = 20;
}

void DrawRoomMessage(const u16 *message, int type)
{
    int color, lines;
    struct TextEntry entry;
    struct TextSurface surface;
    switch (type) {
    case 16:
        color = 8;
        PlayUiSound(SFX_ROOM_JOIN);
        StartVibration(1, 1);
        break;
    case 17:
        color = 11;
        PlayUiSound(SFX_ROOM_LEAVE);
        StartVibration(1, 1);
        break;
    case 18:
        color = 1;
        PlayUiSound(SFX_ROOM_BIRTHDAY);
        break;
    case 19:
        color = 2;
        break;
    default:
        color = 8;
        break;
    }

    entry = *GetTextEntry(&TextLayouts.network, 0);
    entry.y.position -= 4;
    entry.dy = 4;
    ClearBuffer(NoticePixels, sizeof(NoticePixels));
    InitTextSurface(&surface, NoticePixels, 256, 80, 0, GetSystemFonts());
    if (type == 18) {
        DrawColorNotice(&surface, &entry, message, color);
    } else if (type == 19) {
        DrawMultilineText(GetDefaultFont(), &surface, entry.x, entry.y, entry.dx, entry.dy, message, color);
    } else {
        int i;
        DrawMultilineText(GetDefaultFont(), &surface, entry.x, entry.y, entry.dx, entry.dy, message, 2);
        /* Redraw the prefix through the room symbol in the event color.
         * 原文已绘制，再用事件颜色重绘到房间标记为止。 */
        for (i = 0; i < 4; i++) {
            u16 *mark = Utf16StrChr(message, TEXT_ROOM_ICON_BASE + i);
            if (mark) {
                mark[1] = 0;
                DrawMultilineText(GetDefaultFont(), &surface, entry.x, entry.y, entry.dx, entry.dy, message, color);
                break;
            }
        }
    }
    TrimChatLines(surface.chars, &lines, 0);
    AppendHistoryMessage(surface.chars, lines * 2 * TILE_BYTES, type, 0);
}

void DrawColorNotice(struct TextSurface *surface, const struct TextEntry *entry, const u16 *text, int color)
{
    int i = 0;
    int x = entry->x.position;

    /* Only the first line cycles through the thirteen text colors.
     * 只有首行逐字循环使用 13 种文字颜色。 */
    while (text[i] != TEXT_NEWLINE && text[i] != 0) {
        DrawCharacter(GetDefaultFont(), surface, x - GetGlyphLeft(GetDefaultFont(), text[i]),
                      entry->y.position, text[i], i % 13 + 3);
        x += entry->dx + GetGlyphAdvance(GetDefaultFont(), text[i]);
        i++;
    }
    if (text[i] == TEXT_NEWLINE) {
        struct TextEntry next = *entry;
        next.y.position += 16;
        DrawMultilineText(GetDefaultFont(), surface, next.x, next.y, next.dx, next.dy, text + (i + 1), color);
    }
}

void InitHistoryIcons(void)
{
    HistoryIcons.offset = HistoryIcons.target = 20;
}

void StepHistoryIcons(void)
{
    if (HistoryIcons.offset < HistoryIcons.target)
        HistoryIcons.offset++;
    else if (HistoryIcons.offset > HistoryIcons.target)
        HistoryIcons.offset--;
}

int GetHistoryIconOffset(void)
{
    return HistoryIcons.offset;
}

int LinearHistoryRow(int row)
{
    int first = 0;
    if (HistoryRowCount == HISTORY_LIMIT)
        first = HistoryEnd;
    if (row < first)
        row += HISTORY_ROWS;
    return row;
}

int WrapHistoryRow(int row)
{
    while (row < 0 || row >= HISTORY_ROWS) {
        if (row >= HISTORY_ROWS)
            row -= HISTORY_ROWS;
        else if (row < 0)
            row += HISTORY_ROWS;
    }
    return row;
}

int NextHistoryRow(int row)
{
    row++;
    if (row >= HISTORY_ROWS)
        row -= HISTORY_ROWS;
    return row;
}

int PreviousHistoryRow(int row)
{
    row--;
    if (row < 0)
        row += HISTORY_ROWS;
    return row;
}

void CopyHistoryTiles(const u8 *pixels, int lines)
{
    int i, row = HistoryEnd;
    ClearBuffer(HistoryTiles + row * TILE_BYTES, TILE_BYTES);
    row = NextHistoryRow(row);
    for (i = 0; i < lines * 2; i++) {
        MIi_CpuCopyFast(pixels + i * TILE_BYTES, HistoryTiles + row * TILE_BYTES, TILE_BYTES);
        row = NextHistoryRow(row);
    }
}

void BuildHistoryMap(int lines, int palette)
{
    int row = HistoryEnd;
    int middle, i, j, bank, offset;

    MIi_CpuCopyFast(BgMap9, HistoryMap[row], MAP_BYTES);
    row = NextHistoryRow(row);
    middle = (lines - 1) * 2 + 1;
    for (i = 0; i < middle; i++) {
        MIi_CpuCopyFast(BgMap9 + 32, HistoryMap[row], MAP_BYTES);
        row = NextHistoryRow(row);
    }
    MIi_CpuCopyFast(BgMap9 + 64, HistoryMap[row], MAP_BYTES);
    row = NextHistoryRow(row);
    /* Two user colors share each bank. Values 16–19 use special tiles.
     * 每两个用户颜色共用一组调色板，16–19 为特殊消息。 */
    if (palette < 16) {
        bank = palette / 2 + 8;
        offset = palette % 2 * 32;
    } else {
        switch (palette) {
        case 16:
            offset = 0;
            bank = 3;
            break;
        case 17:
            offset = 0;
            bank = 3;
            break;
        case 18:
            offset = 0;
            bank = 4;
            break;
        case 19:
            offset = 32;
            bank = 4;
            break;
        }
    }
    row = HistoryEnd;
    for (i = 0; i < lines * 2 + 1; i++) {
        for (j = 0; j < 32; j++) {
            int tile = HistoryMap[row][j];
            HistoryMap[row][j] = (bank << 12) | ((tile & 0x800) | ((tile & 0x400) | ((tile & 0x3ff) + offset)));
        }
        row = NextHistoryRow(row);
    }
}

void SetHistoryRows(int lines, int palette, const unsigned short *name)
{
    int row;
    u8 *message = HistoryTiles + NextHistoryRow(HistoryEnd) * TILE_BYTES;
    int i;
    row = HistoryEnd;
    for (i = 0; i < lines * 2 + 1; i++) {
        /* Only the first line of ink carries the sender's nickname.
         * 第 0 行留作间隔，仅在笔迹第一行保存发送者昵称。 */
        if (name && i == 1)
            MIi_CpuCopy16(name, HistoryRows[row].name, 10 * sizeof(*name));
        else
            HistoryRows[row].name[0] = 0;
        if (palette < 16)
            HistoryRows[row].palette = palette;
        else
            HistoryRows[row].palette = 16;
        HistoryRows[row].message = message;
        HistoryRows[row].lines = lines;
        row = NextHistoryRow(row);
    }
}

int CountMessageRows(int row)
{
    int count = 0;
    struct HistoryRow current = HistoryRows[row];
    if (current.message) {
        while (current.message == HistoryRows[row].message) {
            count++;
            row = NextHistoryRow(row);
        }
    }
    return count;
}

void EraseMessageRows(int row)
{
    struct HistoryRow blank;
    FillAndReturn(&blank, 0, sizeof(blank));
    struct HistoryRow current = HistoryRows[row];
    while (current.message == HistoryRows[row].message) {
        ClearBuffer(HistoryTiles + row * TILE_BYTES, TILE_BYTES);
        ClearBuffer(HistoryMap[row], MAP_BYTES);
        HistoryRows[row] = blank;
        row = NextHistoryRow(row);
    }
}

void TrimHistory(int lines)
{
    if (HistoryRowCount + lines * 2 + 1 > HISTORY_LIMIT) {
        struct HistoryRow blank;
        FillAndReturn(&blank, 0, sizeof(blank));
        int row = HistoryEnd;
        int limit = WrapHistoryRow(row + (HISTORY_ROWS - HISTORY_LIMIT));
        while (row != limit) {
            if (HistoryRows[row].message) {
                ClearBuffer(HistoryTiles + row * TILE_BYTES, TILE_BYTES);
                ClearBuffer(HistoryMap[row], MAP_BYTES);
                HistoryRows[row] = blank;
            }
            row = NextHistoryRow(row);
        }
        /* Discard any partial message left at the oldest retained row.
         * 如果最早保留的一行落在消息中间，连同残余部分一起清除。 */
        int remaining = CountMessageRows(limit);
        if (remaining != HistoryRows[limit].lines * 2 + 1)
            EraseMessageRows(limit);
        if (!HistoryRows[PreviousHistoryRow(HistoryTarget)].message &&
            HistoryRowCount + lines * 2 + 1 > HISTORY_LIMIT) {
            struct HistoryRow current;
            while (!HistoryRows[HistoryTarget].message)
                HistoryTarget = NextHistoryRow(HistoryTarget);
            current = HistoryRows[HistoryTarget];
            while (current.message == HistoryRows[HistoryTarget].message)
                HistoryTarget = NextHistoryRow(HistoryTarget);
        }
    }
}

int HistoryRowIndex(int row)
{
    int distance = HistoryEnd - row;
    if (distance < 0)
        distance += HISTORY_ROWS;
    return HistoryRowCount - distance;
}

void AdvanceHistory(int lines)
{
    int follow = 0;
    if (HistoryEnd == HistoryTarget)
        follow = 1;
    HistoryEnd = WrapHistoryRow(HistoryEnd + lines * 2 + 1);
    if (follow == 1) {
        HistoryTarget = HistoryEnd;
        HistoryCursor = HistoryEnd;
    }
    HistoryRowCount += lines * 2 + 1;
    if (HistoryRowCount > HISTORY_LIMIT)
        HistoryRowCount = HISTORY_LIMIT;
}

void AppendHistoryMessage(const u8 *pixels, unsigned size, int palette, const unsigned short *name)
{
    /* One line is 16 pixels high, with a shared 8-pixel separator.
     * 每行正文高 16 像素，每条消息另占一行 8 像素的间隔。 */
    int lines = size / (2 * TILE_BYTES);
    if (pixels) {
        CopyHistoryTiles(pixels, lines);
        BuildHistoryMap(lines, palette);
        SetHistoryRows(lines, palette, name);
        AdvanceHistory(lines);
        TrimHistory(lines);
    }
}

int CopyHistoryMessage(u8 *dst)
{
    int row = HistoryY >> 3;
    struct HistoryRow current;
    if (!(HistoryY & 3))
        row = PreviousHistoryRow(row);
    current = HistoryRows[row];
    if (current.message && current.palette != 16) {
        int i;
        int source = (unsigned)(current.message - HistoryTiles) / TILE_BYTES;
        for (i = 0; i < current.lines * 2; i++) {
            MergeChatText((u32 *)(dst + i * TILE_BYTES),
                          (const u32 *)(HistoryTiles + source * TILE_BYTES), TILE_BYTES);
            source = NextHistoryRow(source);
        }
        return 1;
    }
    return 0;
}

int IsHistoryMessageVisible(int row, int height)
{
    int bottom = HistoryY >> 3;
    int count, top;
    if (HistoryY & 3)
        count = 25;
    else {
        bottom = PreviousHistoryRow(bottom);
        count = 24;
    }
    top = row;
    while (height > 0) {
        top = PreviousHistoryRow(top);
        height--;
    }
    top = NextHistoryRow(top);
    while (count > 0) {
        if (bottom == top || bottom == row)
            return 1;
        bottom = PreviousHistoryRow(bottom);
        if (bottom == HistoryEnd)
            break;
        count--;
    }
    return 0;
}

void GetVisibleHistoryRange(int *first, int *last)
{
    int count, row, bottom = HistoryY >> 3;

    if (HistoryY & 3)
        count = 24;
    else {
        bottom = PreviousHistoryRow(bottom);
        count = 23;
    }
    row = bottom;
    while (count > 0) {
        row = PreviousHistoryRow(row);
        if (!HistoryRows[row].message || HistoryEnd == NextHistoryRow(row)) {
            row = NextHistoryRow(row);
            break;
        }
        count--;
    }
    *first = row;
    *last = bottom;
}

int GetMarkerRange(int *first, int *last)
{
    if (HistoryRowCount > 0) {
        int row = PreviousHistoryRow(HistoryCursor);
        int i;
        for (i = 0; i < 34; i++) {
            struct HistoryRow current = HistoryRows[row];
            while (current.message == HistoryRows[row].message)
                row = PreviousHistoryRow(row);
            if (!HistoryRows[row].message || HistoryEnd == NextHistoryRow(row))
                break;
        }
        *first = NextHistoryRow(row);
        *last = PreviousHistoryRow(HistoryCursor);
        return 1;
    }
    *first = 0;
    *last = 0;
    return 0;
}

void UpdateHistoryCursor(void)
{
    int first, last, start, end;
    if (HistoryRowCount > 0) {
        GetVisibleHistoryRange(&first, &last);
        first = LinearHistoryRow(first);
        last = LinearHistoryRow(last);
        do {
            if (!GetMarkerRange(&start, &end))
                break;
            start = LinearHistoryRow(start);
            end = LinearHistoryRow(end);
            if (start > first)
                HistoryCursor = PreviousHistoryRow(HistoryCursor);
            if (end < last)
                HistoryCursor = NextHistoryRow(HistoryCursor);
        } while (start > first || end < last);
    }
}

void DrawHistoryMarker(int i, int row, int mode, int visible)
{
    struct HistoryRow *entry = &HistoryRows[row];
    int cell = 1;
    int palette;
    if (i == -2 || i == 35) {
        cell = 5;
        palette = 0;
    } else if (i == -1 || i == 34) {
        cell = 3;
        palette = 0;
    } else if (visible) {
        cell = 0;
        palette = entry->palette;
    } else {
        palette = 0;
    }
    DrawCellPalettePriority(GetMainSpriteList(), HISTORY_CELL, cell, 0, -4 * i, palette, 1);
}

void DrawHistoryMarkers(int mode)
{
    struct HistoryRow current, newer, older;
    int i = 0;
    int row;
    if (HistoryRowCount > 0) {
        row = PreviousHistoryRow(HistoryCursor);
        for (; i < 34; i++) {
            current = HistoryRows[row];
            DrawHistoryMarker(i, row, mode, IsHistoryMessageVisible(row, current.lines * 2 + 1));
            while (current.message == HistoryRows[row].message)
                row = PreviousHistoryRow(row);
            if (!HistoryRows[row].message || HistoryEnd == NextHistoryRow(row))
                break;
        }
        if (i == 34) {
            for (i = 0; i < 2; i++) {
                older = HistoryRows[row];
                DrawHistoryMarker(34 + i, row, mode, 0);
                while (older.message == HistoryRows[row].message)
                    row = PreviousHistoryRow(row);
                if (!HistoryRows[row].message || HistoryEnd == NextHistoryRow(row))
                    break;
            }
        }
        row = HistoryCursor;
        if (row != HistoryEnd) {
            for (i = 0; i < 2; i++) {
                newer = HistoryRows[row];
                if (!newer.message)
                    break;
                DrawHistoryMarker(-1 - i, row, mode, 0);
                while (newer.message == HistoryRows[row].message)
                    row = NextHistoryRow(row);
                if (row == HistoryEnd)
                    break;
            }
        }
    }
}

void GetHistoryRange(int *first, int *last)
{
    if (HistoryRowCount == HISTORY_LIMIT) {
        *first = HistoryEnd;
        *last = LinearHistoryRow(PreviousHistoryRow(HistoryEnd));
    } else {
        *first = 0;
        *last = HistoryEnd;
    }
}

void DrawHistoryNames(void)
{
    int offset = HistoryY & 7;
    int row, i, y;

    row = HistoryY >> 3;
    HistoryRowIndex(row);
    BeginHistoryNames();
    for (i = 0; i < VIEW_ROWS; i++) {
        const unsigned short *name = HistoryRows[row].name;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (*name) {
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (HistoryRows[row].name[0]) {
    #endif
            struct NameTag tag;
            int cells[3];
            int j;

            tag.box = FindHistoryName(name);
            tag.box->palette = HistoryRows[row].palette;
            if (tag.box->palette == 16)
                tag.box->palette = 0;
            y = (23 - i) * ROW_PIXELS - offset;
            DrawMessageSprites(tag.box, 0, y, 1, 0);
            if (HistoryRows[row].lines == 1) {
                cells[0] = 9;
                cells[1] = 10;
                cells[2] = 11;
            } else {
                cells[0] = 6;
                cells[1] = 7;
                cells[2] = 8;
            }
            for (j = 0; j < sizeof(cells) / sizeof(*cells); j++) {
                int x, width = tag.box->width;
                if (width <= 50)
                    x = 0;
                else
                    x = j * (width - 50) / 2;
                DrawCellPalettePriority(GetMainSpriteList(), HISTORY_CELL, cells[j],
                                        x, y, HistoryRows[row].palette, 1);
            }
        }
        row = PreviousHistoryRow(row);
    }
    EndHistoryNames();
}

void UpdateChatHistory(void)
{
    /* Unwrap both positions before easing towards the selected row.
     * 先将环形位置换算到同一段连续坐标，再逐帧靠近目标行。 */
    if (HistoryY != HistoryTarget * ROW_PIXELS) {
        int first, last, target, y;
        GetHistoryRange(&first, &last);
        target = LinearHistoryRow(HistoryTarget);
        if (target == first)
            target += HISTORY_ROWS;

        y = LinearHistoryRow(HistoryY >> 3) * ROW_PIXELS + (HistoryY & 7);
        if ((y >> 3) <= first && HistoryRowCount == HISTORY_LIMIT)
            y += HISTORY_HEIGHT;
        target *= ROW_PIXELS;

        if (target > y) {
            int step = (target - y) >> 3;
            if (step < 6)
                step = 6;
            y += step;
            if (target < y)
                y = target;
        } else if (target < y) {
            int step = (y - target) >> 3;
            if (step < 6)
                step = 6;
            y -= step;
            if (target > y)
                y = target;
        }
        while (y >= HISTORY_HEIGHT)
            y -= HISTORY_HEIGHT;
        HistoryY = y;
    }

    DrawFixedCellPriority(GetMainSpriteList(), HISTORY_CELL, 20, 1);
    DrawFixedCellPriority(GetMainSpriteList(), HISTORY_CELL, 21, 1);
    {
        struct IconSet rooms = PageIcons;
        DrawCellPriority(GetMainSpriteList(), HISTORY_CELL, rooms.cells[*GetRoomSelection()],
                         0, GetHistoryIconOffset(), 1);
    }
    {
        struct IconSet signals = AlternatePageIcons;
        DrawCellPriority(GetMainSpriteList(), HISTORY_CELL, signals.cells[GetRoomIconIndex(GetChatSignalLevel())],
                         0, -GetHistoryIconOffset(), 1);
    }
    StepHistoryIcons();
    DrawHistoryMarkers(0);
    DrawHistoryNames();
    UpdateHistoryCursor();
}

int ScrollChatMessage(int direction, int snap)
{
    int aligned = 0;
    int start = HistoryTarget;
    int row = start;

    if (HistoryY == start * ROW_PIXELS)
        aligned = 1;
    /* Several consecutive tile rows can belong to the same message.
     * 同一条消息可占多行，按消息首行指针寻找边界。 */
    if (direction > 0) {
        struct HistoryRow current;
        if (HistoryEnd == start)
            return 0;
        current = HistoryRows[start];
        while (current.message == HistoryRows[row].message) {
            HistoryTarget = row = NextHistoryRow(row);
            if (row == NextHistoryRow(HistoryEnd)) {
                HistoryTarget = start;
                break;
            }
        }
    } else if (direction < 0) {
        struct HistoryRow previous;
        HistoryTarget = row = PreviousHistoryRow(start);
        previous = HistoryRows[row];
        while (previous.message == HistoryRows[row].message) {
            HistoryTarget = row = PreviousHistoryRow(row);
            if (row == HistoryEnd) {
                HistoryTarget = start;
                break;
            }
        }
        if (!HistoryRows[HistoryTarget].message) {
            HistoryTarget = start;
            return 0;
        }
        if (HistoryTarget != start)
            HistoryTarget = NextHistoryRow(HistoryTarget);
    }
    if (aligned && snap)
        HistoryY = HistoryTarget * ROW_PIXELS;
    else if (snap)
        HistoryTarget = start;
    return 1;
}

void DrawChatHistory(void)
{
    u8 *tiles = HistoryTiles;
    u8 *map = (u8 *)HistoryMap;
    int offset = HistoryY & 7;
    int row = HistoryY >> 3;
    int index = HistoryRowIndex(row);
    int i;

    /* Copy from the bottom up, including one extra row for partial scrolling.
     * 自下向上复制，多取一行以便按像素滚动。 */
    for (i = 0; i < VIEW_ROWS; i++) {
        if (index >= 0) {
            u8 *pixels = tiles + row * TILE_BYTES;
            u8 *entries;
            CleanDataCacheRange(pixels, TILE_BYTES);
            LoadMainBg1Tiles(pixels, (VIEW_ROWS - 1 - i) * TILE_BYTES, TILE_BYTES);
            entries = map + row * MAP_BYTES;
            CleanDataCacheRange(entries, MAP_BYTES);
            LoadMainBg2Tilemap(entries, (VIEW_ROWS - 1 - i) * MAP_BYTES, MAP_BYTES);
        } else {
            ClearBuffer(GetMainBg1CharacterBase() + (VIEW_ROWS - 1 - i) * TILE_BYTES, TILE_BYTES);
            ClearBuffer(ResolveMainBg2TilemapAddress() + (VIEW_ROWS - 1 - i) * MAP_BYTES, MAP_BYTES);
        }
        row = PreviousHistoryRow(row);
        index--;
    }
    BG1_SCROLL = ((offset + 4) << 16) & 0x1ff0000;
    BG2_SCROLL = (offset << 16) & 0x1ff0000;
}

void AllocateChatHistory(void)
{
    if (!HistoryTiles)
        HistoryTiles = AllocUiMemory(HISTORY_ROWS * TILE_BYTES);
    if (!HistoryTilemap)
        HistoryTilemap = AllocUiMemory(0x1000);
    if (!HistoryMap)
        HistoryMap = AllocUiMemory((HISTORY_ROWS + 2) * MAP_BYTES);
    if (!HistoryRows)
        HistoryRows = AllocUiMemory(HISTORY_ROWS * sizeof(struct HistoryRow));
}

void JumpToLatestMessage(void)
{
    HistoryCursor = HistoryTarget = HistoryEnd;
}
