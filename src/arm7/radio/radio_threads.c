#include "radio_service.h"
#include "radio_startup.h"

struct WirelessService RadioService;
extern struct Thread RadioReplyThread;
extern struct Thread RadioCommandThread;

void RadioInitQueue(struct MessageQueue *queue, void **messages, int capacity);
void RadioInitMutex(struct Mutex *mutex);
void RadioInitPxi(void);
void RadioSetPxiCallback(u32 tag, void (*callback)(u32, u32, int));
void RunRadioCommands(void *arg);
void RunRadioReplies(void *arg);

void StartRadioThreads(struct RadioDriverConfig *config, struct RadioOptions *options)
{
    int i;

    RadioService.dma = options->dma;
    RadioService.arena = config->allocator.source.system.arena;
    RadioService.heap = config->allocator.source.system.heap;
    RadioService.state = 0;

    RadioInitQueue(&RadioService.requests, RadioService.requestBuffer, 2);
    RadioInitQueue(&RadioService.replies, RadioService.replyBuffer, 4);
    RadioInitQueue(&RadioService.confirmations, RadioService.confirmationBuffer, 4);
    RadioInitQueue(&RadioService.commands, RadioService.commandBuffer, 32);
    config->requests = &RadioService.requests;
    config->replies = &RadioService.replies;

    RadioInitMutex(&RadioService.replyMutex);
    RadioCreateThread(&RadioReplyThread, RunRadioReplies, 0,
                      RadioService.replyStack + sizeof(RadioService.replyStack),
                      sizeof(RadioService.replyStack), options->replyPriority);
    RadioWakeThread(&RadioReplyThread);
    RadioCreateThread(&RadioCommandThread, RunRadioCommands, 0,
                      RadioService.commandStack + sizeof(RadioService.commandStack),
                      sizeof(RadioService.commandStack), options->commandPriority);
    RadioWakeThread(&RadioCommandThread);

    for (i = 0; i < 16; i++)
        RadioService.signalHistory[i] = 0;
    RadioService.signalIndex = 0;

    RadioInitPxi();
    RadioSetPxiCallback(10, QueueRadioCommand);
    config->dmaChannel = 2;
    InitRadioDriver(config);
}

struct WirelessService *GetWirelessService(void)
{
    return &RadioService;
}
