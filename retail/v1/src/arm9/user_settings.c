#include "arm9/cache.h"
#include "settings_flash.h"
#include "boot_shared.h"

#define SETTINGS_OFFSET (*(volatile u32 *)0x027ff868)
#define PAGE_SIZE 0x100
#define SETTINGS_VERSION 5
#define NO_COPY 0xff

static u16 activeCopy = NO_COPY;
static u16 nextSequence;

void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
void Arm9SwiCpuSet(const void *src, void *dst, u32 mode);
u32 Arm9SwiGetCrc16(u32 seed, const void *src, u32 size);
int SelectValidUserSettingsCopy(const struct SettingsRecord *copies);
static void SanitizeUserSettings(struct UserSettings *settings);

static inline u8 NextSequence(u16 sequence)
{
    return (sequence + 1) & 0x7f;
}

int LoadAndSelectUserSettings(struct UserSettings *settings)
{
    int failed = 0;
    struct SettingsRecord *copies = SettingsBuffer;

    Arm9SetPxiReceiveCallback(4, ReceiveFlashReply);
    ReadFlash(SETTINGS_OFFSET, sizeof(*copies), copies);
    ReadFlash(SETTINGS_OFFSET + PAGE_SIZE, sizeof(*copies), &SettingsBuffer[1]);
    InvalidateDataCacheRange(copies, sizeof(SettingsBuffer));

    if (SelectValidUserSettingsCopy(copies)) {
        failed = 1;
        nextSequence = 1;
    } else {
        struct SettingsRecord *copy = &copies[activeCopy];
        nextSequence = NextSequence(copy->sequence);
        if (settings) {
            Arm9SwiCpuSet(copy, settings, sizeof(*settings) / 2);
            SanitizeUserSettings(settings);
        }
    }
    return failed;
}

static void SanitizeUserSettings(struct UserSettings *settings)
{
    if (settings->profile.birthday.month > 12 || settings->profile.birthday.day > 31) {
        settings->profile.birthday.month = 1;
        settings->profile.birthday.day = 1;
    }
    if (settings->profile.name.length > 10)
        settings->profile.name.length = 0;
    if (settings->profile.message.length > 26)
        settings->profile.message.length = 0;
    if (settings->alarm.hour > 23 || settings->alarm.minute > 59) {
        settings->alarm.hour = 0;
        settings->alarm.minute = 0;
    }
    if (settings->language >= (unsigned)LANGUAGE_COUNT)
        settings->language = ENGLISH;
}

void SaveUserSettings(struct UserSettings *settings)
{
    struct SettingsRecord *copy = SettingsBuffer;

    u32 offset;

    if (activeCopy == NO_COPY && LoadAndSelectUserSettings(0))
        activeCopy = 0;

    settings->version = SETTINGS_VERSION;
    copy->settings = *settings;

    copy->crc = Arm9SwiGetCrc16(0xffff, copy, sizeof(*settings));
    copy->sequence = nextSequence;
    nextSequence = NextSequence(nextSequence);

    activeCopy ^= 1;
    offset = SETTINGS_OFFSET + activeCopy * PAGE_SIZE;
    CleanAndInvalidateDataCacheRange(copy, sizeof(*copy));
    WriteFlash(offset, sizeof(*copy), copy);
}

int SelectValidUserSettingsCopy(const struct SettingsRecord *copies)
{
    u16 valid = 0;
    u16 i;

    for (i = 0; i < 2; i++) {
        const struct SettingsRecord *copy = &copies[i];
        u32 crc = Arm9SwiGetCrc16(0xffff, copy, sizeof(copy->settings));
        if (crc == copy->crc &&
            copy->sequence < 128 && copy->settings.version == SETTINGS_VERSION) {
            valid |= 1 << i;
        }
    }
    /* The counter wraps from 127 to 0. / 更新计数从 127 回绕到 0。 */
    if (valid == 3) {
        u8 next = NextSequence(copies[0].sequence);
        if (next == copies[1].sequence)
            activeCopy = 1;
        else
            activeCopy = 0;
    } else if (valid) {
        for (activeCopy = 0; activeCopy < 2; activeCopy++) {
            if (valid & (1 << activeCopy))
                break;
        }
    } else {
        return 1;
    }
    return 0;
}
