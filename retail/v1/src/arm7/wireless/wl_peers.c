#include "wl_service_calls.h"
#include "wl_device.h"

#define TXREQ_RESET (*(volatile u16 *)0x048080ac)
#define TXREQ_SET (*(volatile u16 *)0x048080ae)

void QueueWlGroupFrame(struct WlQueue *queue, struct DriverMessage *message)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define groupQueue (&WL_DEVICE->buffers.queues[2])
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlQueue *groupQueue = &WL_DEVICE->buffers.queues[2];
#endif
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (!groupQueue->count)
        SetWlTrafficBit(0);
    MoveWlMessage(queue, groupQueue, message);
    EnableWlIrqs(mask);
}

void IncrementWlPeerQueue(struct WlTxFrame *frame)
{
    struct WlPeer *peer;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned index = frame->header.peer;
    u32 mask;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 mask;
    unsigned index = frame->header.peer;
#endif

    peer = GetWlPeer(index);
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (WL_DEVICE->link.mode == 1 && !peer->queued)
        SetWlTrafficBit(index);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    peer->queued++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    peer->queued = peer->queued + 1;
#endif
    EnableWlIrqs(mask);
    peer->lifetime = peer->lifetimeLimit;
}

void DecrementWlPeerQueue(struct WlTxFrame *frame)
{
    struct WlPeer *peer;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned index = frame->header.peer;
    u32 mask;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u32 mask;
    unsigned index = frame->header.peer;
#endif

    peer = GetWlPeer(index);
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (WL_DEVICE->link.mode == 1 && peer->queued == 1)
        ClearWlTrafficBit(index);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    peer->queued--;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    peer->queued = peer->queued - 1;
#endif
    EnableWlIrqs(mask);
}

void ChangeWlPeerState(unsigned index, unsigned state)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (state < WL_ACTIVE) {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
        WL_DEVICE->txAllowedPeers |= 1 << index;
        WL_DEVICE->inactivePeers |= 1 << index;
        if (WL_DEVICE->link.mode == 1 && WL_DEVICE->settings.peers[index].state == WL_ACTIVE)
            ReleaseWlAssociation(index);
    } else {
        WL_DEVICE->inactivePeers &= ~(1 << index);
        if (((WL_DEVICE->powerSavePeers >> index) & 1)
            && WL_DEVICE->settings.peers[index].state == WL_ACTIVE)
            WL_DEVICE->txAllowedPeers &= ~(1 << index);
    }
    WL_DEVICE->settings.peers[index].state = state;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        ResumeWlPeerTx(index);
        WL_DEVICE->inactivePeers = WL_DEVICE->inactivePeers | 1 << index;
        if (WL_DEVICE->link.mode == 1 && GetWlPeerState(index) == WL_ACTIVE)
            ReleaseWlAssociation(index);
    } else {
        WL_DEVICE->inactivePeers = WL_DEVICE->inactivePeers & ~(1 << index);
        if (IsWlPeerPowerSaving(index))
            SuspendWlPeerTx(index);
    }
    GetWlPeer(index)->state = state;
#endif

    EnableWlIrqs(mask);
}

void SetWlPeerSignal(unsigned index, u16 signal)
{
    GetWlPeer(index)->rxSignal = signal;
}

void SetWlPeerPowerSave(unsigned index, unsigned enabled)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->powerSavePeers = (WL_DEVICE->powerSavePeers & ~(1 << index)) | (enabled << index);
    if (WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlPeerState *state = &WL_DEVICE->peerState;

    state->powerSavePeers = (state->powerSavePeers & ~(1 << index)) | (enabled << index);
    if (state->powerSavePeers & ~state->inactivePeers)
#endif
        TXREQ_RESET = 8;
    else
        TXREQ_SET = 8;
}
