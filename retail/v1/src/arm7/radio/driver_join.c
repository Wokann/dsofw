#include "radio_driver.h"

void CopyJoinDescriptor(const void *src, void *dst, u32 size);

struct DriverReply *DriverCommand03(u16 *work, u16 timeout, const struct ScanHeader *header)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 3);
    request->words = 2 + sizeof(*header) / sizeof(u16);
    request->data[0] = timeout;
    request->data[1] = 0;
    /* V1 copies 68 bytes. ExchangeRequest overwrites the last four with the reply header.
     * V1 复制 68 字节，最后四字节随即由回复头覆盖。 */
    CopyJoinDescriptor(header, &request->data[2], sizeof(*header) + 2 * sizeof(u16));
    return ExchangeRequest(request, 5);
}
