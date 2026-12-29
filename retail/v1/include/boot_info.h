#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include "boot_launch.h"
#include "slot2.h"

struct BootInfo {
    u32 cardId;
    u32 reserved;
    u16 cardHeaderCrc;
    u8 unknown[6];
    u16 bios7Crc;
    short secureDisable, hasSerialDebugger;
    u8 reserved16;
    u8 random;
};

struct BootScratch {
    struct BootInfo info;
    u8 rtc;
    u8 reserved[0x37];
    u16 bios7Crc;
};

struct LaunchWork {
    const struct UiEntrypoints *entries;

#if FW_REGION == INTL
    u8 reserved[0x14];
#elif FW_REGION == IQUE
    u8 reserved[0xc];
#elif FW_REGION == KOR
    u8 reserved[4];
#endif

    struct GbaHeader gba;
};

extern struct LaunchWork LaunchWork;

struct ImageRange {
    u32 start, length;
};

struct CardHeader {
    u8 start[0x20];
    u32 arm9Offset;
    u32 arm9Entry;
    struct ImageRange arm9;
    u32 arm7Offset, arm7Entry;
    struct ImageRange arm7;
    u8 reserved40[0x20];
    u32 control;
    u8 reserved64[4];
    u32 bannerOffset;
    u8 reserved6c[0x14];
    u32 usedRomSize;
    u8 reserved84[0x3c];
    u16 logo[78];
    u16 logoCrc, headerCrc;
};

#define CARD_HEADER ((struct CardHeader *)0x027ffe00)
#define BOOT_INFO ((struct BootInfo *)0x027ffc00)
#define SCRATCH ((struct BootScratch *)0x027ff800)

void ClassifyCardTrailer(void);
void LoadBootSettings(void);
void ApplyTouchCalibration(void);
void ApplyRtcAdjustment(void);
int CardHeaderCrcMatches(void);
int MatchesBiosLogo(const u16 *logo);
void ReadSlot2Identity(void);
void PublishBootInfo(void);
void CacheCardBanner(void);
void DecompressAndCheckP5(void);
void VerifyStagedFirmware(void);
void DecompressAndCheckP3P4(void);
int SendBootWord(u32 word);

#endif
