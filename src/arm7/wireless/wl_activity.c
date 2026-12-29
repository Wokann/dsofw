#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ClearWlBeacons ClearWlBeaconsVeneer
    #define ResetWlPeers ResetWlPeersVeneer
    #define SetWlRandomParams SetWlRandomParamsVeneer
    #define StartWlBeaconTx StartWlBeaconTxVeneer
#endif

#include "wl_driver_calls.h"
#include "wl_irq.h"

void ChangeWlState(u16 state);
void StartWlBeaconTx(void);
void SetWlRandomParams(u32 multiplier, u32 increment);
void ResetWlPeers(void);
void ClearWlBeacons(void);
void InitWlTxSlots(void);
void InitWlRxRing(void);
void RequestWlTxPowerDown(void);
int SetWlPowerState(unsigned state);
u64 DivideWlStartTime(u64 time, u64 period);
u64 MultiplyWlStartTime(u64 time, u64 period);
void StopWlActivity(void);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void StartWlActivity(void)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void WaitWlRfReadyVeneer(void);

void StartWlActivityCore(void)
#endif
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned timeout;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlSettings *settings = &WL_DEVICE->settings;
#endif
    u64 beacon;
    u64 period;

    StopWlActivity();
    SetWlRandomParams(WL_RANDOM + (WL_RANDOM << 8), WL_RANDOM);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->link.capability = 1;
    if (WL_DEVICE->settings.shortPreamble == 1)
        WL_DEVICE->link.capability |= 0x20;
    if (WL_DEVICE->settings.privacyMode)
        WL_DEVICE->link.capability |= 0x10;
    WL_DEVICE->link.busy = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    link->capability = 1;
    if (settings->shortPreamble == 1)
        link->capability = ((volatile struct WlLink *)link)->capability | 0x20;
    if (settings->privacyMode)
        link->capability = ((volatile struct WlLink *)link)->capability | 0x10;
    link->busy = 0;
#endif

    WL_WEP_CNT = 0x8000;
    WL_POST_BEACON = 0xffff;
    WL_AID_FULL = 0;
    WL_AID_LOW = 0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_US_COUNT_ENABLE = 1;
