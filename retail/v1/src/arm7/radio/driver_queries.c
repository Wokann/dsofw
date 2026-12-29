#include "radio_driver.h"

int RadioDivide(int value, int divisor);
void RadioCopy16(const void *source, void *dest, u32 bytes);
static struct DriverReply *QueryDriver(u16 *work, u16 operation, u16 words);

struct DriverReply *SetDriverGameInfo(u16 *work, u16 size, void *data)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    GetWirelessService();
    InitRequest(request, 0x245);
    request->words = 1 + RadioDivide(size + 1, 2);
    request->data[0] = size;
    RadioCopy16(data, &request->data[1], size);
    return ExchangeRequest(request, 1);
}

struct DriverReply *DriverCommand281(u16 *work)
{
    return QueryDriver(work, 0x281, 4);
}

struct DriverReply *DriverCommand283(u16 *work)
{
    return QueryDriver(work, 0x283, 3);
}

struct DriverReply *DriverCommand284(u16 *work)
{
    return QueryDriver(work, 0x284, 2);
}

struct DriverReply *DriverCommand301(u16 *work)
{
    return QueryDriver(work, 0x301, 1);
}

struct DriverReply *DriverCommand302(u16 *work)
{
    return QueryDriver(work, 0x302, 1);
}

struct DriverReply *DriverCommand303(u16 *work)
{
    return QueryDriver(work, 0x303, 1);
}

struct DriverReply *DriverCommand304(u16 *work)
{
    return QueryDriver(work, 0x304, 1);
}

struct DriverReply *DriverCommand305(u16 *work)
{
    return QueryDriver(work, 0x305, 1);
}

struct DriverReply *QueryRadioVersion(u16 *work)
{
    return QueryDriver(work, 0x306, 9);
}

struct DriverReply *DriverCommand307(u16 *work)
{
    return QueryDriver(work, 0x307, 92);
}

struct DriverReply *DriverCommand308(u16 *work)
{
    return QueryDriver(work, 0x308, 2);
}

struct DriverReply *DriverCommand309(u16 *work, u16 a, u16 b, u16 c, u16 d)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0x309);
    request->words = 4;
    request->data[0] = a;
    request->data[1] = b;
    request->data[2] = c;
    request->data[3] = d;
    return ExchangeRequest(request, 1);
}

static struct DriverReply *QueryDriver(u16 *work, u16 operation, u16 words)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, operation);
    request->words = 0;
    return ExchangeRequest(request, words);
}
