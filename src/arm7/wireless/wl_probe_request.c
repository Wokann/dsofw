#include "wl_elements.h"

void ClearWlProbeElements(u32 value, void *dest, unsigned size);
struct WlTxFrame *BuildWlProbeResponse(const u16 *address);

void ReceiveWlProbeRequest(struct WlRxFrame *frame)
{
    struct WlElements elements;
    struct WlTxFrame *reply;

    if (!(frame->rx.mac.addr3[0] & 1) && !(frame->rx.flags & 0x8000))
        return;
    {
        volatile u32 zero = 0;
        ClearWlProbeElements(zero, &elements, sizeof(elements));
    }
    elements.start = frame->rx.data;
    elements.length = frame->bodyLength;
    if (!WL_DEVICE->settings.requireProbeSsid)
        elements.present = WL_ALLOW_EMPTY_SSID;
    ParseWlElements(&elements);
    if ((elements.matches & WL_MATCH_SSID) == 1) {
        reply = BuildWlProbeResponse(frame->rx.mac.addr2);
        if (reply)
            QueueWlManagementFrame(reply);
    }
}
