#ifndef ARM7_WL_PEER_H
#define ARM7_WL_PEER_H

#include "types.h"

struct WlPeer;

void ReleaseWlAssociation(unsigned index);
void ClearWlTrafficBit(unsigned index);
void SetWlTrafficBit(unsigned index);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GetWlPeer(index) (&WL_DEVICE->settings.peers[index])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeer *GetWlPeer(unsigned index);
    unsigned GetWlPeerQueueLength(unsigned index);
    unsigned GetWlPeerAssociationId(unsigned index);
    unsigned GetWlPeerRate(unsigned index);
    unsigned GetWlPeerSequence(unsigned index);
    u16 GetWlPeerChallenge(unsigned index);
    u16 *GetWlPeerAddress(unsigned index);
    unsigned IsWlPeerPowerSaving(unsigned index);
    unsigned CanTransmitToWlPeer(unsigned index);
    unsigned GetWlPeerState(unsigned index);

    void RefreshWlPeerLifetime(unsigned index);
    void SetWlPeerChallenge(unsigned index, unsigned value);
    void SetWlPeerSequence(unsigned index, unsigned value);
    void SetWlPeerRates(unsigned index, unsigned value);
    void SetWlPeerCapability(unsigned index, unsigned value);
    void ResumeWlPeerTx(unsigned index);
    void SuspendWlPeerTx(unsigned index);
#endif

#endif
