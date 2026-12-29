#ifndef SETTINGS_FLASH_H
#define SETTINGS_FLASH_H

#include "types.h"
#include "system_language.h"

struct SettingsRecord {
    struct UserSettings settings;
    u16 sequence;
    u16 crc;
    u8 unused[12];
};

extern struct SettingsRecord SettingsBuffer[2];

void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
void ReceiveFlashReply(u32 tag, u32 data, int error);
void ReadFlash(u32 offset, u32 size, void *dst);
void WriteFlash(u32 offset, u32 size, const void *src);

#endif
