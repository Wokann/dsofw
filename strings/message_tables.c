#include "messages.h"
#include "text_data.h"

extern const struct MessageBank Messages_Japanese;
extern const struct MessageBank Messages_English;
extern const struct MessageBank Messages_French;
extern const struct MessageBank Messages_German;
extern const struct MessageBank Messages_Italian;
extern const struct MessageBank Messages_Spanish;
extern const struct MessageBank Messages_Chinese;
extern const struct MessageBank Messages_Korean;

u16 EmptyMessageText[] = UTF16("X");
u16 FallbackCharacter[] = UTF16("@");

struct BankList MessageBanks = {{
#ifdef EXTEND_8_LANGUAGES
    &Messages_Japanese, &Messages_English, &Messages_French, &Messages_German,
    &Messages_Italian, &Messages_Spanish, &Messages_Chinese, &Messages_Korean,
#elif FW_REGION == INTL
    &Messages_Japanese, &Messages_English, &Messages_French,
    &Messages_German, &Messages_Italian, &Messages_Spanish,
#elif FW_REGION == IQUE
    &Messages_Chinese, &Messages_English, &Messages_French,
    &Messages_German, &Messages_Italian, &Messages_Spanish,
    &Messages_Chinese,
#elif FW_REGION == KOR
    &Messages_Japanese, &Messages_English, &Messages_French,
    &Messages_German, &Messages_Korean, &Messages_Spanish,
    &Messages_Japanese, &Messages_Korean,
#endif
}};

/* Message ID to layout entry. / 消息编号对应的布局条目。 */
u16 MessageLayoutEntries[] = {
    1, 2, 0, 3, 3, 3, 0, 0, 0, 0, 0, 0,
    2, 4, 6, 8, 0, 1, 2, 2, 1, 0, 0, 1,
    0, 2, 1, 3, 0, 1, 2, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 2, 2, 3,
    3, 3, 3, 4, 0, 1, 2, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 1, 2, 4, 3, 0, 1, 5,
    8, 9, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 2, 10, 7, 1,
    5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 3, 4, 0, 0, 0, 3,
    2, 2, 2, 1, 1, 2, 0, 0,
#ifdef EXTEND_PASSME
    3,
#endif
};
