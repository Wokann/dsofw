#ifndef USER_SETTINGS_H
#define USER_SETTINGS_H

#include "types.h"

enum Language {
    JAPANESE, ENGLISH, FRENCH, GERMAN, ITALIAN, SPANISH, CHINESE, KOREAN
};

/* Each firmware offers six choices. / 每版固件提供六个语言选项。 */
enum { LANGUAGE_COUNT = 6 };

struct ProfileName {
    u16 text[10];
    unsigned char length;
};

struct ProfileMessage {
    u16 text[26];
    unsigned char length;
};

struct AlarmSettings {
    unsigned char hour, minute;
    u16 unknown[2];
};

struct Birthday {
    unsigned char month, day;
};

struct UserProfile {
    unsigned char theme : 4;
    struct Birthday birthday;
    struct ProfileName name;
    struct ProfileMessage message;
};

struct TouchReference {
    u16 x, y;
    unsigned char pixelX, pixelY;
};

/* ARM9's copy in shared RAM. / 共享内存中的用户设置副本。 */
struct UserSettings {
    unsigned char version, reserved;
    struct UserProfile profile;
    struct AlarmSettings alarm;
    struct TouchReference touch[2];
    union {
        u16 options;
        struct {
            u16 language : 3;
            u16 gbaOnTouchScreen : 1;
            u16 brightness : 2;
            u16 autoBoot : 1;
            u16 : 2;
            u16 option9 : 1;
            u16 option10 : 1;
            u16 option11 : 1;
            u16 option12 : 1;
            u16 option13 : 1;
            u16 option14 : 1;
            u16 option15 : 1;
        };
    };
    unsigned char rtcYear, rtcAdjustment;
    long long rtcOffset;
};

#define USER_SETTINGS ((struct UserSettings *)0x027FFC80UL)

int GetUserTheme(void);

const u16 *CopyUserName(void);
const u16 *CopyUserMessage(void);

#endif
