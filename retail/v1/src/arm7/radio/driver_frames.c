#include "radio_driver.h"

void RadioCopyPayload16(const void *src, void *dst, u32 bytes);

struct DriverReply *DriverCommand0A(u16 *work, u16 mode, u16 threshold, u16 duration, void *channels)
{
    struct DriverMeasureRequest *measure = (struct DriverMeasureRequest *)work;

    InitRequest(&measure->message, 0x0a);
    measure->message.words = 12;
    measure->reserved = 0;
    measure->mode = mode;
    measure->threshold = threshold;
    measure->duration = duration;
    RadioCopyPayload16(channels, measure->channels, sizeof(measure->channels));
    return ExchangeRequest(&measure->message, 18);
}

struct DriverReply *SendChildFrame(u32 *work, u16 length, u16 header, void *data)
{
    struct WlReplyRequest *request = (struct WlReplyRequest *)work;

    InitRequest(&request->message, 0x101);
    request->message.words = 4;
    request->length = length;
    request->header = header;
    request->data = data;
    return ExchangeRequest(&request->message, 1);
}

struct DriverReply *SendParentFrame(u32 *work, u16 mode, u16 retryLimit, u16 receiveSize,
                                    u16 receivers, u16 deadline, u16 timestamp,
                                    u16 length, u16 header, void *data)
{
    struct WlPollRequest *request = (struct WlPollRequest *)work;

    InitRequest(&request->message, 0x102);
    request->message.words = 10;
    request->flags = mode;
    request->retryLimit = retryLimit;
    request->replyTime = receiveSize;
    request->peers = receivers;
    request->deadline = deadline;
    request->startTime = timestamp;
    request->length = length;
    request->header = header;
    request->data = data;
    return ExchangeRequest(&request->message, 1);
}

struct DriverReply *ConfigureRadioDriver(u16 *work)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0x200);
    request->words = 72;
    return ExchangeRequest(request, 1);
}

struct DriverReply *SetRadioPeerLifetime(u16 *work, u16 peer, u16 lifetime, u16 factor)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0x211);
    request->words = 3;
    request->data[0] = peer;
    request->data[1] = lifetime;
    request->data[2] = factor;
    return ExchangeRequest(request, 1);
}

struct DriverReply *SetRadioPeerLimit(u16 *work, u16 value)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0x212);
    request->words = 1;
    request->data[0] = value;
    return ExchangeRequest(request, 1);
}

struct DriverReply *SetRadioBeaconReporting(u16 *work, u16 value)
{
    struct DriverMessage *request = (struct DriverMessage *)work;

    InitRequest(request, 0x215);
    request->words = 1;
    request->data[0] = value;
    return ExchangeRequest(request, 1);
}
