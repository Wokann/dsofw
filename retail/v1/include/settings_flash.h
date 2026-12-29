#ifndef SETTINGS_FLASH_H
#define SETTINGS_FLASH_H

#include "types.h"
#include "system_language.h"

struct SettingsRecord {
    struct UserSettings settings;
    u16 sequence;
    u16 crc;
#if FW_REGION == INTL
    u8 unused[12];
#elif FW_REGION == IQUE || FW_REGION == KOR
    struct LanguageSettings extended;
    u16 extendedCrc;
#endif
};

extern struct SettingsRecord SettingsBuffer[2];

void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
void ReceiveFlashReply(u32 tag, u32 data, int error);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void ReadFlash(u32 offset, u32 size, void *dst);
    void WriteFlash(u32 offset, u32 size, const void *src);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { FLASH_READ = 1, FLASH_WRITE = 2 };
    int TransferSettings(int operation, u32 offset, u32 size, void *buffer);
#endif

#endif
