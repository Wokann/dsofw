#include "wl_service_calls.h"
#include "radio_service.h"

static inline u16 SwapAddressWord(u16 word)
{
    return (word >> 8) | ((word & 0xff) << 8);
}

void QueueRadioCommand(u32 tag, u32 word, int error)
{
    struct RadioPacket *packet = (struct RadioPacket *)word;
    struct RadioReply *reply;

    if (error)
        return;
    /* Only an initialized service can report a full queue. / 初始化后才有空间回复队列已满。 */
    if (!RadioSendMessage(&RadioService.commands, packet, 0) && RadioService.state) {
        reply = BeginRadioReply();
        reply->command = packet->command;
        reply->result = 8;
        reply->operation = 0;
        reply->error = 0;
        SendRadioReply(reply);
    }
}

void SwapRadioAddress(u16 *dst, const u16 *src)
{
    int i;

    for (i = 0; i < 3; i++) {
        *dst = SwapAddressWord(*src);
        dst++;
        src++;
    }
}

int MatchesLocalAddress(const u16 *address)
{
    struct RadioStatus *status = RadioService.state->status;

    if (address[0] == SwapAddressWord(status->localAddress[0])
        && address[1] == SwapAddressWord(status->localAddress[1])
        && address[2] == SwapAddressWord(status->localAddress[2]))
        return 1;
    return 0;
}

void BuildRadioGameInfo(void *buffer, const struct RadioConfig *config)
{
    struct ScanGameInfo *info = buffer;

    info->groupLow = config->groupLow;
    info->groupHigh = config->groupHigh;
    info->session = config->sequence;
    info->flags = (config->entry ? 1 : 0) | (config->field10 ? 2 : 0)
                | (config->field12 ? 4 : 0) | (config->field14 ? 8 : 0);
    info->size = config->gameInfoSize;
    /* Leave the halfword at offset 2 untouched. / 偏移 2 的半字保留原值。 */
    info->version = 1;
    info->parentSize = config->parentSize;
    info->childSize = config->childSize;
    if (info->size)
        CopyRadioPayload(RadioService.dma, config->gameInfo, info + 1,
                         (info->size + 1) & ~1);
}
