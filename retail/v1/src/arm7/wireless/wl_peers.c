#include "wl_service_calls.h"
#include "wl_device.h"

#define TXREQ_RESET (*(volatile u16 *)0x048080ac)
#define TXREQ_SET (*(volatile u16 *)0x048080ae)

void QueueWlGroupFrame(struct WlQueue *queue, struct DriverMessage *message)
{
    #define groupQueue (&WL_DEVICE->buffers.queues[2])
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (!groupQueue->count)
        SetWlTrafficBit(0);
    MoveWlMessage(queue, groupQueue, message);
    EnableWlIrqs(mask);
}

void IncrementWlPeerQueue(struct WlTxFrame *frame)
{
    struct WlPeer *peer;

    unsigned index = frame->header.peer;
    u32 mask;

    peer = GetWlPeer(index);
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (WL_DEVICE->link.mode == 1 && !peer->queued)
        SetWlTrafficBit(index);
    peer->queued++;
    EnableWlIrqs(mask);
    peer->lifetime = peer->lifetimeLimit;
}

void DecrementWlPeerQueue(struct WlTxFrame *frame)
{
    struct WlPeer *peer;

    unsigned index = frame->header.peer;
    u32 mask;

    peer = GetWlPeer(index);
    mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (WL_DEVICE->link.mode == 1 && peer->queued == 1)
        ClearWlTrafficBit(index);
    peer->queued--;
    EnableWlIrqs(mask);
}

void ChangeWlPeerState(unsigned index, unsigned state)
{
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);

    if (state < WL_ACTIVE) {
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

    EnableWlIrqs(mask);
}

void SetWlPeerSignal(unsigned index, u16 signal)
{
    GetWlPeer(index)->rxSignal = signal;
}

void SetWlPeerPowerSave(unsigned index, unsigned enabled)
{
    WL_DEVICE->powerSavePeers = (WL_DEVICE->powerSavePeers & ~(1 << index)) | (enabled << index);
    if (WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers)
        TXREQ_RESET = 8;
    else
        TXREQ_SET = 8;
}
