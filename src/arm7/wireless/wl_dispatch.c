#include "wl_device.h"
#include "wl_command.h"

static inline void ClearPending(struct WlCommandState *state, u16 mask)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    state->pending &= ~mask;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    state->pending = state->pending & ~mask;
#endif
}

void DispatchWlCommand(void)
{
    /* V3 retains the command state across callbacks. / V3 在回调前后沿用同一命令状态指针。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define COMMAND (&WL_DEVICE->command)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlCommandState *state = &WL_DEVICE->command;
#define COMMAND state
#endif
    struct DriverMessage *request;
    struct DriverReply *reply;
    const struct WlCommand *group;
    u16 index, limit;
    u16 error = 0;
    u16 mask = 0;

    if (COMMAND->pending)
        return;
    COMMAND->current = WL_DEVICE->buffers.requests.first;
    request = COMMAND->current;
    if (request == NO_MESSAGE)
        return;
    reply = (struct DriverReply *)((u8 *)request
                              + ((volatile struct DriverMessage *)request)->words * 2
                              + sizeof(*request));
    do {
        if (WL_DEVICE->settings.initErrors) {
            reply->words = 1;
            reply->result = 6;
        } else if (request->operation != reply->operation) {
            reply->result = 13;
        } else {
            switch (request->operation & 0xff00) {
            case 0:
                mask = 1;
                group = WlCommands0000;
                index = request->operation & 0xff;
                limit = 11;
                if (COMMAND->pending & 1)
                    error = 2;
                else if ((u32)WL_DEVICE->link.state < WL_READY)
                    error = 1;
                break;
            case 0x100:
                mask = 2;
                group = WlCommands0100;
                index = request->operation & 0xff;
                limit = 5;
                if (WL_DEVICE->link.state != WL_ACTIVE)
                    error = 1;
                break;
            case 0x200:
                index = request->operation & 0xff;
                if (index < 0x40) {
                    if ((u32)WL_DEVICE->link.state < WL_IDLE)
                        error = 1;
                    mask = 4;
                    group = WlCommands0200;
                    limit = 22;
                } else if (index < 0x80) {
                    if (WL_DEVICE->link.state != WL_ACTIVE)
                        error = 1;
                    mask = 8;
                    group = WlCommands0240;
                    index -= 0x40;
                    limit = 6;
                } else if (index < 0xc0) {
                    if ((u32)WL_DEVICE->link.state < WL_IDLE)
                        error = 1;
                    mask = 16;
                    group = WlCommands0280;
                    index -= 0x80;
                    limit = 22;
                } else {
                    index = 1;
                    limit = 0;
                }
                break;
            case 0x300:
                mask = 64;
                group = WlCommands0300;
                index = request->operation & 0xff;
                limit = 10;
                break;
            default:
                index = 1;
                limit = 0;
                break;
            }
            /* V1 includes the end index. / V1 的上界也参与查表。 */
            if (index > limit)
                error = 3;
            else if (request->words < group[index].requestWords || reply->words < group[index].replyWords)
                error = 4;

            if (error) {
                reply->words = 1;
                reply->result = error;
            } else {
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                COMMAND->pending |= mask;
                reply->result = RadioCallViaR2((u32)request, (u32)reply, (RadioCallbackEntry)group[index].handler);
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                COMMAND->pending = COMMAND->pending | mask;
                reply->result = group[index].handler(request, reply);
            #endif

                /* 0x80 leaves the command pending. / 0x80 保持命令挂起。 */
                if (reply->result == 0x80)
                    return;
                if (reply->result == 0x81) {
                    ClearPending(COMMAND, mask);
                    break;
                }
            }
        }
        ClearPending(COMMAND, mask);
        SendWlReply(&WL_DEVICE->buffers.requests, COMMAND->current);
    } while (0);
    if (WL_DEVICE->buffers.requests.count)
        ScheduleWlTask(2, WL_DISPATCH);
#undef COMMAND
}

void SendWlReply(struct WlQueue *queue, struct DriverMessage *message);
