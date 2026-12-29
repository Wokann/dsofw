#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ReceiveWlFrame228 HandleWlFrame228
#endif

#include "wl_service_calls.h"
#include "wl_elements.h"
#include "wl_irq.h"
#include "radio_frame.h"

#define RADIO_WORD(field) ((u32)&((struct RadioFrame *)0)->field / sizeof(u16))

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline unsigned SameAddress(const u16 *a, const u16 *b)
{
    return a[2] == b[2] && a[1] == b[1] && a[0] == b[0];
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define SameAddress WlAddressesEqual
#endif

static inline unsigned CountPolledPeers(u16 mask)
{
    unsigned count = 0;
    for (; mask; mask >>= 1) {
        if (mask & 1)
            count++;
    }
    return count;
}

int ReceiveWlFrame228(struct WlRxFrame *frame)
{
    unsigned count;
    unsigned location;
    struct WlLink *link = &WL_DEVICE->link;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define POLL_LINK (WL_DEVICE->link)
    #define POLL_RX (WL_DEVICE->rx)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlRxState *rx = &WL_DEVICE->rx;
#define POLL_LINK (*link)
#define POLL_RX (*rx)
#endif
    struct DriverMessage *message;

    if (POLL_LINK.state != WL_ACTIVE)
        return 1;
    /* The sequence check precedes the parent address filter.
     * 先判断重复序号，再核对主机地址。 */
    if (POLL_RX.lastPollSequence == frame->rx.mac.sequence.value) {
        WL_DEVICE->counters[WL_DUPLICATE_POLLS]++;
        return 1;
    }
    POLL_RX.lastPollSequence = frame->rx.mac.sequence.value;
    if (!SameAddress(frame->rx.mac.addr2, link->bssid) ||
        !SameAddress(frame->rx.mac.addr3, link->parentAddress))
        return 1;
    if (!((u16)(1 << POLL_LINK.associationId) & ((u16 *)frame->rx.data)[1]))
        POLL_RX.pollFlags = 0;
    else
        POLL_RX.pollFlags = 0x2000;
    location = WL_REPLY2;
    if ((location & 0x8000) && (WL_RAM + 2)[location & 0x7fff])
        POLL_RX.pollFlags |= 0x4000;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->settings.peers[POLL_LINK.parentPeer].lifetime =
        WL_DEVICE->settings.peers[POLL_LINK.parentPeer].lifetimeLimit;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RefreshWlPeerLifetime(link->parentPeer);
#endif
    frame->bodyLength = frame->rx.length - 28;
    message = (struct DriverMessage *)frame - 1;
    message->operation = 0x182;
    message->words = (frame->bodyLength + 49u) >> 1;
    count = CountPolledPeers(message->data[RADIO_WORD(mask)]);
    message->data[RADIO_WORD(flags)] |=
        ((WL_REPLY1 & 0x8000) >> 3) | (POLL_RX.pollFlags | ((WL_REPLY2 & 0x8000) >> 4));
    message->data[RADIO_WORD(deadline)] = message->data[RADIO_WORD(timestamp)]
        + ((count * (message->data[RADIO_WORD(replyTime)] + 10) + 252) >> 4);
    SendWlReply(&WL_DEVICE->buffers.events, message);
    return 0;
}
#undef POLL_LINK
#undef POLL_RX
