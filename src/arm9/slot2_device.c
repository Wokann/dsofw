#include "slot2.h"

#include "slot2_device.h"

/* Compared as halfwords before the launch code replaces this part of ITCM.
 * 启动代码覆盖这段 ITCM 前，先按半字与 Slot-2 内容比较。 */
const u16 Slot2Sample[16] = {
    0x6902, 0xe3a0, 0x7403, 0xe3a0, 0x0068, 0xe59f, 0x1009, 0xe3a0,
    0x10b0, 0xe1c0, 0x10b0, 0xe1d0, 0x1009, 0xe251, 0xfff9, 0x1aff
};

static int MatchesSlot2Sample(void);

void InitSlot2Device(void)
{
    u16 id = AllocateLockId();

    LockCartridge(id);
    if (MatchesSlot2Sample()) {
        ConfigureSlot2Device();
    }
    ReleaseCartridge(id);
    FreeLockId(id);
}

static int MatchesSlot2Sample(void)
{
    struct Slot2Identity *info = BootCartridge();
    u32 i;

    if (info->checkGameCode && !info->module.id && info->makerCode == 0x3130 && !info->gameCode) {
        for (i = 0; i < 16; i++)
            if (Slot2Sample[i] != SLOT2_SAMPLE[i])
                return 0;
        return 1;
    }
    return 0;
}
