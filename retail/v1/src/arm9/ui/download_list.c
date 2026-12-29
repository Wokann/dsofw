#include "nitro/mi.h"
#include "types.h"
#include "button_layouts.h"
#include "ui_sound.h"
#include "messages.h"
#include "layout.h"
#include "ui_controls.h"
#include "graphics_load.h"
#include "dialog.h"
#include "text_layouts.h"
#include "cell_layouts.h"

#include "download_list.h"
#include "sprite.h"

extern const u16 EmptyText[2];
u16 *WriteTwoDigits(u16 *dst, int value);
void ResetDownloadEntry(struct DownloadEntry *entry);
void AppendDownloadEntry(struct DownloadList *list, struct DownloadChain *chain, struct DownloadEntry *entry);
/* Title, nickname, player count. / 标题、昵称、人数。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define LIST_STEP 1
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define LIST_STEP 1L
#endif

static const unsigned char DownloadTextIndices[4] __attribute__((aligned(4))) = { 1, 0, 2, 0 };
void UnlinkDownloadEntry(struct DownloadList *list, struct DownloadChain *chain, struct DownloadEntry *entry);

void ResetDownloadArrows(int *arrows)
{
    arrows[0] = -48;
    arrows[1] = 48;
}

void MoveDownloadArrows(int *arrows, int top, int count)
{
    int target[2];
    int i;

    if (top)
        target[0] = 0;
    else
        target[0] = -48;
    if (top + VISIBLE_ROWS < count)
        target[1] = 0;
    else
        target[1] = 48;
    for (i = 0; i < 2; i++) {
        if (arrows[i] < target[i])
            arrows[i] += 4;
        else if (arrows[i] > target[i])
            arrows[i] -= 4;
    }
}

void ResetDownloadCursor(int *cursor)
{
    *cursor = 128;
}

void MoveDownloadCursor(struct DownloadEntry *entry, int *cursor)
{
    if (entry) {
        int y = entry->targetY >> 12;
        if (*cursor < y)
            *cursor += 8;
        else if (*cursor > y)
            *cursor -= 8;
    } else {
        ResetDownloadCursor(cursor);
    }
}

struct DownloadEntry *FindDownloadEntry(struct DownloadList *list, int index)
{
    struct DownloadEntry *entry;
    for (entry = list->chain.first; entry; entry = entry->next) {
        if (entry->index == index)
            return entry;
    }
    return 0;
}

void FollowDownloadCursor(struct DownloadList *list)
{
    if (list->selected - list->top >= VISIBLE_ROWS)
        list->top = list->top + LIST_STEP;
    else if (list->top > list->selected)
        list->top = list->top - LIST_STEP;
}

void FollowDownloadScroll(struct DownloadList *list)
{
    if (list->selected - list->top >= VISIBLE_ROWS)
        list->selected = list->selected - LIST_STEP;
    else if (list->selected < list->top)
        list->selected = list->selected + LIST_STEP;
}

void NumberDownloadEntries(struct DownloadList *list)
{
    struct DownloadEntry *entry;
    int i = 0;
    for (entry = list->chain.first; entry; entry = entry->next, i++)
        entry->index = i;
}

void UpdatePlayerCounts(struct DownloadList *list, struct DownloadUi *ui)
{
    struct DownloadEntry *entry;
    const struct DownloadScan *scan = ui->list;

    for (entry = list->chain.first; entry; entry = entry->next) {
        if (entry->row && (scan->mask & (1 << entry->slot))) {
            const struct DownloadHost *host = entry->host;
            u16 text[6];
            WriteTwoDigits(text, host->players);
            WriteTwoDigits(text + 3, host->capacity);
            text[2] = '/';
            text[5] = 0;
            DrawMessageText(&entry->row->text[2], text);
        }
    }
}

void PrepareDownloadRow(struct DownloadList *list, struct DownloadEntry *entry)
{
    int i, j;
    for (i = 0; i < ROW_BUFFERS; i++) {
        if (!list->rows[i].used) {
            const struct DownloadHost *host = entry->host;
            u16 title[49];
            u16 name[11];

            entry->row = &list->rows[i];
            MIi_CpuCopyFast(host->tiles, entry->row->tiles, sizeof(host->tiles));
            MIi_CpuCopyFast(host->palette, entry->row->colors, sizeof(host->palette));
            for (j = 0; j < 49; j++)
                title[j] = 0;
            for (j = 0; j < 11; j++)
                name[j] = 0;
            for (j = 0; j < 48; j++)
                title[j] = host->title[j];
            for (j = 0; j < 10; j++)
                name[j] = host->name[j];

            DrawMessageText(&list->rows[i].text[0], title);
            DrawMessageText(&list->rows[i].text[1], name);
            DrawMessageText(&list->rows[i].text[2], EmptyText);
            entry->row->used = 1;
            entry->row->upload = 1;
            break;
        }
    }
}

void AddDownloadHost(struct DownloadList *list, struct DownloadUi *ui, int slot)
{
    const struct DownloadScan *scan = ui->list;
    int i;

    for (i = 0; i < HOSTS; i++) {
        struct DownloadEntry *entry = &list->entries[i];
        if (!entry->active) {
            AppendDownloadEntry(list, &list->chain, entry);
            entry->active = 1;
            entry->slot = slot;
            entry->host = &scan->hosts[slot];
            break;
        }
    }
}

int PositionDownloadEntries(struct DownloadList *list)
{
    struct DownloadEntry *entry;
    int changed = 0;

    /* Row positions use 12 fractional bits, with 32 pixels per row.
     * 行位置用 12 位小数表示，每行高 32 像素。 */
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!list->count)
        list->selected = 0;
