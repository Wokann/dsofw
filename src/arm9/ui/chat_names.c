#include "nitro/mi.h"
#include "types.h"
#include "chat_names.h"
#include "byte_memory.h"
#include "message_box.h"
#include "messages.h"
#include "text_layouts.h"
#include "utf16.h"

struct HistoryName {
    u16 text[11];
    struct MessageBox box;
    u8 occupied, visible;
};

enum { NAME_SLOTS = 10 };

static struct HistoryName HistoryNames[NAME_SLOTS];

struct HistoryName *FindFreeHistoryName(struct HistoryName *names);
struct HistoryName *CacheHistoryName(struct HistoryName *names, const u16 *text);

static inline void ClearBuffer(void *dst, u32 size)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, dst, size);
}

void InitHistoryNames(void)
{
    int i;
    ClearBuffer(HistoryNames, sizeof(HistoryNames));
    for (i = 0; i < NAME_SLOTS; i++)
        InitLayoutText(ResetMainTextContext(), &HistoryNames[i].box, &TextLayouts.network, 1);
}

void BeginHistoryNames(void)
{
    int i;
    for (i = 0; i < NAME_SLOTS; i++)
        HistoryNames[i].visible = 0;
}

struct MessageBox *FindHistoryName(const u16 *name)
{
    struct HistoryName *slot = CacheHistoryName(HistoryNames, name);
    slot->visible = 1;
    return &slot->box;
}

/* Release cached names that were not drawn this frame.
 * 释放本帧没有显示的昵称，文本框保留给后续消息。 */
void EndHistoryNames(void)
{
    int i;
    for (i = 0; i < NAME_SLOTS; i++) {
        struct HistoryName *slot = &HistoryNames[i];
        if (slot->occupied && !slot->visible) {
            ClearBuffer(slot->text, sizeof(slot->text));
            slot->occupied = 0;
        }
    }
}

struct HistoryName *CacheHistoryName(struct HistoryName *names, const u16 *text)
{
    int i;
    struct HistoryName *slot;
    for (i = 0; i < NAME_SLOTS; i++) {
        if (!Utf16StrNCmp(names[i].text, text, 10))
            return &names[i];
    }
    slot = FindFreeHistoryName(names);
    MIi_CpuCopyFast(text, slot->text, sizeof(slot->text));
    DrawMessageText(&slot->box, slot->text);
    slot->occupied = 1;
    return slot;
}

struct HistoryName *FindFreeHistoryName(struct HistoryName *names)
{
    int i;
    for (i = 0; i < NAME_SLOTS; i++) {
        if (!names[i].occupied)
            return &names[i];
    }
    /* Reuse slot zero if all ten slots are occupied.
     * 缓存已满时复用第一个位置。 */
    return names;
}
