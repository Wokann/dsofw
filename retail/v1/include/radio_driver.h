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
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct DriverReply *reply = (struct DriverReply *)((u8 *)request
                                + request->words * sizeof(u16) + sizeof(*request));

    reply->operation = request->operation;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { HEADER_WORDS = sizeof(*request) / sizeof(u16) };
    u16 *base = (u16 *)request + request->words;
    struct DriverReply *reply = (struct DriverReply *)(base + HEADER_WORDS);

    base[HEADER_WORDS] = request->operation;
#endif

    reply->words = words;
    ExchangeDriverMessage(request);
    return reply;
}

#endif
