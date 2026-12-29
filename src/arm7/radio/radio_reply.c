#include "radio_service.h"
#include "arm7_thread.h"
#include "pxi_fifo.h"
#include "system_work.h"

void Arm7SwiWaitByLoop(u32 count);

enum { RADIO_PXI_TAG = 10, REPLY_PENDING = 1, REPLY_WAIT = 256 };

/* Release the mutex once PXI accepts the reply. ARM9 clears the pending bit.
 * PXI 接收回复后释放互斥锁，占用标志由 ARM9 清除。 */
void PostRadioReply(void *reply)
{
    while (Arm7SendPxiWord(RADIO_PXI_TAG, (u32)reply, 0) < 0)
        Arm7SwiWaitByLoop(REPLY_WAIT);
    Arm7UnlockMutex(&RadioService.replyMutex);
}

/* Wait for the previous reply without claiming the buffer.
 * 等待上一次回复处理完毕，不占用缓冲区。 */
void WaitRadioReplyAck(void)
{
    Arm7LockMutex(&RadioService.replyMutex);
    while (SYSTEM_WORK->wirelessCallbackControl & REPLY_PENDING)
        Arm7SwiWaitByLoop(REPLY_WAIT);
    Arm7UnlockMutex(&RadioService.replyMutex);
}

/* Hold the lock across the caller's writes until PostRadioReply.
 * 调用方填写回复时保持加锁，直到 PostRadioReply 发送成功。 */
void *AcquireRadioReply(void)
{
    u16 control;

    Arm7LockMutex(&RadioService.replyMutex);
    while ((control = SYSTEM_WORK->wirelessCallbackControl) & REPLY_PENDING)
        Arm7SwiWaitByLoop(REPLY_WAIT);
    SYSTEM_WORK->wirelessCallbackControl = control | REPLY_PENDING;
    return RadioService.state->response;
}
