#include "radio_driver.h"

void CopyAuthAddress(const void *src, void *dst, u32 size);

struct DriverReply *DriverCommand04(u16 *work, const u16 *address, u16 mode, u16 timeout)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 4);
    request->words = 5;
    CopyAuthAddress(address, request->data, 6);
    request->data[3] = mode;
    request->data[4] = timeout;
    return ExchangeRequest(request, 6);
}
