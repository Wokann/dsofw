#ifndef CARD_REPLY_H
#define CARD_REPLY_H

#include "types.h"

/* A delayed reply must never complete the next request.
 * 应答携带请求编号，避免迟到的结果被下一次请求采用。 */
static inline u32 CardReply(u32 ticket, u32 status)
{
    return (ticket << 2) | status;
}

#endif
