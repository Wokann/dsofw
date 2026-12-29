#ifndef ARM7_WL_PEER_H
#define ARM7_WL_PEER_H

#include "types.h"

struct WlPeer;

void ReleaseWlAssociation(unsigned index);
void ClearWlTrafficBit(unsigned index);
void SetWlTrafficBit(unsigned index);

#define GetWlPeer(index) (&WL_DEVICE->settings.peers[index])

#endif
