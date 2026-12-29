#include "wl_device.h"

void CancelWlTimeout(void);
void ResetWlBuffers(void);

void ResetWlDevice(void)
{
    CancelWlTimeout();
    PowerDownWlRadio();
    InitWlRegisters();
    ResetWlBuffers();
    InitWlScheduler();
    InitWlLink(WL_DEVICE->settings.peers, WL_DEVICE->settings.peerCapacity);
    ResetWlPending();
    InitWlManagement();
    InitWlPeerTable();
    InitWlDefaults();
}

