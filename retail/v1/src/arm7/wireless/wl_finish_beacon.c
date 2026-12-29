#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ReportWlBeaconSent CallWlBeaconSent
#endif

#include "wl_device.h"

void UpdateWlBeaconGameInfo(void);
int ReportWlBeaconSent(void);
void InitWlPeer(unsigned peer, const u16 *address);

void InitWlPeer(unsigned index, const u16 *address);

void FinishWlBeacon(void)
{
    if (WL_DEVICE->link.gameInfoChanged)
        UpdateWlBeaconGameInfo();
    if (WL_DEVICE->settings.reportBeacons)
        ReportWlBeaconSent();
}
