#include "wl_service_calls.h"
#include "wl_frame.h"

void StartWlTx(int channel);

int WlCommand103(struct DriverMessage *request, struct DriverReply *reply)
{
    struct WlTxFrame *frame;

    reply->words = 1;
    /* Copy the length unchanged and use the inline payload.
     * 直接沿用请求长度，正文紧随帧头。 */
    request->operation = 0xffff;
    frame = (struct WlTxFrame *)request->data;
    frame->header.peer = 0;
    frame->header.length = frame->header.bodyLength;
    IncrementWlPeerQueue(frame);
    MoveWlMessage(&WL_DEVICE->buffers.requests, &WL_DEVICE->buffers.queues[0], request);
    StartWlTx(0);
    return 0;
}
