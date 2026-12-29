#include "wl_device.h"
#include "wl_registers.h"

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
u16 UpdateWlCrc(u8 value, u16 crc);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int WaitWlBaseband(void);
    int WaitWlRf(void);
#endif

u32 ReadWlBaseband(u32 index)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    while (BB_BUSY & 1) {}
    BB_CONTROL = 0x6000 | index;
    while (BB_BUSY & 1) {}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    BB_CONTROL = 0x6000 | index;
    WaitWlBaseband();
#endif

    return BB_READ;
}

int WriteWlBaseband(u32 index, u32 value)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 i = 0;
    while (BB_BUSY & 1) {
        if (i++ > 10000)
            return -1;
    }
    BB_WRITE = value;
    BB_CONTROL = 0x5000 | index;
    i = 0;
    while (BB_BUSY & 1) {
        if (i++ > 10000)
            return -1;
    }
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    BB_WRITE = value;
    BB_CONTROL = 0x5000 | index;
    switch (WaitWlBaseband()) {
    default:
        return -1;
    case 0:
        return 0;
    }
#endif
}

void WriteWlRf(u32 value)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    while (RF_BUSY & 1) {}
    RF_LOW = value;
    RF_HIGH = value >> 16;
    while (RF_BUSY & 1) {}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RF_LOW = value;
    RF_HIGH = value >> 16;
    WaitWlRf();
#endif
}

u16 CalculateWlConfigCrc(void)
{
    u32 offset = BASEBAND_OFFSET, i;
    u16 crc = 0;
    u32 value = 0;

    for (i = 0; i < BASEBAND_COUNT; i++) {
        CopyWlConfig(offset, 1, (u8 *)&value);
        /* Only bit 7 of BB[1] contributes. / 基带寄存器 1 只取位 7。 */
        if (i == 1)
            value &= 0x80;
        crc = UpdateWlCrc((u8)value, crc);
        offset++;
    }
    return crc;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Only the baseband write reports timeout to its caller.
     * 只有基带写操作向调用方报告超时。 */
    int WaitWlBaseband(void);

    int WaitWlRf(void);
#endif
