#ifndef BOOT_LAUNCH_H
#define BOOT_LAUNCH_H

#define BOOT_FLAGS (*(volatile unsigned long *)0x027ff890)

/* P1 holds the entry addresses. P3 supplies the three UI routines.
 * P1 保存入口表，P3 提供三个界面例程。 */
struct UiEntrypoints {
    void (*pictoChat)(void);
    void (*downloadPlay)(void);
    void (*settings)(void);
};

enum {
    BOOT_HAS_SLOT2 = 1,
    BOOT_HAS_SLOT1 = 2,
    BOOT_LOGO_ERROR = 4,
    BOOT_UI_CRC_ERROR = 8,
    BOOT_SLOT2 = 0x10,
    BOOT_SLOT1 = 0x20,
    BOOT_SETTINGS = 0x40,
    BOOT_PICTOCHAT = 0x80,
    BOOT_DOWNLOAD = 0x100,
    BOOT_SLOT1_READY = 0x200,
    BOOT_UI_READY = 0x400,
    BOOT_RESOURCES_READY = 0x800,
    BOOT_UI_STAGED = 0x1000,
    BOOT_RESOURCES_STAGED = 0x2000,
#ifdef EXTEND_HOTPLUG
    BOOT_SLOT1_FAILED = 0x4000,
    BOOT_CARD_INSERTED = 0x8000,
    BOOT_CARD_PREVIEW = 0x10000,
    BOOT_CARD_RESUME = 0x20000,
    BOOT_CARD_CANCEL = 0x40000,
    BOOT_CARD_EVENTS = BOOT_CARD_INSERTED | BOOT_CARD_PREVIEW | BOOT_CARD_RESUME |
                       BOOT_CARD_CANCEL | BOOT_SLOT1_FAILED,
    BOOT_LEGACY_IMAGE = 0x80000,
#endif
    BOOT_UI_REQUEST = 0x08000000,
    BOOT_DEVICES_READY = 0x20000000,
    BOOT_ARM7_READY = 0x40000000
};

#define BOOT_REQUEST (1UL << 31)

#ifdef EXTEND_HOTPLUG
/* Private arm9State requests. ARM7 echoes the request once it is quiescent. */
enum {
    LEGACY_IMAGE_BOOT = 0x2d, LEGACY_TEST_IMAGE, LEGACY_TEST_OK
};
/* Finite polling budgets, independent of VBlank once IRQs are disabled. */
#define LEGACY_WAIT_LIMIT 0x1000000UL
#define LEGACY_WORK_ADDRESS 0x02280000UL
#define LEGACY_STAGE_BASE 0x022c0000UL
#define LEGACY_STAGE_END  0x02300000UL
void LaunchLegacyImage(void);
#endif

void InitBootSharedState(const struct UiEntrypoints *entries);
int WaitForBootResources(void);
int UpdateBootState(void);
int HasBootEvent(unsigned long mask);
void PrepareHandoff(void);
void LaunchSlot2(void);
void Arm9OrSharedEventFlags(unsigned long flags);
void RequestSettings(void);
void RequestDownloadPlay(void);
void RequestPictoChat(void);
void PollUiLaunch(void);
int RequestSlot1(void);
void RequestSlot2(void);

#endif
