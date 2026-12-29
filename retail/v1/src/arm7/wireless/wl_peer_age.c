#include "wl_service_calls.h"
#include "wl_device.h"

int ReportWlDeauthentication(const u16 *address, u16 reason);
void ChangeWlState(u16 state);
void ClearWlAssociationId(void);
void ChangeWlPeerState(unsigned peer, unsigned state);

void AgeWlPeers(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define PEER_DEVICE WL_DEVICE
        struct WlPeer *peer = WL_DEVICE->settings.peers + 1;
        unsigned count = WL_DEVICE->peerCount;
        unsigned seen;
        unsigned i;

        if (count <= 1)
            return;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        struct WlDevice *dev = WL_DEVICE;
    #define PEER_DEVICE dev
        struct WlPeer *peer = PEER_DEVICE->settings.peers + 1;
        unsigned seen;
        unsigned i;
        unsigned count = PEER_DEVICE->peerCount;
#endif

    seen = 0;
    for (i = 1; i < PEER_DEVICE->settings.peerLimit; i++, peer++) {
        if (!peer->state)
            continue;
        /* Only finite, nonzero lifetimes count down.
         * 存活时间为零或无限时跳过倒计时。 */
        if (peer->lifetime && peer->lifetime != 0xffff) {
            peer->lifetime--;
            if (!peer->lifetime) {
                if ((unsigned)peer->state >= WL_READY) {
                    CancelWlPeerTx(i);
                    if (PEER_DEVICE->link.mode == 1) {
                        if ((unsigned)peer->state > WL_READY)
                            ReportWlDeauthentication(peer->address, 1);
                    } else if (i == PEER_DEVICE->link.parentPeer) {
                        ChangeWlState(WL_READY);
                        ClearWlAssociationId();
                        ReportWlDeauthentication(peer->address, 1);
                    }
                    ChangeWlPeerState((u16)i, WL_READY);
                }
                peer->state = 0;
                PEER_DEVICE->peerCount--;
            }
        }
        if (++seen >= count)
            break;
    }
}
#undef PEER_DEVICE
