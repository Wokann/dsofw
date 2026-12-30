#ifndef BOOT_SHARED_H
#define BOOT_SHARED_H

#include "types.h"
#include "layout_checks.h"

struct BootShared {
    u32 originalArm7Address;
    int settingsInvalid;
    u32 settingsOffset;
    void *arm7Destination;
    const void *arm7Staging;
    u16 resourceCrc, programCrc;
#ifdef EXTEND_TVOUT
    /* Offset 0x1a is PATCH_MODE. / 0x1a 已由游戏启动逻辑使用。 */
    unsigned char console, backlightLevels, patchMode, tvOutEnabled;
#else
    unsigned char console, backlightLevels, reserved1a[2];
#endif
    union {
        const void *stagingEnd;
        u32 stagedBytes;
    };
    u32 arm9State, arm7State;
};

/* Both startup stubs use these offsets. / 双 CPU 启动汇编依赖这些偏移。 */
CHECK_SIZE(BootShared, 0x28);
#ifdef EXTEND_TVOUT
CHECK_OFFSET(BootShared, tvOutEnabled, 0x1b);
#endif
CHECK_OFFSET(BootShared, settingsOffset, 0x08);
CHECK_OFFSET(BootShared, arm7Destination, 0x0c);
CHECK_OFFSET(BootShared, arm7Staging, 0x10);
CHECK_OFFSET(BootShared, resourceCrc, 0x14);
CHECK_OFFSET(BootShared, programCrc, 0x16);
CHECK_OFFSET(BootShared, arm9State, 0x20);
CHECK_OFFSET(BootShared, arm7State, 0x24);

#define MAIN_LIMIT 0x023fe000
#define BOOT_SHARED ((volatile struct BootShared *)0x027ff860)

#endif
