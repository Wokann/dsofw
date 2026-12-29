#include "arm9/cache.h"
#include "settings_flash.h"
#include "boot_shared.h"

#define SETTINGS_OFFSET (*(volatile u32 *)0x027ff868)
#define PAGE_SIZE 0x100
#define SETTINGS_VERSION 5
#define NO_COPY 0xff

static u16 activeCopy = NO_COPY;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    static u16 nextSequence;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #if FW_REGION == INTL
        static u16 nextSequence __attribute__((aligned(4)));
    #elif FW_REGION == IQUE || FW_REGION == KOR
        extern u16 nextSequence;
    #endif
    volatile int flashReplyReady;
    void Arm9SwiWaitByLoop(u32 count);
#endif

void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
void Arm9SwiCpuSet(const void *src, void *dst, u32 mode);
u32 Arm9SwiGetCrc16(u32 seed, const void *src, u32 size);
int SelectValidUserSettingsCopy(const struct SettingsRecord *copies);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
static void SanitizeUserSettings(struct UserSettings *settings);
#elif FW_REGION == INTL && FW_INTL_VERSION >= 3
static int ValidSettingsFields(const struct UserSettings *settings);
#elif FW_REGION == IQUE || FW_REGION == KOR
struct LanguageSettings ExtendedLanguage __attribute__((aligned(4)));
static int ValidSettingsFields(const struct SettingsRecord *copy);
static inline int HasLanguageExtension(void)
{
    #if FW_REGION == IQUE
        unsigned console = BOOT_SHARED->console;
        return console != 0xff && (console & 0x40);
    #elif FW_REGION == KOR
        return 1;
    #endif
}
#endif

static inline u8 NextSequence(u16 sequence)
{
    return (sequence + 1) & 0x7f;
}

int LoadAndSelectUserSettings(struct UserSettings *settings)
{
    int failed = 0;
    struct SettingsRecord *copies = SettingsBuffer;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    Arm9SetPxiReceiveCallback(4, ReceiveFlashReply);
    ReadFlash(SETTINGS_OFFSET, sizeof(*copies), copies);
    ReadFlash(SETTINGS_OFFSET + PAGE_SIZE, sizeof(*copies), &SettingsBuffer[1]);
    InvalidateDataCacheRange(copies, sizeof(SettingsBuffer));
#elif FW_REGION == INTL && FW_INTL_VERSION >= 3
    Arm9SetPxiReceiveCallback(4, ReceiveFlashReply);
    while (!TransferSettings(FLASH_READ, SETTINGS_OFFSET, sizeof(*copies), copies)) {}
    while (!TransferSettings(FLASH_READ, SETTINGS_OFFSET + PAGE_SIZE, sizeof(*copies), &copies[1])) {}
    InvalidateDataCacheRange(copies, sizeof(SettingsBuffer));
#elif FW_REGION == IQUE || FW_REGION == KOR
    InvalidateDataCacheRange(copies, sizeof(SettingsBuffer));
    while (!TransferSettings(FLASH_READ, SETTINGS_OFFSET, sizeof(*copies), copies)) {}
    while (!TransferSettings(FLASH_READ, SETTINGS_OFFSET + PAGE_SIZE, sizeof(*copies), &copies[1])) {}
#endif

    if (SelectValidUserSettingsCopy(copies)) {
        failed = 1;
        nextSequence = 1;
    } else {
        struct SettingsRecord *copy = &copies[activeCopy];
        nextSequence = NextSequence(copy->sequence);
        if (settings) {
            Arm9SwiCpuSet(copy, settings, sizeof(*settings) / 2);
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            SanitizeUserSettings(settings);
        #elif FW_REGION == IQUE || FW_REGION == KOR
            Arm9SwiCpuSet(&copies[activeCopy].extended, &ExtendedLanguage, sizeof(ExtendedLanguage) / 2);
            #ifdef EXTEND_8_LANGUAGES
                ExtendedLanguage.supported = SUPPORTED_LANGUAGES;
            #endif
        #endif
        }
    }
    return failed;
}

#if FW_REGION == INTL
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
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
    #elif FW_INTL_VERSION >= 3
/* Reject the record before comparing sequence numbers.
 * 比较更新计数前，先排除字段异常的副本。 */
static int ValidSettingsFields(const struct UserSettings *settings)
{
    if (settings->option13 && settings->language >= (unsigned)LANGUAGE_COUNT)
        return 0;
    if (settings->option10 &&
        (settings->profile.birthday.month > 12 || settings->profile.birthday.day > 31))
        return 0;
    if (settings->option15 && settings->profile.name.length > 10)
        return 0;
    if (settings->profile.message.length > 26)
        return 0;
    if (settings->alarm.hour > 23 || settings->alarm.minute > 59)
        return 0;
    return 1;
}
    #endif
#endif

