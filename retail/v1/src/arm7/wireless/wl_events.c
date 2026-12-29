#include "wl_service_calls.h"
#include "wl_task_call.h"
#include "wl_elements.h"

u8 ReadWlByte(const u8 *address);
void WriteWlByte(u8 *address, u8 value);

static inline void CopyEventSsid(struct DriverAssociationEvent *event, const u8 *ssid)
{
    unsigned i;

    event->ssidLength = ReadWlByte(ssid + 1);
    i = 0;
    ssid += 2;
    for (; i < event->ssidLength; i++) {
        if (i >= 32)
            break;
        WriteWlByte(event->ssid + i, ReadWlByte(ssid + i));
    }
    for (; i < 32; i++)
        WriteWlByte(event->ssid + i, 0);
}

void FinishWlManagement(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->command.pending &= ~1;
    SendWlReply(&WL_DEVICE->buffers.requests, WL_DEVICE->command.current);
    if (WL_DEVICE->buffers.requests.count)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlBuffers *buffers = &WL_DEVICE->buffers;
    struct WlCommandState *command = &WL_DEVICE->command;

    command->pending = command->pending & ~1;
    SendWlReply(&buffers->requests, command->current);
    if (buffers->requests.count)
#endif
        ScheduleWlTask(2, WL_DISPATCH);
}

int ReportWlAuthentication(const u16 *address, u16 algorithm)
{
    struct DriverMessage *event = AllocWlMessage(&WL_DEVICE->buffers.events, 24);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->operation = 0x84;
    event->words = 4;
    CopyWlAddress(event->data, address);
    event->data[3] = algorithm;
    SendWlReply(&WL_DEVICE->buffers.events, event);
    return 1;
}

int ReportWlDeauthentication(const u16 *address, u16 reason)
{
    struct DriverMessage *event = AllocWlMessage(&WL_DEVICE->buffers.events, 24);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->operation = 0x85;
    event->words = 4;
    CopyWlAddress(event->data, address);
    event->data[3] = reason;
    SendWlReply(&WL_DEVICE->buffers.events, event);
    return 1;
}

int ReportWlAssociation(const u16 *address, u16 associationId, const u8 *ssid)
{
    struct DriverAssociationEvent *event = (void *)AllocWlMessage(
        &WL_DEVICE->buffers.events, sizeof(struct DriverMessage) + 21 * sizeof(u16));

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->message.operation = 0x86;
    event->message.words = 21;
    CopyWlAddress(event->address, address);
    event->associationId = associationId & 0xfff;
    CopyEventSsid(event, ssid);
    SendWlReply(&WL_DEVICE->buffers.events, &event->message);
    return 1;
}

int ReportWlReassociation(const u16 *address, u16 associationId, const u8 *ssid)
{
    struct DriverAssociationEvent *event = (void *)AllocWlMessage(
        &WL_DEVICE->buffers.events, sizeof(struct DriverMessage) + 21 * sizeof(u16));

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->message.operation = 0x87;
    event->message.words = 21;
    CopyWlAddress(event->address, address);
    /* Only the association report masks the high bits. / 只有首次关联事件会屏蔽高位。 */
    event->associationId = associationId;
    CopyEventSsid(event, ssid);
    SendWlReply(&WL_DEVICE->buffers.events, &event->message);
    return 1;
}

int ReportWlDisassociation(const u16 *address, u16 reason)
{
    struct DriverMessage *event = AllocWlMessage(&WL_DEVICE->buffers.events, 24);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->operation = 0x88;
    event->words = 4;
    CopyWlAddress(event->data, address);
    event->data[3] = reason;
    SendWlReply(&WL_DEVICE->buffers.events, event);
    return 1;
}

int ReportWlBeaconLoss(const u16 *address)
{
    struct DriverMessage *event = AllocWlMessage(&WL_DEVICE->buffers.events, 22);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->operation = 0x8b;
    event->words = 3;
    CopyWlAddress(event->data, address);
    SendWlReply(&WL_DEVICE->buffers.events, event);
    return 1;
}

int ReportWlBeaconSent(void)
{
    struct DriverMessage *event = AllocWlMessage(&WL_DEVICE->buffers.events, 16);

    if (!event) {
        FlagWlError(1);
        return 0;
    }
    event->operation = 0x8c;
    event->words = 0;
    SendWlReply(&WL_DEVICE->buffers.events, event);
    return 1;
}
