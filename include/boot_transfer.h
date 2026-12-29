#ifndef BOOT_TRANSFER_H
#define BOOT_TRANSFER_H

#include "arm7_irq.h"
#include "boot_launch.h"
#include "boot_shared.h"
#include "firmware_header.h"
#include "pxi_fifo.h"

enum {
    WAIT_REQUEST = 2,
    WAIT_DEVICES,
    READ_CARD,
    STAGE_UI,
    START_PROGRAM,
    UI_STAGED,
    START_WIRELESS,
    ENTER_AGB,
    AGB_READY,
#ifdef EXTEND_HOTPLUG
    HOTPLUG_CARD,
    WAIT_CARD_PREVIEW
#endif
};

struct FlashRequest {
    int compressed;
    u32 offset;
    u8 *dst;
    u32 size;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
    u32 capacity;
#endif
};

struct TransferWork {
    struct FirmwarePrefix header;
    struct Thread thread;
};

extern volatile u32 PendingBootState;
extern struct TransferWork Transfer;
extern struct FlashRequest BootRead;
extern u8 Arm7BssEnd[], PxiStart[];
extern u8 EmptyAlarm[4];
extern void (*EnterAgbMode)(void);

void Arm7SwiCpuFastSet(const void *src, void *dst, u32 control);
void AlignStagedStream(const void *volatile *cursor);
void ResetBootAlarms(void);
void PxiChannel1UserCallback(void);
void ReceiveBootRequest(u32 tag, u32 data, int error);
void RunTransferRequestServiceLoop(void *arg);
void HandleBootVBlank(void);
void LoadFirmwareHeaderAndSettingsOffset(void);
void LoadFirmwarePart5ToStaging(void);
void ClearMainRamOutsideArm9Image(void);
void Arm7OrSharedEventFlags(u32 flags);
void ResetArm7Peripherals(void);
void LoadSecondaryFirmwarePartsToStaging(void);
void WaitVCount200ThenEnterAgbMode(void);
void RunBootTransferStateMachine(void);

#endif
