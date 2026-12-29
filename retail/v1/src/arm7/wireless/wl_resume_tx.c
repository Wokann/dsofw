#include "wl_fragment.h"

#define LISTEN_COUNT (*(volatile u16 *)0x04808088)
#define TXREQ_SET (*(volatile u16 *)0x048080ae)

void StartWlTx(int channel);
void StartWlGroupTx(void);
void DrainWlRxRing(void);
struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);

#define CallWlRxError FlagWlError
#define buffers (&WL_DEVICE->buffers)
#define rxState (&WL_DEVICE->rx)

void DrainWlRxRing(void);

#undef buffers
#undef rxState
#undef CallWlRxError

void ResumeWlTx(void)
{
    #define txBuffers (&WL_DEVICE->buffers)
    if (!LISTEN_COUNT && txBuffers->queues[2].count) {
        TXREQ_SET = 8;
        StartWlGroupTx();
    } else {
        if (!(WL_DEVICE->powerSavePeers & ~WL_DEVICE->inactivePeers)) {
            TXREQ_SET = 8;
            if (txBuffers->queues[2].count)
                StartWlGroupTx();
        }
        TXREQ_SET = 5;
        if (txBuffers->queues[1].count)
            StartWlTx(1);
        if (txBuffers->queues[0].count)
            StartWlTx(0);
    }
    #undef txBuffers
}

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length);
