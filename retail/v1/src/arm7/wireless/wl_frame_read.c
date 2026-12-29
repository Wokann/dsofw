#include "wl_fragment.h"

void ReadWlRxData(u16 *dst, const volatile u16 *src, u32 bytes);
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

struct WlRxFrame *ReadWlFrame(const u16 *src, unsigned length)
{
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, length + 34);
    struct WlRxFrame *frame;

    if (!message)
        return 0;
    frame = (struct WlRxFrame *)message->data;
    ReadWlRxData((u16 *)&frame->rx, src, length + 12);
    frame->bodyLength = length - 24;
    frame->rx.info = (frame->rx.info & 0xff) | ((u16)(frame->rx.signal & 0xff) << 8);
    return frame;
}
