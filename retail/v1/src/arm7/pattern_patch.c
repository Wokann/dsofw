#include "boot_channel.h"
#include "boot_info.h"
#include "boot_transfer.h"
#include "game_patch.h"

#define STAGING ((u32 *)0x022c0000)
extern const u32 DeferredEntry[10], Arm9Marker[2];
extern const u32 PatchBranch[5], PatchInstructions[5];
extern const u32 IdleLoopA[14], IdleLoopB[14];

static void PrepareDeferredPatch(u32 target, const u32 *code);
static u32 *FindPattern(const u32 *pattern, int count, int offset);
static int CheckSdkVersion(void);

void ApplyPatternPatch(void)
{
    const u32 *code;
    u32 *match;
    u32 base;

    if (!CheckSdkVersion())
        return;
    code = PatchInstructions;
    match = FindPattern(IdleLoopB, 14, 24);
    if (!match) {
        code = PatchBranch;
        match = FindPattern(IdleLoopA, 14, 4);
    }
    if (!match)
        return;
    if (PATCH_MODE == 1) {
        Arm7SwiCpuFastSet(code, match, 5);
    } else {
        if (BOOT_PARAMETERS->mode == BOOT_PARAMETER_DOWNLOAD)
            base = CARD_HEADER->arm7.start;
        else
            base = BOOT_SHARED->originalArm7Address;
        PrepareDeferredPatch((u32)match - (u32)STAGING + base, code);
        CARD_HEADER->arm7Entry = (u32)SCRATCH + 28;
    }
}

static int CheckSdkVersion(void)
{
    u32 *version = FindPattern(Arm9Marker, 2, -4);

    if (!version)
        return 0;
    if (*version >= 0x03000000) {
        if (*version >= 0x03004f4c)
            return 0;
    } else if (*version >= 0x02027533)
        return 0;
    return 1;
}

static u32 *FindPattern(const u32 *pattern, int count, int offset)
{
    u32 *pos;
    int remaining;

    if (pattern == Arm9Marker) {
        pos = (u32 *)CARD_HEADER->arm9Entry;
        remaining = (CARD_HEADER->arm9.length - ((u32)pos - CARD_HEADER->arm9.start)) >> 2;
    } else {
        pos = STAGING;
        remaining = CARD_HEADER->arm7.length >> 2;
    }
    while (remaining--) {
        if (*pos++ == *pattern) {
            const u32 *key = pattern + 1;
            u32 *candidate = pos;
            int left = count - 1;
            if (remaining < left)
                break;
            while (left--)
                if (*key++ != *candidate++)
                    break;
            if (left < 0)
                return (u32 *)((u8 *)(pos - 1) + offset);
        }
    }
    return 0;
}

static void PrepareDeferredPatch(u32 target, const u32 *code)
{
    /* Five instructions, destination, saved entry, then the ARM stub.
     * 五条指令之后是目标地址、原入口和 ARM 跳转程序。 */
    u32 *dst = (u32 *)SCRATCH;
    const u32 *entry = DeferredEntry;
    int i;
    for (i = 0; i < 5; ++i)
        *dst++ = *code++;
    *dst++ = target;
    *dst++ = CARD_HEADER->arm7Entry;
    for (i = 0; i < 10; ++i)
        *dst++ = *entry++;
}
