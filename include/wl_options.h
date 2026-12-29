#ifndef WL_OPTIONS_H
#define WL_OPTIONS_H

#include "wl_device.h"

int SetWlOption3(unsigned enabled);
int SetWlOptions45(unsigned mode, unsigned enabled);
int SetWlBeaconReporting(unsigned enabled);
int SetWlBssid(const u16 *address);
int SetWlSsid(u16 length, const u16 *ssid);

int SetWlMacAddress(const u16 *address);
int SetWlRetryLimit(u16 limit);
int SetWlEnabledChannels(u16 mask);
int SetWlMode(u16 mode);
int SetWlRateMode(unsigned mode);
int SetWlPrivacyMode(unsigned mode);
int SetWlKeyIndex(unsigned index);
int LoadWlKeys(const u16 keys[4][10]);
int SetWlOmitBeaconSsid(u16 enabled);
int SetWlRequireProbeSsid(u16 enabled);

#endif
