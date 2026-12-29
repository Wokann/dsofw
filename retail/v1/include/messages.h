#ifndef MESSAGES_H
#define MESSAGES_H

#include "linked_list.h"

struct TextContext {
    struct LinkedList list;
    unsigned short first, next, isMain;
    unsigned char *tiles;
};
struct MessageBank;

#if FW_REGION == INTL
    enum { MESSAGE_BANK_COUNT = 6 };
#elif FW_REGION == IQUE
    enum { MESSAGE_BANK_COUNT = 7 };
#elif FW_REGION == KOR
    enum { MESSAGE_BANK_COUNT = 8 };
#endif

struct BankList {
    const struct MessageBank *bank[MESSAGE_BANK_COUNT];
};

extern struct BankList MessageBanks;
extern unsigned short MessageLayoutEntries[];
extern unsigned short EmptyMessageText[];
extern unsigned short FallbackCharacter[];

struct TextContext *ResetMainTextContext(void);
struct TextContext *ResetSubTextContext(void);
void InitTextContext(struct TextContext *context, unsigned long tileBytes);

void UploadTextTiles(struct TextContext *context);

void InitMessageBanks(void);
void SetMessageLanguage(int language);
const unsigned short *GetMessage(int id);
const unsigned short *GetMessageInLanguage(int id, int language);
unsigned GetMessageLayoutEntry(int id);

#endif
