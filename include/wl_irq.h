#ifndef WL_IRQ_H
#define WL_IRQ_H

#include "wl_device.h"
#include "wl_alarm.h"
#include "wl_registers.h"

#define WL_IF WL_REGISTER(0x010)
#define WL_IE WL_REGISTER(0x012)
#define WL_RX_CNT WL_REGISTER(0x030)
#define WL_WEP_CNT WL_REGISTER(0x032)
#define WL_POWER_TX WL_REGISTER(0x038)
#define WL_RX_BEGIN WL_REGISTER(0x050)
#define WL_RX_END WL_REGISTER(0x052)
#define WL_RX_WRITE WL_REGISTER(0x054)
#define WL_RX_WRITE_ADDR WL_REGISTER(0x056)
#define WL_RX_READ WL_REGISTER(0x05a)
#define WL_REPLY1 WL_REGISTER(0x094)
#define WL_REPLY2 WL_REGISTER(0x098)
#define WL_TX_RESET WL_REGISTER(0x0ac)
#define WL_TX_SET WL_REGISTER(0x0ae)
#define WL_TX_REQUESTS WL_REGISTER(0x0b0)
#define WL_TX_BUF_RESET WL_REGISTER(0x0b4)
#define WL_TX_BUSY WL_REGISTER(0x0b6)
#define WL_TX_STATUS WL_REGISTER(0x0b8)
#define WL_US_LOW WL_REGISTER(0x0f8)
#define WL_US_HIGH WL_REGISTER(0x0fa)
#define WL_CMD_COUNT WL_REGISTER(0x118)
#define WL_POST_BEACON WL_REGISTER(0x134)
#define WL_RF_PINS WL_REGISTER(0x19c)
#define WL_RX_INC WL_REGISTER(0x1a8)
#define WL_OVERFLOW WL_REGISTER(0x1ac)
#define WL_SEQ_NO WL_REGISTER(0x210)
#define WL_RF_STATUS WL_REGISTER(0x214)
#define WL_CONTROL_228 WL_REGISTER(0x228)
#define WL_CONTROL_244 WL_REGISTER(0x244)
#define WL_RXTX_ADDR WL_REGISTER(0x268)
#define WL_CONTROL_290 WL_REGISTER(0x290)

#define WL_TIME (*(volatile u16 *)0x0380fff0)
#define WL_RAM ((volatile u16 *)0x04804000)
#define WL_RING_END ((volatile u16 *)0x04805f60)
#define BIOS_IRQ_FLAGS (*(volatile u32 *)0x0380fff8)

void HandleWlIrq(void);
void OnWlSlot3End(int fromIrq);
void OnWlTxStart(void);
void OnWlRxStart(void);
void OnWlPreBeacon(void);
void OnWlBeacon(void);
void OnWlPostBeacon(void);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void OnWlRxIncrement(void);
    void OnWlRxOverflow(void);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void OnWlRxCounters(void);
    void CallWlIrq11(void);
    void CallWlCounters(void);
#endif
void OnWlIrq11(void);
void OnWlTxCount(void);
void OnWlRxCount(void);
void OnWlRxEnd(void);
void OnWlTxEnd(void);

void WriteWlByte(u8 *dst, u8 value);
void ResetWlTxSlot(unsigned slot);
void ResetWlTxPair(void);
void ContinueWlFrameTest(void);
void CheckWlTxBuffers(void);
int CheckWlReplies(void);
volatile u16 *WrapWlRxPointer(volatile u16 *ptr);
void ApplyWlReply(void);
int DivideWlRxEnd(int bytes, int unit);
int DivideWlRxBegin(int bytes, int unit);
void AccumulateWlCounters(void);
void WlSlot3Timeout(void *arg);
void FinishWlReplySlot(struct WlTxSlot *slot);

#endif
