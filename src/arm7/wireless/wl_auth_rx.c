#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_elements.h"
#include "wl_irq.h"

void CopyWlAuthBody(const void *src, void *dst, u32 bytes);
u8 ReadWlByte(const u8 *address);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
#define AUTH_MLME WL_DEVICE->management.mlme
#define AUTH_MODE WL_DEVICE->link.mode
#define GetWlPeerState(i) WL_DEVICE->settings.peers[i].state
#define GetWlPeerChallenge(i) WL_DEVICE->settings.peers[i].challengeSeed
#define SetWlPeerChallenge(i, value) (WL_DEVICE->settings.peers[i].challengeSeed = (value))
#define WlAddressesEqual(a, b) \
    ((a)[2] == (b)[2] && (a)[1] == (b)[1] && (a)[0] == (b)[0])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define AUTH_MLME (*mlme)
    #define AUTH_MODE link->mode
#endif

static inline void FinishWlAuthentication(const struct WlAuthBody *auth, struct WlMlmeWork *mlme)
{
    CancelWlTimeout();
    if (!auth->status) {
        ChangeWlState(WL_AUTHENTICATED);
        AUTH_MLME.reply->result = 0;
        AUTH_MLME.reply->data[0] = 0;
    } else {
        AUTH_MLME.reply->result = 12;
        AUTH_MLME.reply->data[0] = auth->status;
    }
    AUTH_MLME.state = WL_AUTH_FINISH;
    ScheduleWlTask(2, 2);
}

void ReceiveWlAuthentication(struct WlRxFrame *frame)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct WlMlmeWork *mlme = 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
    struct WlMlmeWork *mlme = &WL_DEVICE->management.mlme;
#endif
    struct WlAuthBody *auth = (struct WlAuthBody *)frame->rx.data;
    int respond;
    u16 sequence;
    unsigned peer;
    u16 status;
    struct WlTxFrame *reply;

    if (WL_DEVICE->rxOptions & 8) {
        struct WlTransmit *tx = &WL_DEVICE->tx;
        u32 requests = WL_TX_REQUESTS;

        if (!((requests & 1) && tx->slots[0].active) &&
            !((requests & 4) && tx->slots[1].active) &&
            !((requests & 8) && tx->slots[2].active) && !(WL_RF_PINS & 1)) {
            WL_WEP_CNT = 0;
            WL_WEP_CNT = 0x8000;
            WL_DEVICE->rx.deferredResets = 0;
        }
    }
    respond = 0;
    sequence = auth->sequence + 1;
    peer = frame->peer;
    do {
        if (!peer) {
            status = 19;
            respond = 1;
            break;
        }
        if (AUTH_MODE == 1) {
            if (GetWlPeerState(peer) > (unsigned)WL_READY) {
                ChangeWlPeerState((u16)(int)peer, WL_READY);
                ReportWlDeauthentication(frame->rx.mac.addr2, 1);
            }
            if ((frame->rx.flags & 0x400) && GetWlPeerChallenge(peer)) {
                respond = 1;
                auth->algorithm = 1;
                status = 15;
                sequence = 4;
                SetWlPeerChallenge(peer, 0);
                break;
            }
        }

        /* A host handles requests. A client completes only its pending exchange.
         * 主机应答请求，子机只处理当前等待的回复。 */
        switch (auth->algorithm) {
        case 0:  /* Open system / 开放系统 */
            if (AUTH_MODE == 1 && WL_DEVICE->settings.authMode == 1) {
                status = 13;
                respond = 1;
                break;
            }
            if (AUTH_MODE == 1) {
                if (auth->sequence == 1) {
                    status = 0;
                    respond = 1;
                } else {
                    status = 14;
                    sequence = 2;
                    respond = 1;
                }
            } else if (AUTH_MODE != 1 && auth->sequence == 2
                       && AUTH_MLME.request->data[3] == 0
                       && WlAddressesEqual(AUTH_MLME.request->data, frame->rx.mac.addr2)
                       && AUTH_MLME.state == WL_AUTH_WAIT_SECOND) {
                FinishWlAuthentication(auth, mlme);
            }
            break;
        case 1:  /* Shared key / 共享密钥 */
            if (AUTH_MODE == 1) {
                ChangeWlPeerState((u16)(int)peer, WL_READY);
                if (auth->sequence == 1) {
                    reply = BuildWlAuthentication(frame->rx.mac.addr2, 128);
                    if (reply) {
                        reply->body.auth.algorithm = auth->algorithm;
                        reply->body.auth.sequence = sequence;
                        reply->body.auth.status = 0;
                        WriteWlChallenge(peer, reply);
                        QueueWlManagementFrame(reply);
                    }
                } else if (auth->sequence == 3) {
                    if (GetWlPeerState(peer) != WL_READY ||
                        !GetWlPeerChallenge(peer)) {
                        status = 1;
                        respond = 1;
                    } else if (!CheckWlChallenge(frame)) {
                        status = 15;
                        respond = 1;
                        SetWlPeerChallenge(peer, 0);
                    } else {
                    #if FW_REGION == INTL && FW_INTL_VERSION < 3
                        status = 0;
                        SetWlPeerChallenge(peer, 0);
                    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                        SetWlPeerChallenge(peer, 0);
                        status = 0;
                    #endif

                        respond = 1;
                    }
                } else {
                    SetWlPeerChallenge(peer, 0);
                    status = 14;
                    sequence = 2;
                    respond = 1;
                }
            } else {
                if (AUTH_MLME.request->data[3] != 1)
                    break;
                if (WlAddressesEqual(AUTH_MLME.request->data, frame->rx.mac.addr2) == 0)
                    break;
                if (auth->sequence == 2) {
                    if (AUTH_MLME.state != WL_AUTH_WAIT_SECOND)
                        break;
                    if (auth->status) {
                        CancelWlTimeout();
                        AUTH_MLME.state = WL_AUTH_FINISH;
                        AUTH_MLME.reply->result = 12;
                        AUTH_MLME.reply->data[0] = auth->status;
                        ScheduleWlTask(2, 2);
                        ChangeWlState(WL_READY);
                        break;
                    }
                    AUTH_MLME.state = WL_AUTH_WAIT_FOURTH;
                    reply = BuildWlAuthentication(frame->rx.mac.addr2,
                                                  ReadWlByte(frame->rx.data + sizeof(struct WlAuthBody) - 1));
                    if (reply) {
                        reply->header.control |= 0x4000;
                        CopyWlAuthBody(frame->rx.data, &reply->body.auth, frame->bodyLength + 1);
                        reply->body.auth.algorithm = auth->algorithm;
                        reply->body.auth.sequence = 3;
                        reply->body.auth.status = 0;
                        QueueWlManagementFrame(reply);
                    }
                } else if (auth->sequence == 4 && AUTH_MLME.state == WL_AUTH_WAIT_FOURTH) {
                    FinishWlAuthentication(auth, mlme);
                }
            }
            break;
        default:
            if (AUTH_MODE == 1) {
                status = 13;
                respond = 1;
            }
            break;
        }

    } while (0);

    if (respond) {
        reply = BuildWlAuthentication(frame->rx.mac.addr2, 0);
        if (reply) {
            reply->body.auth.algorithm = auth->algorithm;
            reply->body.auth.sequence = sequence;
            reply->body.auth.status = status;
            QueueWlManagementFrame(reply);
        }
    }
}