#endif
    if (list->selected >= list->count && list->selected > 0)
        list->selected = list->count - 1;
    if (list->top && list->count - list->top < VISIBLE_ROWS) {
        if (list->count > VISIBLE_ROWS)
            list->top = list->count - VISIBLE_ROWS;
        else
            list->top = 0;
    }

    for (entry = list->chain.first; entry; entry = entry->next) {
        if (entry->index < list->top) {
            if (entry->targetY != -(64 << 12)) {
                entry->startY = entry->targetY;
                entry->targetY = -(64 << 12);
                changed = 1;
            }
        } else if (entry->index > list->top + 2) {
            if (entry->targetY != (128 << 12)) {
                entry->startY = entry->targetY;
                entry->targetY = 128 << 12;
                changed = 1;
            }
        } else if (entry->targetY != ((entry->index - list->top) << 17)) {
            if (!entry->row)
                PrepareDownloadRow(list, entry);
            entry->startY = entry->targetY;
            entry->targetY = (entry->index - list->top) << 17;
            changed = 1;
        }
    }
    return changed;
}

#define SUB_ALPHA (*(volatile u16 *)0x04001052)

void BrowseDownloads(struct DownloadList *list, struct DownloadUi *ui)
{
    const struct DownloadScan *scan = ui->list;
    struct DownloadEntry *entry, *next;
    int remove = 0;
    int i;

    for (i = 0; i < HOSTS; i++) {
        if (scan->mask & (1 << i)) {
            int found = 0;
            for (entry = list->chain.first; entry; entry = entry->next) {
                if (entry->slot == i)
                    found = 1;
            }
            if (!found) {
                PlayUiSound(SFX_DOWNLOAD_FOUND);
                AddDownloadHost(list, ui, i);
            }
        }
    }
    for (entry = list->chain.first; entry; entry = next) {
        next = entry->next;
        if (!(scan->mask & (1 << entry->slot))) {
            remove = 1;
            entry->removing = 1;
        }
    }
    NumberDownloadEntries(list);
    if (remove) {
        list->frames = 0;
        list->mode = REMOVE;
    } else {
        UpdateTouchButtons(&list->controls, &ButtonLayouts.download);
        if (list->selected > 0 && CheckKeyRepeat(0x40)) {
            PlayUiSound(SFX_FOCUS);
            list->selected = list->selected - LIST_STEP;
            FollowDownloadCursor(list);
        } else if (list->selected < list->count - 1 && CheckKeyRepeat(0x80)) {
            PlayUiSound(SFX_FOCUS);
            list->selected = list->selected + LIST_STEP;
            FollowDownloadCursor(list);
        } else if (list->count - list->top > VISIBLE_ROWS && !list->arrows[1]
                   && CheckButtonRepeat(&list->controls, 2)) {
            PlayUiSound(SFX_FOCUS);
            list->top = list->top + LIST_STEP;
            FollowDownloadScroll(list);
        } else if (list->top && !list->arrows[0] && CheckButtonRepeat(&list->controls, 1)) {
            PlayUiSound(SFX_FOCUS);
            list->top = list->top - LIST_STEP;
            FollowDownloadScroll(list);
        }
        if (PositionDownloadEntries(list)) {
            list->frames = 0;
            list->mode = SCROLL;
        }
    }
}

