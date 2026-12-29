#include "radio_driver.h"

void CopyDisconnectAddress(const void *src, void *dst, u32 size);

struct DriverReply *DisconnectStation(u16 *work, const u16 *address, u16 reason)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 5);
    request->words = 4;
    CopyDisconnectAddress(address, request->data, 6);
    request->data[3] = reason;
    return ExchangeRequest(request, 4);
}
