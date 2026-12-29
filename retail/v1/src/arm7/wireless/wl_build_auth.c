#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyAuthenticationHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlAuthentication(const u16 *address, u16 challengeLength)
{
    struct WlTxFrame *frame;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 314 + challengeLength);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyAuthenticationHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, address);
#endif
    /* Only the element header is initialized here.
     * 这里只写入信息元素的类型和长度。 */
    if (challengeLength) {
        WriteWlByte(&frame->body.auth.elementId, 16);
        WriteWlByte(&frame->body.auth.length, challengeLength);
        challengeLength += 2;
    }
    frame->header.bodyLength = 6 + challengeLength;
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0xb0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, address);
#endif
    return frame;
}
