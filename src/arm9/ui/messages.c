#include "types.h"
#include "system_language.h"
#include "font.h"
#include "messages.h"

struct MessageFile {
    char magic[8];
    u32 size;
    int sections;
    u8 encoding, reserved[15];
};

struct Section {
    u32 tag, size;
};

struct MessageIndex {
    const u32 *offsets;
    const u8 *data;
};

int MessageLanguage;
struct MessageIndex MessageIndexes[MESSAGE_BANK_COUNT];
u16 MessageBuffer[512];

static void IndexMessages(const struct MessageFile *file, struct MessageIndex *index)
{
    int i;
    int count = file->sections;
    const struct Section *section = (const struct Section *)(file + 1);
    index->offsets = 0;
    index->data = 0;
    for (i = 0; i < count; i++) {
        switch (section->tag) {
        case 0x31464E49: /* INF1 */
            index->offsets = (const u32 *)((const u8 *)section + 16);
            break;
        case 0x31544144: /* DAT1 */
            index->data = (const u8 *)section + 8;
            break;
        }
        section = (const struct Section *)((const u8 *)section + section->size);
    }
}

void InitMessageBanks(void)
{
    struct BankList files = MessageBanks;
    int i;
    for (i = 0; i < MESSAGE_BANK_COUNT; i++)
        IndexMessages((const struct MessageFile *)files.bank[i], &MessageIndexes[i]);
    MessageLanguage = SYSTEM_LANGUAGE;
}

void SetMessageLanguage(int language)
{
    MessageLanguage = language;
}

const u16 *GetMessage(int id)
{
    return GetMessageInLanguage(id, MessageLanguage);
}

unsigned GetMessageLayoutEntry(int id)
{
    return MessageLayoutEntries[id];
}

const u16 *GetMessageInLanguage(int id, int language)
{
    const u8 *src = MessageIndexes[language].data + MessageIndexes[language].offsets[id & 0xffff];
    u16 *dst = MessageBuffer;

    /* The six banks use only one- to three-byte UTF-8 sequences.
     * 六种语言的文本只使用一到三个字节的 UTF-8 序列。 */
    while (*src) {
        if (*src < 0x80) {
            *dst = *src;
            src++;
        } else if (*src >= 0xe0) {
            int high = ((src[0] & 15) << 4) | ((src[1] >> 2) & 15);
            int low = ((src[1] & 3) << 6) | (src[2] & 63);
            *dst = (high << 8) | low;
            src += 3;
        } else if ((*src & 0xe0) == 0xc0) {
            u16 high = (src[0] & 0x1c) >> 2;
            int low = (u16)((src[0] & 3) << 6) | (u16)(src[1] & 63);
            *dst = (high << 8) | low;
            src += 2;
        }
        dst++;
    }
    *dst = 0;
    return MessageBuffer;
}