#endif
    WL_POWER_TX = 15;
    ResetWlPeers();
    ClearWlBeacons();
    InitWlTxSlots();
    InitWlRxRing();
    WL_RX_CNT = 0x8000;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    switch (WL_DEVICE->link.mode) {
    case 0:
        WL_IF = 0xffff;
        WL_IE = 0x3f;
        WL_RX_OVERFLOW_IE = 0x1fff;
        if (WL_DEVICE->rxOptions & 8)
            WL_RX_INC_IE = 0x400;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_IF = 0xffff;
    WL_RX_OVERFLOW_IE = 0x1fff;
    if (WL_DEVICE->rxOptions & 8)
        WL_RX_INC_IE = 0x400;
    else
        WL_RX_INC_IE = 0;
    WL_TX_STAT_CNT = 0;
    WL_CONTROL_00A = 0;

    switch (link->mode) {
    case 0:
        WL_IE = 0x3f;
#endif
        WL_RX_FILTER = 0xffff;
        WL_RX_FILTER2 = 8;
        WL_TX_STAT_CNT = 0;
        WL_CONTROL_00A = 0;
        WL_US_COUNT_ENABLE = 0;
        WL_MODE_RESET = 1;
        ChangeWlState(WL_ACTIVE);
        break;
    case 1:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_IF = 0xfff;
        WL_IE = 0x703f;
        WL_RX_OVERFLOW_IE = 0x1fff;
        WL_RX_INC_IE = 0;
        if (WL_DEVICE->rxOptions & 8)
            WL_RX_INC_IE |= 0x400;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WL_IE = 0x703f;
        WL_RX_OVERFLOW_IE = 0x1fff;
    #endif

        WL_RX_FILTER = 0x301;
        WL_RX_FILTER2 = 13;
        WL_TX_STAT_CNT = 0xe000;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_CONTROL_00A = 0;
    #endif
        WL_MODE_RESET = 1;
        /* Advance to the next beacon boundary, in units of 1024 microseconds.
         * 信标间隔以 1024 微秒为单位，比较值取下一个周期的起点。 */
        u16 *words = (u16 *)&beacon;
        words[0] = WL_US_COUNT(0);
        words[1] = WL_US_COUNT(1);
        words[2] = WL_US_COUNT(2);
        words[3] = WL_US_COUNT(3);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        period = (unsigned)WL_DEVICE->link.beaconInterval << 10;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        period = (unsigned)link->beaconInterval << 10;
    #endif
        beacon = DivideWlStartTime(beacon, period);
        beacon++;
        beacon = MultiplyWlStartTime(beacon, period);
        WL_US_COMPARE(3) = words[3];
        WL_US_COMPARE(2) = words[2];
        WL_US_COMPARE(1) = words[1];
        WL_US_COMPARE(0) = words[0] | 1;
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WL_US_COUNT_ENABLE = 1;
    #endif
        WL_US_COMPARE_ENABLE = 1;
        ChangeWlState(WL_ACTIVE);
        StartWlBeaconTx();
        WL_TX_SET = 2;
        break;
    case 2:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_IF = 0xffff;
        WL_IE = 0xe03f;
        if (WL_DEVICE->rxOptions & 0x20)
            WL_IE |= 0xc0;
        WL_RX_OVERFLOW_IE = 0x1fff;
        WL_RX_INC_IE = 0;
        if (WL_DEVICE->rxOptions & 8)
            WL_RX_INC_IE |= 0x400;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WL_IE = 0xe03f;
        if (WL_DEVICE->rxOptions & 0x20)
            WL_IE |= 0xc0;
    #endif

        if (WL_DEVICE->rxOptions & 0x20)
            WL_RX_INC_IE |= 0x68;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (WL_DEVICE->link.bssid[0] & 1)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->bssid[0] & 1)
    #endif
            WL_RX_FILTER = 0x581;
        else
            WL_RX_FILTER = 0x181;
        WL_RX_FILTER2 = 11;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_TX_STAT_CNT = 0;
        WL_CONTROL_00A = 0;
    #endif
        WL_MODE_RESET = 1;
        WL_US_COUNT_ENABLE = 1;
        WL_US_COMPARE_ENABLE = 1;
        ChangeWlState(WL_READY);
        break;
    case 3:
        WL_IF = 0xffff;
        WL_IE = 0xc03f;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_RX_OVERFLOW_IE = 0x1fff;
        WL_RX_INC_IE = 0;
        if (WL_DEVICE->rxOptions & 8)
            WL_RX_INC_IE |= 0x400;
        if (WL_DEVICE->link.bssid[0] & 1)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (link->bssid[0] & 1)
    #endif
            WL_RX_FILTER = 0x401;
        else
            WL_RX_FILTER = 1;
        WL_RX_FILTER2 = 11;
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_TX_STAT_CNT = 0;
        WL_CONTROL_00A = 0;
    #endif
        WL_MODE_RESET = 1;
        WL_US_COUNT_ENABLE = 1;
        WL_US_COMPARE_ENABLE = 1;
        WL_REGISTER(0x048) = 0;
        ChangeWlState(WL_READY);
        break;
    case 4:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_IF = 0xffff;
        WL_IE = 0;
        WL_RX_OVERFLOW_IE = 0;
        WL_TX_STAT_CNT = 0;
        WL_CONTROL_00A = 0;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        WL_IE = 0;
        WL_RX_OVERFLOW_IE = 0;
    #endif

        WL_MODE_RESET = 1;
        ChangeWlState(WL_READY);
        break;
    }
    WL_REGISTER(0x048) = 0;
    RequestWlTxPowerDown();
    WL_TX_SET = 2;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (WL_DEVICE->link.powerSave == 1)
        SetWlPowerState(2);
    /* Bound the wait even when the RF ready bit stays low.
     * 即使射频状态位没有置位，也只等待有限次数。 */
    for (timeout = 4000; timeout; timeout--) {
        if (WL_RF_PINS & 0x80)
            break;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (link->powerSave == 1)
        SetWlPowerState(2);
    WaitWlRfReadyVeneer();
#endif
}