void SaveUserSettings(struct UserSettings *settings)
{
    struct SettingsRecord *copy = SettingsBuffer;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 offset;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int attempts;
    #if FW_REGION == IQUE || FW_REGION == KOR
        u32 writeSize = 0x80;
    #endif
#endif

    if (activeCopy == NO_COPY && LoadAndSelectUserSettings(0))
        activeCopy = 0;

#if FW_REGION == INTL
    settings->version = SETTINGS_VERSION;
    copy->settings = *settings;
#elif FW_REGION == IQUE || FW_REGION == KOR
    copy->settings = *settings;
    copy->settings.version = SETTINGS_VERSION;
#endif

    copy->crc = Arm9SwiGetCrc16(0xffff, copy, sizeof(*settings));
    copy->sequence = nextSequence;
    nextSequence = NextSequence(nextSequence);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    activeCopy ^= 1;
    offset = SETTINGS_OFFSET + activeCopy * PAGE_SIZE;
    CleanAndInvalidateDataCacheRange(copy, sizeof(*copy));
    WriteFlash(offset, sizeof(*copy), copy);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #if FW_REGION == IQUE || FW_REGION == KOR
        if (HasLanguageExtension()) {
            copy->extended = ExtendedLanguage;
            copy->extended.version = 1;
            copy->extendedCrc = Arm9SwiGetCrc16(0xffff, &copy->extended, sizeof(copy->extended));
            writeSize = sizeof(*copy);
        }
    #endif
    CleanAndInvalidateDataCacheRange(copy, sizeof(*copy));
    attempts = 8;
    while (attempts--) {
        activeCopy ^= 1;
    #if FW_REGION == INTL
        if (TransferSettings(FLASH_WRITE, SETTINGS_OFFSET + activeCopy * PAGE_SIZE, sizeof(*copy), copy))
    #elif FW_REGION == IQUE || FW_REGION == KOR
        if (TransferSettings(FLASH_WRITE, SETTINGS_OFFSET + activeCopy * PAGE_SIZE, writeSize, copy))
    #endif
            break;
        Arm9SwiWaitByLoop(0x4000);
    }
#endif
}

#if FW_REGION == INTL
int SelectValidUserSettingsCopy(const struct SettingsRecord *copies)
{
    u16 valid = 0;
    u16 i;

    for (i = 0; i < 2; i++) {
        const struct SettingsRecord *copy = &copies[i];
        u32 crc = Arm9SwiGetCrc16(0xffff, copy, sizeof(copy->settings));
        if (crc == copy->crc &&
            copy->sequence < 128 && copy->settings.version == SETTINGS_VERSION) {
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (!ValidSettingsFields(&copy->settings))
                continue;
        #endif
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
#elif FW_REGION == IQUE || FW_REGION == KOR
int SelectValidUserSettingsCopy(const struct SettingsRecord *copies)
{
    u16 valid = 0;
    u16 i;
    for (i = 0; i < 2; i++) {
        int invalid = 0;
        const struct SettingsRecord *copy = &copies[i];
        u32 crc = Arm9SwiGetCrc16(0xffff, copy, sizeof(copy->settings));
        if (crc != copy->crc ||
            copy->settings.version != SETTINGS_VERSION || copy->sequence >= 128)
            invalid = 1;
        if (HasLanguageExtension()) {
            crc = Arm9SwiGetCrc16(0xffff, &copy->extended, sizeof(copy->extended));
            if (crc != copy->extendedCrc || copy->extended.version != 1)
                invalid = 1;
        }
        if (!invalid && ValidSettingsFields(copy)) {
            valid |= 1 << i;
            activeCopy = i;
        }
    }
    if (!valid)
        return 1;
    if (valid == 3) {
        u8 next = NextSequence(copies[0].sequence);
        if (next != copies[1].sequence)
            activeCopy = 0;
    }
    return 0;
}

static int ValidSettingsFields(const struct SettingsRecord *copy)
{
    const struct UserSettings *settings = &copy->settings;
    const struct LanguageSettings *ext = &copy->extended;
    #if FW_REGION == IQUE
        if (settings->option13) {
            if (settings->language >= (unsigned)LANGUAGE_COUNT)
                return 0;
            if (HasLanguageExtension() &&
                (ext->language >= (unsigned)REGION_LANGUAGE + 1 || ext->supported != SUPPORTED_LANGUAGES ||
                 !(LANGUAGE_BIT(settings->language) & ext->supported) ||
                 !(LANGUAGE_BIT(ext->language) & ext->supported)))
                return 0;
        }
    #elif FW_REGION == KOR
        if (LANGUAGE_BIT(settings->language) & ~(SUPPORTED_LANGUAGES & INTL_LANGUAGES))
            return 0;
        #ifdef EXTEND_8_LANGUAGES
            /* Accept retail and previous eight-language settings. / 兼容原版及旧八语版设置。 */
            if (ext->language > KOREAN ||
                (ext->supported != IQUE_LANGUAGES && ext->supported != KOR_LANGUAGES &&
                 ext->supported != SUPPORTED_LANGUAGES) ||
                !(ext->supported & LANGUAGE_BIT(ext->language)))
                return 0;
        #else
            if ((LANGUAGE_BIT(ext->language) & ~SUPPORTED_LANGUAGES) || ext->supported != SUPPORTED_LANGUAGES)
                return 0;
        #endif
    #endif
    if (settings->option10 &&
        (settings->profile.birthday.month > 12 || settings->profile.birthday.day > 31))
        return 0;
    if (settings->option15 && settings->profile.name.length > 10)
        return 0;
    if (settings->profile.message.length > 26)
        return 0;
    if (settings->alarm.hour > 23 || settings->alarm.minute > 59)
        return 0;
    return 1;
}
#endif
