#include "touch_service.h"

static inline void PublishTouchSample(const union TouchPacket *packet)
{
    *(volatile u16 *)0x027fffaa = packet->half[0];
    *(volatile u16 *)0x027fffac = packet->half[1];
}

void ExecuteTouchTask(struct SpiTask *task)
{
    union TouchPacket packet;
    u32 mask;
    int i;

    switch (task->command) {
    case TOUCH_AUTO:
        if (TouchService.mode != TOUCH_RUNNING)
            return;
        /* Fall through. / 有效的自动采样沿用单次采样流程。 */
    case TOUCH_SAMPLE:
        mask = Arm7DisableIrq();
        if (!SpiAvailable(TOUCH_DEVICE)) {
            Arm7RestoreIrq(mask);
            ReplySpi(task->command, BUSY);
            return;
        }
        ClaimSpi(TOUCH_DEVICE);
        Arm7RestoreIrq(mask);
        SampleTouchPanel(&packet, TouchService.tolerance, TouchService.retries);
        PublishTouchSample(&packet);
        if (task->command == TOUCH_SAMPLE)
            ReplySpi(task->command, 0);
        else
            ReplySpi(task->command, task->args[0] & 0xff);
        ReleaseSpi(TOUCH_DEVICE);
        break;
    case TOUCH_START:
        if (TouchService.mode == TOUCH_STARTING) {
            /* Space the alarms evenly across the frame, wrapping at line 263.
             * 在一帧内均分采样时刻，扫描线到 263 时回绕。 */
            for (i = 0; i < task->args[0]; i++) {
                TouchService.lines[i] = (task->args[1] +
                    i * FRAME_LINES / task->args[0]) % FRAME_LINES;
                Arm7SetPeriodicScanlineAlarm(&TouchService.alarms[i], TouchService.lines[i],
                                             0, QueueTouchSample, (void *)i);
            }
            ReplySpi(task->command, 0);
            TouchService.mode = TOUCH_RUNNING;
        } else {
            ReplySpi(task->command, BAD_STATE);
        }
        break;
    case TOUCH_STOP:
        if (TouchService.mode == TOUCH_STOPPING) {
            Arm7CancelScanlineTag(TOUCH_ALARM_TAG);
            ReplySpi(task->command, 0);
            TouchService.mode = TOUCH_IDLE;
        } else {
            ReplySpi(task->command, BAD_STATE);
        }
        break;
    }
}

void QueueTouchSample(void *arg)
{
    if (!QueueSpiTask(TOUCH_DEVICE, TOUCH_AUTO, 1, (u32)arg)) {
        union TouchPacket packet;

        /* On overflow, only the two invalid flags are meaningful.
         * 队列已满时，只有两轴无效标志有意义。 */
        packet.bits.invalid = INVALID_BOTH;
        PublishTouchSample(&packet);
        ReplySpi(TOUCH_AUTO, (u32)arg & 0xff);
    }
}

void SetTouchFilter(u16 retries, u16 tolerance)
{
    if (!retries) {
        ReplySpi(TOUCH_FILTER, BAD_ARGUMENT);
        return;
    }
    if (!tolerance) {
        ReplySpi(TOUCH_FILTER, BAD_ARGUMENT);
        return;
    }
    TouchService.retries = retries;
    TouchService.tolerance = tolerance;
    ReplySpi(TOUCH_FILTER, 0);
}