void ScrollDownloads(struct DownloadList *list)
{
    struct DownloadEntry *entry;

    list->frames = list->frames + LIST_STEP;
    if (list->frames <= 16) {
        for (entry = list->chain.first; entry; entry = entry->next) {
            if (entry->y != entry->targetY)
                entry->y = (entry->targetY * list->frames + entry->startY * (16 - list->frames)) / 16;
        }
    } else {
        for (entry = list->chain.first; entry; entry = entry->next) {
            if (entry->index < list->top || entry->index >= list->top + VISIBLE_ROWS) {
                if (entry->row) {
                    entry->row->used = 0;
                    entry->row = 0;
                }
            }
        }
        ClearInputKeys(0xc0);
        list->mode = BROWSE;
    }
}

void RemoveDownloads(struct DownloadList *list)
{
    list->frames = list->frames + LIST_STEP;
    if (list->frames <= 10) {
        int alpha = list->frames * 16 / 10;
        SUB_ALPHA = (16 - alpha) | (alpha << 8);
    } else {
        struct DownloadEntry *entry, *next;
        list->frames = 0;
        for (entry = list->chain.first; entry; entry = next) {
            next = entry->next;
            if (entry->removing) {
                if (entry->row)
                    entry->row->used = 0;
                entry->row = 0;
                entry->active = 0;
                entry->removing = 0;
                UnlinkDownloadEntry(list, &list->chain, entry);
            }
        }
        list->mode = BROWSE;
    }
}

void UploadDownloadIcons(struct DownloadList *list)
{
    int i;
    for (i = 0; i < ROW_BUFFERS; i++) {
        struct DownloadRow *row = &list->rows[i];
        if (row->upload && row->tileOffset) {
            LoadSubObjTiles(row->tiles, row->tileOffset, sizeof(row->tiles));
            LoadSubObjPalette(row->colors, row->palette * 32, sizeof(row->colors));
        }
    }
}

void ResetDownloadControls(struct DownloadList *list)
{
    ResetDownloadArrows(list->arrows);
    ResetDownloadCursor(&list->cursor);
    ResetTouchButtons(&list->controls);
    list->hitbox = GetButtonBounds(&ButtonLayouts.download, 0);
}

static inline void ClearListMemory(void *dst, u32 size)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, dst, size);
}

void InitDownloadList(struct DownloadList *list)
{
    void *context = ResetSubTextContext();
    int i, j;
    ClearListMemory(list, sizeof(*list));

    for (i = 0; i < ROW_BUFFERS; i++) {
        for (j = 0; j < 3; j++)
            InitLayoutText(context, &list->rows[i].text[j], &TextLayouts.wireless, DownloadTextIndices[j]);
        list->rows[i].tileOffset = 0x1f800 + i * 512;
        list->rows[i].palette = i + 10;
    }
    ResetDownloadControls(list);
}

void ClearDownloadList(struct DownloadList *list)
{
    int i;
    for (i = 0; i < HOSTS; i++)
        ResetDownloadEntry(&list->entries[i]);
    list->chain.first = 0;
    list->chain.last = 0;
    list->count = 0;
    list->selected = 0;
    list->top = 0;
    list->frames = 0;
    for (i = 0; i < ROW_BUFFERS; i++) {
        struct DownloadRow *row = &list->rows[i];
        row->used = 0;
        row->upload = 0;
    }
    ResetDownloadControls(list);
}

void FadeDownloadList(struct DownloadList *list)
{
    struct DownloadEntry *entry;
    SUB_ALPHA = 16;
    for (entry = list->chain.first; entry; entry = entry->next)
        entry->removing = 1;
    list->mode = REMOVE;
    list->frames = 0;
}

void ResetDownloadEntry(struct DownloadEntry *entry)
{
    ClearListMemory(entry, sizeof(*entry));
    entry->targetY = 128 << 12;
    entry->y = entry->targetY;
}

void AppendDownloadEntry(struct DownloadList *list, struct DownloadChain *chain, struct DownloadEntry *entry)
{
    ResetDownloadEntry(entry);
    if (chain->first) {
        chain->last->next = entry;
        entry->prev = chain->last;
        chain->last = entry;
    } else {
        chain->first = chain->last = entry;
    }
    list->count = list->count + LIST_STEP;
}

