#include "radio_driver.h"

void CopyAssociationAddress(const void *src, void *dst, u32 size);

struct DriverReply *AssociateWithStation(u16 *work, const u16 *address, u16 listenInterval, u16 timeout)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 6);
    request->words = 5;
    CopyAssociationAddress(address, request->data, 6);
    request->data[3] = listenInterval;
    request->data[4] = timeout;
    return ExchangeRequest(request, 3);
}
