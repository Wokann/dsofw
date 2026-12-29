#ifndef WL_REGISTERS_H
#define WL_REGISTERS_H

#include "wl_flash.h"

#define WL_REGISTER(offset) (*(volatile u16 *)(0x04808000 + (offset)))
#define WL_MODE_RESET WL_REGISTER(0x004)
#define WL_TX_STAT_CNT WL_REGISTER(0x008)
#define WL_CONTROL_00A WL_REGISTER(0x00a)
#define WL_AID_LOW WL_REGISTER(0x028)
#define WL_AID_FULL WL_REGISTER(0x02a)
#define WL_RANDOM WL_REGISTER(0x044)
#define WL_RX_FILTER WL_REGISTER(0x0d0)
#define WL_RX_FILTER2 WL_REGISTER(0x0e0)
#define WL_US_COUNT_ENABLE WL_REGISTER(0x0e8)
#define WL_US_COMPARE_ENABLE WL_REGISTER(0x0ea)
#define WL_US_COMPARE(i) WL_REGISTER(0x0f0 + 2 * (i))
#define WL_US_COUNT(i) WL_REGISTER(0x0f8 + 2 * (i))
#define WL_RX_INC_IE WL_REGISTER(0x1aa)
#define WL_RX_OVERFLOW_IE WL_REGISTER(0x1ae)

#define WIFI_POWER_US (*(volatile u16 *)0x04808036)
#define BB_CONTROL (*(volatile u16 *)0x04808158)
#define BB_WRITE (*(volatile u16 *)0x0480815a)
#define BB_READ (*(volatile u16 *)0x0480815c)
#define BB_BUSY (*(volatile u16 *)0x0480815e)
#define BB_MODE (*(volatile u16 *)0x04808160)
#define BB_POWER (*(volatile u16 *)0x04808168)
#define RF_HIGH (*(volatile u16 *)0x0480817c)
#define RF_LOW (*(volatile u16 *)0x0480817e)
#define RF_BUSY (*(volatile u16 *)0x04808180)
#define RF_CONTROL (*(volatile u16 *)0x04808184)

struct WlTestRegister {
    u16 offset, mask;
};
extern const struct WlTestRegister WlTestRegisters[5];
extern const u16 WlBasebandSkipRf5[], WlBasebandSkipDefault[];

struct WlRegister {
    u16 offset, value;
};

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define WL_INIT_REGISTER_COUNT 22
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define WL_INIT_REGISTER_COUNT 25
#endif
extern const struct WlRegister WlInitRegisters[WL_INIT_REGISTER_COUNT];
extern const u16 WlRfOffsets[16];
extern const u16 WlDefaultKeys[4][10];

u32 ReadWlBaseband(u32 index);
int WriteWlBaseband(u32 index, u32 value);
void WriteWlRf(u32 value);
u16 CalculateWlConfigCrc(void);

#endif