void UnlinkDownloadEntry(struct DownloadList *list, struct DownloadChain *chain, struct DownloadEntry *entry)
{
    if (chain->first == entry && chain->last == entry) {
        chain->first = chain->last = 0;
    } else if (chain->first == entry) {
        entry->next->prev = 0;
        chain->first = entry->next;
    } else if (chain->last == entry) {
        entry->prev->next = 0;
        chain->last = entry->prev;
    } else {
        entry->prev->next = entry->next;
        entry->next->prev = entry->prev;
    }
    list->count = list->count - LIST_STEP;
}

void UpdateDownloadCursor(struct DownloadList *list)
{
    MoveDownloadArrows(list->arrows, list->top, list->count);
    MoveDownloadCursor(FindDownloadEntry(list, list->selected), &list->cursor);
}

void UpdateDownloadEntries(struct DownloadList *list, struct DownloadUi *ui)
{
    switch (list->mode) {
    case BROWSE:
        BrowseDownloads(list, ui);
        break;
    case SCROLL:
        ScrollDownloads(list);
        break;
    case REMOVE:
        RemoveDownloads(list);
        break;
    }
    UpdatePlayerCounts(list, ui);
}

#define DOWNLOAD_CELL &MenuCells, &CellLayouts.wireless

static inline void DrawHostIcon(u32 tile, u32 palette, int y, int blend)
{
    union Sprite icon;
    icon.words[0] = ((y + 48) & 255) | (blend << 10) | 0x800f0000;
    icon.halves[2] = (palette << 12) | tile;
    AppendSprite(GetSubSpriteList(), &icon, 0);
}

void DrawDownloadList(struct DownloadList *list)
{
    struct DownloadEntry *entry;
    int signal;
    struct SpriteList *sprites = GetSubSpriteList();

    if (FindDownloadEntry(list, list->selected))
        DrawCell(sprites, DOWNLOAD_CELL, 7, 0, list->cursor);
    DrawCellPalette(sprites, DOWNLOAD_CELL, 2, 0, list->arrows[0], GetButtonPalette(&list->controls, 1));
    DrawCellPalette(sprites, DOWNLOAD_CELL, 1, 0, list->arrows[1], GetButtonPalette(&list->controls, 2));

    for (entry = list->chain.first; entry; entry = entry->next) {
        int y = entry->y >> 12;
        if (entry->row) {
            int blend;
            int i;

            if (entry->removing)
                blend = 1;
            else
                blend = 0;
            DrawHostIcon(entry->row->tileOffset >> 7, entry->row->palette, y, blend);

            /* The host reports signal levels 0–3. / 信号强度取 0 至 3。 */
            switch (entry->host->signal) {
            case 0: signal = 3; break;
            case 1: signal = 4; break;
            case 2: signal = 5; break;
            case 3: signal = 6; break;
            }
            DrawBlendedCell(sprites, DOWNLOAD_CELL, signal, 0, y, blend);
            if (entry->row) {
                for (i = 0; i < 3; i++)
                    DrawMessageSprites(&entry->row->text[i], 0, y, 0, blend);
            }
            DrawBlendedCell(sprites, DOWNLOAD_CELL, 0, 0, y, blend);
        }
    }
}

int GetDownloadSelection(struct DownloadList *list)
{
    int slot = -1;
    struct DownloadEntry *entry = FindDownloadEntry(list, list->selected);

    if (entry)
        slot = entry->slot;
    return slot;
}

int ChooseDownload(struct DownloadList *list)
{
    int selected = 0;
    int i;

    if (list->mode == BROWSE) {
        if (DialogChoiceSelected(0)) {
            selected = 1;
        } else {
            for (i = list->top; i < list->top + VISIBLE_ROWS && i < list->count; i++) {
                /* Keep the alignment bits when moving the shared hitbox.
                 * 移动共用触摸框时保留高四位对齐信息。 */
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                list->hitbox->y.position = (short)(48 + (i - list->top) * 32);
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                struct ButtonBounds *box = list->hitbox;
                *(short *)&box->y = (*(short *)&box->y & ~0x0FFF)
                    | ((short)(48 + (i - list->top) * 32) & 0x0FFF);
            #endif

                if (GetTouchState() == 1 && HitTestButtons(&ButtonLayouts.download, GetTouchX(), GetTouchY()) == 0) {
                    list->selected = i;
                    selected = 1;
                    break;
                }
            }
        }
    }
    return selected;
}
