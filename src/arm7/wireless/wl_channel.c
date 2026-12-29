#include "wl_device.h"
#include "wl_registers.h"

#define WL_POWER_FORCE WL_REGISTER(0x040)
#define WL_POWER_STATE WL_REGISTER(0x03c)
#define WL_MODE_WEP WL_REGISTER(0x006)
#define WL_PREAMBLE WL_REGISTER(0x0bc)
#define WL_RATE_TIMING WL_REGISTER(0x140)

void WaitWlMs(int ms);
void WaitWlUs(u32 us);
void InitWlRf(void);
int SetWlPostBeacon(u16 value, int joining);
void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
unsigned SelectWlTxRate(void);
void UpdateWlRateTiming(void);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void ReadWlFlashRange(unsigned offset, unsigned size, u8 *dst);
    #define WL_RF_STATUS WL_REGISTER(0x214)

    unsigned WlChannelEnabled(unsigned channel);

#endif

int SetWlChannel(unsigned channel, int change)
{
    u32 i, offset, value, index;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define readConfig CopyWlConfig
        struct WlDevice *device = WL_DEVICE;

        if (!((1u << channel) & device->settings.enabledChannels))
            return 5;
        device->link.channel = channel;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void (*readConfig)(unsigned, unsigned, u8 *) = change ? ReadWlFlashRange : CopyWlConfig;
    u32 power, state, rf;

    if (!WlChannelEnabled(channel))
        return 5;
    /* Retune only after the power and RF state registers settle.
     * 等待电源及射频状态就绪后再切换信道。 */
    power = WL_POWER_FORCE;
    WL_POWER_FORCE = 0x8001;
    do {
        state = WL_POWER_STATE >> 8;
        rf = WL_RF_STATUS;
    } while (state != 2 || (rf != 0 && rf != 9));
    WL_DEVICE->link.channel = channel;
#endif

    switch (WL_DEVICE->radio.params.type) {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case 4:
        break;
#endif
    case 2:
    case 5: {
        u32 rowOffset, base, channelIndex;

        /* Two 24-bit writes per channel. / 每个信道有两条 24 位射频指令。 */
        value = 0;
        channelIndex = channel - 1;
        rowOffset = channelIndex * 6;
        readConfig(0xf2 + rowOffset, 3, (u8 *)&value);
        WriteWlRf(value);
        readConfig(0xf5 + rowOffset, 3, (u8 *)&value);
        WriteWlRf(value);
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (change)
            WaitWlUs(1500);
    #endif
        value = 0;
        base = WL_DEVICE->radio.powerBase;
        if (base & 0x10000) {
            if (!(base & 0x8000)) {
                readConfig(0x154 + channelIndex, 1, (u8 *)&value);
                value = WL_DEVICE->radio.powerBase | ((value & 31) << 10);
                WriteWlRf(value);
            }
        } else {
            readConfig(0x146 + channelIndex, 1, (u8 *)&value);
            WriteWlBaseband(0x1e, value);
        }
        break;
    }
    case 3:
        /* A row holds a register index and one value for each of 14 channels.
         * 每行首字节是寄存器编号，后面是 14 个信道各自的值。 */
        offset = WL_DEVICE->radio.params.count + RF_DATA_OFFSET + 1;
        for (i = 0; i < WL_DEVICE->radio.bbChannelRows; i++) {
            index = value = 0;
            readConfig(offset, 1, (u8 *)&index);
            readConfig(offset + channel, 1, (u8 *)&value);
            WriteWlBaseband(index, value);
            offset += 15;
        }
        for (unsigned j = 0; j < WL_DEVICE->radio.params.rfChannelRows; j++) {
            value = 0;
            readConfig(offset, 1, (u8 *)&value);
            value <<= 8;
            readConfig(offset + channel, 1, (u8 *)&value);
            value |= 0x50000;
            WriteWlRf(value);
            offset += 15;
        }
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (change)
            WaitWlUs(1500);
    #endif
        break;
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #undef readConfig
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    WL_POWER_FORCE = power;
    WL_REGISTER(0x048) = 3;
#endif
    return 0;
}

int SetWlRates(const u16 *rates)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->link.rates.basic = rates[0];
    WL_DEVICE->link.rates.supported = rates[1] | rates[0];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRateSet *dest = &WL_DEVICE->link.rates;
    dest->basic = rates[0];
    dest->supported = rates[1] | rates[0];
#endif

    UpdateWlRateTiming();
    return 0;
}

void UpdateWlRateTiming(void)
{
    u32 timing = 0xe2e2;

    CopyWlConfig(0x58, 2, (u8 *)&timing);
    timing += 0x202;
    if (SelectWlTxRate() == 20) {
        timing -= 0x6161;
        if (WL_PREAMBLE & 2)
            timing -= 0x6060;
    }
    WL_RATE_TIMING = timing;
}

int SetWlPowerSave(unsigned enabled)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define settingsRef (&WL_DEVICE->settings)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlSettings *settingsRef = &WL_DEVICE->settings;
#endif
    WL_DEVICE->link.powerSave = (u16)enabled;
    if (enabled && settingsRef->configuredMode != 1) {
        WL_MODE_WEP |= 0x40;
    } else {
        WL_MODE_WEP &= ~0x40;
        SetWlPostBeacon(settingsRef->postBeacon, 0);
    }
#undef settingsRef
    return 0;
}

int SetWlPowerState(unsigned state)
{
    WL_DEVICE->link.powerStateBit1 = (u16)(state >> 1);
    WL_POWER_STATE = state;
    return 0;
}

int SetWlPowerForce(u16 value)
{
    WL_POWER_FORCE = value;
    return 0;
}

void PowerDownWlRadio(void)
{
    u32 value;

    switch (WL_DEVICE->radio.params.type) {
    case 2:
        WriteWlRf(0xc008);
        break;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case 3:
        break;
#endif
    }
    value = ReadWlBaseband(0x1e);
    value |= 0x3f;
    WriteWlBaseband(0x1e, value);
    BB_POWER = 0x800d;
    WIFI_POWER_US = 1;
}

void PowerUpWlRadio(void)
{
    u32 value;

    WIFI_POWER_US = 0;
    WaitWlMs(8);
    BB_POWER = 0;
    switch (WL_DEVICE->radio.params.type) {
    case 2:
        value = ReadWlBaseband(1);
        WriteWlBaseband(1, value & 0x7f);
        WriteWlBaseband(1, value);
        WaitWlMs(40);
        InitWlRf();
        break;
    case 3:
        InitWlRf();
        break;
    }
}
