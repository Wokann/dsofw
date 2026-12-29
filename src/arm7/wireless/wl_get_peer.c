#include "wl_device.h"

struct WlPeer *GetWlPeer(unsigned index)
{
    return &WL_DEVICE->settings.peers[index];
}
