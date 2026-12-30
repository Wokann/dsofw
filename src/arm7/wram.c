#include "boot_channel.h"
#include "thread.h"

/* Both records belong to the startup copy, including their zero initializers.
 * 两个线程控制块随启动数据一同复制，零初值也占用镜像空间。 */
#pragma explicit_zero_data on
struct Thread RadioCommandThread = {0};
struct Thread RadioReplyThread = {0};
#pragma explicit_zero_data off

extern u8 SharedWramStart[], SharedWramSize[];
extern u8 PxiStart[], PxiInitSize[], Arm7ResetStart[], Arm7ResetSize[];

#if defined(EXTEND_BACKLIGHT5) && FW_REGION != INTL
extern u8 Extension7Start[], Extension7Bytes[], Extension7Zero[];
#endif

const struct {
    void *destination;
    u32 copyBytes, clearBytes;
} Arm7CopyRegions[] = {
    {SharedWramStart, (u32)SharedWramSize, 0},
    {PxiStart, (u32)PxiInitSize, sizeof(PxiChannel1UserCallbackSlot)},
    {Arm7ResetStart, (u32)Arm7ResetSize, 0},
#if defined(EXTEND_BACKLIGHT5) && FW_REGION != INTL
    {Extension7Start, (u32)Extension7Bytes, (u32)Extension7Zero}
#endif
};
