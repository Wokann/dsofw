#ifndef RADIO_DRIVER_H
#define RADIO_DRIVER_H

#include "radio_service.h"

struct DriverMessage *ExchangeDriverMessage(struct DriverMessage *message);

static inline void InitRequest(struct DriverMessage *request, u16 operation)
{
    request->header.words[0] = 0;
    request->header.words[1] = 0;
    request->header.words[2] = 0;
    request->header.words[3] = 0;
    request->header.words[4] = 0;
    request->header.words[5] = 0;
    request->operation = operation;
}

static inline struct DriverReply *ExchangeRequest(struct DriverMessage *request, u16 words)
{
    /* The reply follows the request payload, measured in halfwords.
     * 回复紧跟请求参数，长度以半字为单位。 */
    struct DriverReply *reply = (struct DriverReply *)((u8 *)request
                                + request->words * sizeof(u16) + sizeof(*request));

    reply->operation = request->operation;

    reply->words = words;
    ExchangeDriverMessage(request);
    return reply;
}

#endif
