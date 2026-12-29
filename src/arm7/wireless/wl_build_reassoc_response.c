#include "wl_service_calls.h"
#include "wl_frame.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void CopyReassociationResponseHeader(const void *src, void *dst, u32 bytes);
#endif

struct WlTxFrame *BuildWlReassociationResponse(unsigned peer, unsigned status, const u8 *ssid)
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
    CopyReassociationResponseHeader(&WL_DEVICE->txTemplate, &frame->header, sizeof(frame->header));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    InitWlTxHeader(&frame->header, GetWlPeerAddress(peer));
#endif
    frame->body.association.capability = WL_DEVICE->link.capability;
    frame->body.association.status = status;
    /* Reassociation sets both high bits even when no ID was assigned.
     * 重新关联应答即使未分配 ID，也会置位最高两位。 */
    id |= 0xc000;
    frame->body.association.id = id;
    frame->header.bodyLength = 6 + AppendWlRates((u8 *)(&frame->body.association + 1));
    frame->header.length = frame->header.bodyLength + WL_MAC_OVERHEAD;
    frame->header.control = 0x30;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    CopyWlAddress(frame->header.destination, WL_DEVICE->settings.peers[peer].address);
#endif
    /* The completion callback reads the SSID just beyond the transmitted bytes.
     * SSID 保存在发送范围之后，供完成回调读取。 */
    saved = (u8 *)&frame->header.control + frame->header.length;
    if (ssid) {
        length = ReadWlByte(ssid + 1);
        WriteWlByte(saved, ReadWlByte(ssid));
        WriteWlByte(saved + 1, length);
        saved += 2;
        for (i = 0; i < length; i++) {
            WriteWlByte(saved, ReadWlByte(ssid + 2 + i));
            saved++;
        }
    } else {
        WriteWlByte(saved, 0);
        WriteWlByte(saved + 1, 0);
    }
    return frame;
}
