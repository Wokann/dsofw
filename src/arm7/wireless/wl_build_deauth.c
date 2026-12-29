#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyDeauthenticationHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlDeauthentication(const u16 *address, u16 reason)
{
    struct WlTxFrame *frame;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 54);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyDeauthenticationHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, address);
#endif
    frame->body.reason = reason;
    frame->header.bodyLength = 2;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0xc0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, address);
#endif
    return frame;
}
