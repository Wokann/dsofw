#include "wl_device.h"
#include "wl_options.h"
#include "wl_registers.h"

extern const u16 WlDefaultSsidMask[16];
extern const u16 WlDefaultRateMasks[2];

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
int SetWlBeaconInterval(u16 interval);
int SetWlBeaconLossLimit(unsigned limit);
int SetWlPostBeacon(u16 value, int joining);
int SetWlSsidMask(const u16 *mask);
int SetWlShortPreamble(u16 enabled);
int SetWlAuthenticationMode(unsigned mode);
int SetWlChannel(unsigned channel, int change);
int SetWlRates(const u16 *rates);
int SetWlClearChannelAssessment(u16 mode, u16 threshold);
int SetWlLifetime(u16 value);
void SetWlRandomParams(u32 multiplier, u32 increment);

void InitWlDefaults(void)
{
    u16 address[3], channels;
    u32 multiplier;

    CopyWlConfig(0x36, sizeof(address), (u8 *)address);
    CopyWlConfig(0x3c, sizeof(channels), (u8 *)&channels);
    SetWlMacAddress(address);
    SetWlRetryLimit(7);
    SetWlEnabledChannels(channels & 0x7ffe);
    SetWlMode(2);
    SetWlRateMode(0);
    SetWlPrivacyMode(0);
    SetWlKeyIndex(0);
    LoadWlKeys(WlDefaultKeys);
    SetWlBeaconInterval(500);
    SetWlOmitBeaconSsid(0);
    SetWlRequireProbeSsid(0);
    SetWlBeaconLossLimit(16);
    SetWlPostBeacon(0xffff, 0);
    SetWlSsidMask(WlDefaultSsidMask);
    SetWlShortPreamble(1);
    SetWlAuthenticationMode(0);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    SetWlChannel(10, 0);
#endif
    SetWlRates(WlDefaultRateMasks);
    SetWlClearChannelAssessment(0, 31);
    SetWlLifetime(5);
    SetWlOptions45(0, 0);
    SetWlOption3(0);
    SetWlBeaconReporting(0);
    multiplier = WL_RANDOM;
    multiplier += WL_RANDOM << 8;
    SetWlRandomParams(multiplier, WL_RANDOM);
    WL_DEVICE->link.powerOption = 1;
}
