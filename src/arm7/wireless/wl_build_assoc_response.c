#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyAssociationResponseHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlAssociationResponse(unsigned peer, unsigned status, const u8 *ssid)
{
    struct WlTxFrame *frame;
    unsigned id, length, i;
    u8 *saved;
    struct DriverMessage *message = AllocWlMessage(&WL_DEVICE->buffers.events, 96);

    if (!message) {
        FlagWlError(2);
        return (struct WlTxFrame *)message;
    }
    message->operation = 0xffff;
    frame = (struct WlTxFrame *)message->data;
    if (!status) {
        id = AllocateWlAssociation(peer);
        if (!id)
            status = 19;
    } else {
        id = 0;
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyAssociationResponseHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, GetWlPeerAddress(peer));
#endif
    frame->body.association.capability = WL_DEVICE->link.capability;
    frame->body.association.status = status;
    frame->body.association.id = id;
    if (id)
        frame->body.association.id |= 0xc000;
    frame->header.bodyLength = 6 + AppendWlRates((u8 *)(&frame->body.association + 1));
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0x10;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, WL_DEVICE->settings.peers[peer].address);
#endif
    /* The completion callback reads the SSID just beyond the transmitted bytes.
     * SSID 保存在发送范围之后，供完成回调读取。 */
    saved = (u8 *)&frame->header.control + frame->header.length;
    if (ssid) {
        length = ReadWlByte(ssid + 1);
        WriteWlByte(saved++, ReadWlByte(ssid));
        WriteWlByte(saved++, length);
        for (i = 0; i < length; i++, saved++)
            WriteWlByte(saved, ReadWlByte(ssid + 2 + i));
    } else {
        WriteWlByte(saved, 0);
        WriteWlByte(saved + 1, 0);
    }
    return frame;
}
