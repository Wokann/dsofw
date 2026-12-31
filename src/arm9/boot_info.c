#include "nitro/mi.h"
#include "system_language.h"
#include "backlight.h"
#include "boot_info.h"
#include "download_digest.h"
#if (FW_REGION == INTL && FW_INTL_VERSION == 7) \
 || (FW_REGION == IQUE && FW_IQUE_VERSION == 2) \
 || FW_REGION == KOR
    #include "game_patch.h"
#endif
#include "card_banner.h"
#include "boot_shared.h"
#include "button_layouts.h"
#include "touch.h"
#include "rtc.h"
#include "user_settings.h"
#ifdef EXTEND_HOTPLUG
#include "menu_card_io.h"
#endif

#define STAGING ((const void *)0x022c0000)
#define BIOS_LOGO ((const u16 *)0xffff0020)

extern u8 UiImageStart[];
int BannerAvailable;
struct LaunchWork LaunchWork;
struct CardBanner CachedBanner;

#if FW_REGION == KOR && !(defined(EXTEND_PASSME) && defined(EXTEND_HOTPLUG) && !defined(FW_RESIDENT_ABI))

    static struct BannerRange {
        void *data;
        u32 size;
    } BannerRanges[] = {
        { &CachedBanner.content, sizeof(CachedBanner.content) - 2 * sizeof(CachedBanner.content.titles[0]) },
        { CachedBanner.content.titles[CHINESE], sizeof(CachedBanner.content.titles[0]) },
        { CachedBanner.content.titles[KOREAN], sizeof(CachedBanner.content.titles[0]) }
    };
#endif

int LoadAndSelectUserSettings(struct UserSettings *settings);
void SaveUserSettings(struct UserSettings *settings);
void Arm9SwiCpuFastSet(const void *src, void *dst, u32 mode);
u32 Arm9SwiGetCrc16(u32 seed, const void *src, u32 size);
void DmaCopy16(u32 channel, const void *src, void *dst, u32 size);
void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
void CleanAndInvalidateEntireDataCacheByIndex(void);
#ifdef EXTEND_HOTPLUG
int ReadMenuCardData(u32 offset, void *dst, int size);
#endif
void ReadCardData(u32 offset, void *dst, int size);
int WriteRtcAdjustment(const u8 *value);
int SendPxiWord(u32 tag, u32 data, int error);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
u32 DecompressP345(void *dst, const void *src);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    int IsValidRtcDate(const struct Date *date);
    int IsValidRtcTime(const struct Time *time);
#endif

#if FW_REGION == KOR
int IsLiteConsole(void)
{
    int lite = 0;
    unsigned char console = BOOT_SHARED->console;
    if (console != 0xff && (console & 0x20))
        lite = 1;
    return lite ? 1 : 0;
}
#endif

