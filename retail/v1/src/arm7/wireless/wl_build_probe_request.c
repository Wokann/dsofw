#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyProbeRequestHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlProbeRequest(const u16 *address)
{
    struct WlTxFrame *frame;
    unsigned n;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 90);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyProbeRequestHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, address);
#endif
    n = AppendWlSsid((u8 *)&frame->body);
    n += AppendWlRates((u8 *)&frame->body + n);
    frame->header.bodyLength = n;
    frame->header.length = n + WL_MAC_OVERHEAD;
    frame->header.control = 0x40;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, address);
#endif
    return frame;
}