void LoadBootSettings(void)
{
#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    #if FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
        int reset = 0;
    #endif
    struct Date date;
    struct Time time;
#endif

    BOOT_SHARED->settingsInvalid = LoadAndSelectUserSettings(USER_SETTINGS);
    if (BOOT_SHARED->settingsInvalid) {
        u32 zero = 0;
        Arm9SwiCpuFastSet(&zero, USER_SETTINGS, (1UL << 24) | (sizeof(*USER_SETTINGS) / 4));

    #if FW_REGION == INTL && defined(USG)
        USER_SETTINGS->version = 5;
        USER_SETTINGS->brightness = 2;
        USER_SETTINGS->language = ENGLISH;
        USER_SETTINGS->options |= 0x200;
    #elif defined(NTR) || FW_REGION == IQUE || FW_REGION == KOR
        #if defined(USG)
            USER_SETTINGS->brightness = 2;
        #endif
        USER_SETTINGS->options |= 0x200;
        USER_SETTINGS->version = 5;
        USER_SETTINGS->language = ENGLISH;
    #endif

        USER_SETTINGS->profile.birthday.month = 1;
        USER_SETTINGS->profile.birthday.day = 1;

    #if FW_REGION == IQUE || FW_REGION == KOR
        u32 clearLanguage = 0;
        Arm9SwiCpuFastSet(&clearLanguage, &ExtendedLanguage,
                          (1UL << 24) | (sizeof(ExtendedLanguage) / 4));
        ExtendedLanguage.version = 1;
        ExtendedLanguage.language = ENGLISH;
        ExtendedLanguage.supported = SUPPORTED_LANGUAGES;
    #endif
    }
    /* Bit 0 requests clearing the saved RTC offset. / 位 0 置位时清除 RTC 偏移。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 4
    if (SCRATCH->rtc & 1) {
#elif FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
    if (SCRATCH->rtc & 1)
        reset = 1;
    ReadRtcDateTime(&date, &time);
    if (!IsValidRtcDate(&date) || !IsValidRtcTime(&time))
        reset = 1;
    if (reset) {
#elif FW_REGION == INTL && defined(USG)
    ReadRtcDateTime(&date, &time);
    if (!IsValidRtcDate(&date) || !IsValidRtcTime(&time) || (SCRATCH->rtc & 1)) {
#endif
        USER_SETTINGS->options &= ~0x4000;
        USER_SETTINGS->rtcOffset = 0;
        USER_SETTINGS->rtcYear = 0;
        SaveUserSettings(USER_SETTINGS);
    }
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
int IsValidRtcDate(const struct Date *date)
{
    if (date->year >= 100 || date->month < 1 || date->month > 12 ||
        date->day < 1 || date->day > 31 || date->weekday >= 7)
        return 0;
    return 1;
}

int IsValidRtcTime(const struct Time *time)
{
    if (time->hour > 23 || time->minute > 59 || time->second > 59)
        return 0;
    return 1;
}
#endif

int CopyCardBanner(struct CardBanner *dst)
{
    if (!BannerAvailable)
        return 0;
    MIi_CpuCopy16(&CachedBanner, dst, sizeof(CachedBanner));
    return 1;
}

#ifdef EXTEND_HOTPLUG
static int ReadCardMetadata(u32 offset, void *dst, u32 size)
{
    int ok = 1;
    int menu = BOOT_FLAGS & BOOT_CARD_INSERTED;
    int id = AllocateLockId();
    if (id <= 0)
        return 0;
    if (menu) {
        if (TryLockShared(id, CARD_LOCK, 0)) {
            FreeLockId(id);
            return 0;
        }
    } else {
        LockCard(id);
    }
    CleanAndInvalidateDataCacheRange(dst, size);
    if (menu)
        ok = ReadMenuCardData(offset, dst, size);
    else
        ReadCardData(offset, dst, size);
    ReleaseCard(id);
    FreeLockId(id);
    return ok;
}
#endif

void CacheCardBanner(void)
{
    struct CardBanner *banner = &CachedBanner;
#ifdef EXTEND_HOTPLUG
    BannerAvailable = 0;
    if (!CardHeaderCrcMatches() || !CARD_HEADER->bannerOffset ||
        !ReadCardMetadata(CARD_HEADER->bannerOffset, banner, sizeof(*banner)) ||
        !banner->version) {
        MIi_CpuClear16(0, banner, sizeof(*banner));
        return;
    }
#else
    int id;

    if (!CardHeaderCrcMatches() || !CARD_HEADER->bannerOffset) {
        BannerAvailable = 0;
        return;
    }
    id = AllocateLockId();
    if (id) {
        LockCard(id);
        CleanAndInvalidateDataCacheRange(banner, sizeof(*banner));
        ReadCardData(CARD_HEADER->bannerOffset, banner, sizeof(*banner));
        ReleaseCard(id);
        FreeLockId(id);
    }
    /* A zero ID skips the read but still tests the cache. / 锁 ID 为零时仍校验缓存。 */
#endif
#if defined(EXTEND_PASSME) && defined(EXTEND_HOTPLUG) && !defined(FW_RESIDENT_ABI)
    BannerAvailable = ValidateMenuBanner(banner);
    if (!BannerAvailable)
        MIi_CpuClear16(0, banner, sizeof(*banner));
#elif FW_REGION == INTL || FW_REGION == IQUE
    #if FW_REGION == INTL
    if (banner->crc != Arm9SwiGetCrc16(0xffff, &banner->content, sizeof(banner->content))) {
    #elif FW_REGION == IQUE
    u16 crc = banner->crc;
    if (crc != Arm9SwiGetCrc16(0xffff, &banner->content, sizeof(banner->content) - sizeof(banner->content.titles[CHINESE]))) {
        BannerAvailable = 0;
        return;
    }
    if (banner->version >= 2 && banner->chineseCrc != Arm9SwiGetCrc16(crc, banner->content.titles[CHINESE], sizeof(banner->content.titles[CHINESE]))) {
    #endif
        BannerAvailable = 0;
        return;
    }
    BannerAvailable = 1;
#elif FW_REGION == KOR
    /* Older banners omit the last one or two titles. / 旧版标题栏缺少后面的一到两种语言。 */
    u32 crc = 0xffff;
    u16 *expected = banner->crc;
    int i;
    struct BannerRange *range = BannerRanges;
    BannerAvailable = 1;
    for (i = 0; i < 3; range++, i++) {
        if (i < banner->version) {
            crc = Arm9SwiGetCrc16(crc, range->data, range->size);
            if (crc != *expected++) {
                BannerAvailable = 0;
                break;
            }
        } else {
            volatile u16 zero = 0;
            MIi_CpuClear16(zero, range->data, range->size);
        }
    }
    if (!BannerAvailable) {
        volatile u16 zero = 0;
        MIi_CpuClear16(zero, banner, sizeof(*banner));
    }
#endif
}

#if (FW_REGION == INTL && FW_INTL_VERSION == 7) \
 || (FW_REGION == IQUE && FW_IQUE_VERSION == 2) \
 || FW_REGION == KOR
void ClassifyCardTrailer(void)
{
#ifdef EXTEND_HOTPLUG
    #ifdef FW_RESIDENT_ABI
        extern u32 MenuTrailer[128];
        u8 *buffer = (u8 *)MenuTrailer;
    #else
        static u32 trailer[128];
        u8 *buffer = (u8 *)trailer;
    #endif
#else
    /* Reuse the banner buffer before loading the icon. / 读取图标前复用横幅缓冲区。 */
    u8 *buffer = (u8 *)&CachedBanner;
    int id;
#endif
    u32 size = CARD_HEADER->usedRomSize;
    u32 offset;

    if (!size)
        size = 0x1000000;
    offset = size & ~0x1ffUL;
    if (!CardHeaderCrcMatches())
        return;
#ifdef EXTEND_HOTPLUG
    if ((size & 0x1ff) == 0x1ff || !ReadCardMetadata(offset, buffer, 0x200)) {
        PATCH_MODE = 2;
        return;
    }
#else
    id = AllocateLockId();
    if (id) {
        LockCard(id);
        CleanAndInvalidateDataCacheRange(buffer, 0x200);
        ReadCardData(offset, buffer, 0x200);
        ReleaseCard(id);
        FreeLockId(id);
    }
#endif
    buffer += size & 0x1ff;
    if (buffer[0] == 'a' && buffer[1] == 'c')
        PATCH_MODE = 1;
    else
        PATCH_MODE = 2;
}
#endif

void ApplyTouchCalibration(void)
{
    struct TouchCalibration cal;
    ComputeTouchCalibration(&cal,
        USER_SETTINGS->touch[0].x, USER_SETTINGS->touch[0].y,
        USER_SETTINGS->touch[0].pixelX, USER_SETTINGS->touch[0].pixelY,
        USER_SETTINGS->touch[1].x, USER_SETTINGS->touch[1].y,
        USER_SETTINGS->touch[1].pixelX, USER_SETTINGS->touch[1].pixelY);
    SetTouchCalibration(&cal);
}

void ApplyRtcAdjustment(void)
{
    u8 value = USER_SETTINGS->rtcAdjustment;
    WriteRtcAdjustment(&value);
}

int SendBootWord(u32 word)
{
    return SendPxiWord(2, word, 0);
}

int CardHeaderCrcMatches(void)
{
    if (CARD_HEADER->logoCrc == 0xcf56 && CARD_HEADER->headerCrc == SCRATCH->info.cardHeaderCrc)
        return 1;
    return 0;
}

int MatchesBiosLogo(const u16 *logo)
{
    const u16 *bios = BIOS_LOGO;
    u16 count = 78;

    while (count--) {
        if (*bios++ != *logo++)
            return 0;
    }
    return 1;
}

void ReadSlot2Identity(void)
{
    struct GbaHeader *header = &LaunchWork.gba;
    u32 irq;
    int priority, first, second, i;

    /* Save both wait states and bus priority. / 保存两段等待周期与总线优先级。 */
    LockCartridge(0x6d);
    irq = Arm9DisableIrqReturnPriorMask();
    priority = (EXMEMCNT & 0x8000) >> 15;
    first = (EXMEMCNT & 0xc) >> 2;
    second = (EXMEMCNT & 0x10) >> 4;
    EXMEMCNT = (EXMEMCNT & ~0xc) | 0xc;
    EXMEMCNT &= ~0x10;
    EXMEMCNT &= ~0x8000;
    DmaCopy16(0, (const void *)0x08000080, &LaunchWork.gba.logo[0x7c], 0x40);
    EXMEMCNT = (EXMEMCNT & ~0x8000) | (priority << 15);
    EXMEMCNT = (EXMEMCNT & ~0xc) | (first << 2);
    EXMEMCNT = (EXMEMCNT & ~0x10) | (second << 4);
    Arm9RestoreIrqMask(irq);
    ReleaseCartridge(0x6d);

    BootCartridge()->module.id = header->moduleId;
    for (i = 0; i < 3; i++)
        BootCartridge()->info[i] = header->info[i];
    BootCartridge()->makerCode = header->makerCode;
    BootCartridge()->gameCode = header->gameCode;
}

void PublishBootInfo(void)
{
    MIi_CpuCopyFast(&SCRATCH->info, BOOT_INFO, sizeof(*BOOT_INFO));
    BOOT_INFO->bios7Crc = SCRATCH->bios7Crc;
    BOOT_INFO->random = SCRATCH->rtc;
}

#if defined(USG) || defined(EXTEND_BACKLIGHT5)

void RestoreBacklight(void)
{
    #ifdef EXTEND_BACKLIGHT5
        if (BOOT_SHARED->backlightLevels != LIGHT_SWITCH)
            WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
        SetBacklight(2, 1);
    #elif FW_REGION == INTL || FW_REGION == IQUE
        WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
        SetBacklight(2, 1);
    #elif FW_REGION == KOR
        if (HAS_LIGHT_LEVELS) {
            WritePowerRegister(4, (u16)(u32)USER_SETTINGS->brightness);
            SetBacklight(2, 1);
        } else if (USER_SETTINGS->brightness & 1) {
            SetBacklight(2, 1);
        } else {
            SetBacklight(2, 0);
        }
    #endif
}
#endif

#ifdef COMPACT_256
#include "compact_layout.h"
#include "messages.h"
#include "sound_archive.h"
void RestoreWarningOrder(void);
extern u8 P345DecodeWorkspaceEnd[];

void FinishBootFonts(void (*draw)(unsigned))
{
    ((void (*)(void (*)(unsigned)))COMPACT_FONT_ENTRY)(draw);
    RestoreWarningOrder();
    // Index only the verified banks. The running sound archive stays intact.
    // 仅发布校验过的消息表，保留运行中的音效数据。
    DecompressAndCheckP5();
    MIi_CpuCopy32(COMPACT_FLAT + COMPACT_MESSAGES, (void *)COMPACT_TAIL,
                  P345DecodeWorkspaceEnd - (u8 *)COMPACT_TAIL);
    InitMessageBanks();
    Arm9OrSharedEventFlags(BOOT_DEVICES_READY);
}
#endif

void DecompressAndCheckP5(void)
{
#ifdef COMPACT_256
    // Same seed and byte ranges, including the original SDAT snapshot.
    // 保持原来的初值和两段校验范围，音效仍取未修改的副本。
    typedef u32 (*CrcBlock)(u32, const void *, u32);
    CrcBlock update = (CrcBlock)COMPACT_CRC_ENTRY;
    u32 crc = update(0xffff, &ButtonLayouts, (u8 *)&NitroSoundArchive - (u8 *)&ButtonLayouts);
    crc = update(crc, COMPACT_SNAPSHOT, P345DecodeWorkspaceEnd - (u8 *)&NitroSoundArchive);
#else
    u32 size = DecompressP345(&ButtonLayouts, STAGING);
    u32 crc = Arm9SwiGetCrc16(0xffff, &ButtonLayouts, size);
#endif
    CleanAndInvalidateEntireDataCacheByIndex();
    if (crc == BOOT_SHARED->resourceCrc)
        Arm9OrSharedEventFlags(0x10000000);
#ifdef COMPACT_256
    else
        for (;;) {}
#endif
}

void DecompressAndCheckP3P4(void)
{
    volatile struct BootShared *shared = BOOT_SHARED;
    u32 arm9Size = DecompressP345(UiImageStart, STAGING);
    u32 arm7Size = DecompressP345(shared->arm7Destination, shared->arm7Staging);

    /* Chain the two decoded images. / 两段程序解压后连续计算 CRC。 */
    u32 crc = Arm9SwiGetCrc16(0xffff, UiImageStart, arm9Size);
    crc = Arm9SwiGetCrc16(crc, shared->arm7Destination, arm7Size);
    CleanAndInvalidateEntireDataCacheByIndex();
    if (crc == shared->programCrc)
        Arm9OrSharedEventFlags(BOOT_UI_READY);
    else
        Arm9OrSharedEventFlags(BOOT_UI_READY | BOOT_UI_CRC_ERROR);
}

#if FW_REGION == IQUE || FW_REGION == KOR
void ReadFirmwareRange(u32 offset, void *out, u32 size);

/* Authenticate both staged streams before decompression.
 * 解压前校验两个暂存流的签名。 */
void VerifyStagedFirmware(void)
{
#ifdef EXTEND_RSAPATCH
    return;
#else
    struct FileDescription file;
    u8 digest[DIGEST_SIZE];

    ReadFirmwareRange(0x200, (u8 *)&file.proof + sizeof(file.proof.reserved), sizeof(file.proof.signature));
    file.segment[0].bufferAddress = 0;
    file.segment[1].bufferAddress = (u32)STAGING;
    file.segment[2].bufferAddress = (u32)BOOT_SHARED->arm7Staging;
    file.segment[1].size = (u32)BOOT_SHARED->arm7Staging - (u32)STAGING;
    file.segment[2].size = BOOT_SHARED->stagedBytes;
    if (!ReadDownloadDigest(digest, &file, VERIFY_FIRMWARE) ||
        !CheckDownloadDigest(digest, &file, VERIFY_FIRMWARE))
        for (;;) {}
#endif
}
#endif
