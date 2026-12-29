#include "wl_service_calls.h"
#include "wl_alarm.h"
#include "wl_registers.h"

#define WL_POWER_FORCE (*(volatile u16 *)0x04808040)
#define WL_RF_PINS (*(volatile u16 *)0x0480819c)

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ScheduleWlTaskVeneer ScheduleWlTask
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void ScheduleWlTaskVeneer(int priority, u16 task);
#endif

int SetWlClearChannelAssessment(u16 mode, u16 threshold);
int SetWlChannel(unsigned channel, int change);
void StartWlActivity(void);
void StopWlActivity(void);
int SetWlPowerForce(u16 value);
void FinishWlManagement(void);
u8 ReadWlByte(const u8 *address);
unsigned DivideWlSamples(unsigned busy, unsigned total);
int ReportWlBeaconLoss(const u16 *address);

static void OnWlMeasureTimeout(void *arg);

void RunWlMeasure(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define MEASURE_LINK (WL_DEVICE->link)
    #define MEASURE_WORK (WL_DEVICE->management.measure)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define MEASURE_LINK (*link)
#define MEASURE_WORK (*work)
#endif
    struct WlMeasureWork *work = &WL_DEVICE->management.measure;
    unsigned channel, fraction, i;

    switch (work->state) {
    case WL_MEASURE_START:
        work->channelIndex = 0;
        work->baseband13 = ReadWlBaseband(0x13);
        work->baseband35 = ReadWlBaseband(0x35);
        SetWlClearChannelAssessment(work->request->mode, work->request->threshold);
        MEASURE_LINK.mode = 4;
        work->result = 0;
        /* fall through */
    case WL_MEASURE_NEXT:
        MEASURE_WORK.samples = 0;
        MEASURE_WORK.busy = 0;
        channel = ReadWlByte(&work->request->channels[work->channelIndex]);
        if (!channel || work->channelIndex >= 16) {
            work->state = WL_MEASURE_FINISH;
            break;
        }
        if (CheckWlConfig(0)) {
            work->result = 14;
            MEASURE_WORK.state = WL_MEASURE_FINISH;
            break;
        }
        if (work->state == WL_MEASURE_START) {
            SetWlChannel((u16)channel, 0);
            StartWlActivity();
            work->powerForce = WL_POWER_FORCE;
            SetWlPowerForce(0x8000);
        } else {
            SetWlChannel((u16)channel, 0);
        }
        work->state = WL_MEASURE_SAMPLE;
        SetWlTimeoutMs(work->request->duration, OnWlMeasureTimeout);
        /* fall through */
    case WL_MEASURE_SAMPLE:
        /* Accumulate 100 per busy sample for the percentage calculation.
         * 每次采到忙状态累加 100，供下一个阶段计算百分比。 */
        work->samples++;
        if (WL_RF_PINS & 1)
            work->busy += 100;
        break;
    case WL_MEASURE_REPORT:
        channel = ReadWlByte(&work->request->channels[work->channelIndex]);

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (work->samples) {
            if (work->busy) {
                fraction = DivideWlSamples(work->busy, work->samples) + 1;
                if (fraction > 100)
                    fraction = 100;
            } else {
                fraction = 0;
            }
            /* Low byte is the channel. The high byte holds the capped busy estimate.
             * 低字节为信道号，高字节为上限 100 的忙碌度估值。 */
            work->reply->channels[work->channelIndex] = channel | (fraction << 8);
        } else {
            work->reply->channels[work->channelIndex] = channel;
        }
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        fraction = 0;
        if (work->samples && work->busy) {
            fraction = DivideWlSamples(work->busy, work->samples) + 1;
            if (fraction > 100)
                fraction = 100;
        }
        work->reply->channels[work->channelIndex] = channel | (fraction << 8);
    #endif

        work->channelIndex++;
        work->state = WL_MEASURE_NEXT;
        break;
    case WL_MEASURE_FINISH:
        StopWlActivity();
        MEASURE_LINK.mode = WL_DEVICE->settings.configuredMode;
        WriteWlBaseband(0x13, work->baseband13);
        WriteWlBaseband(0x35, work->baseband35);
        SetWlPowerForce(work->powerForce);
        work->reply->result = work->result;
        work->state = 0;
        for (i = work->channelIndex; i < 16; i++)
            work->reply->channels[i] = 0;
        FinishWlManagement();
        break;
    }
    if (work->state)
        ScheduleWlTaskVeneer(2, 5);
#undef MEASURE_LINK
#undef MEASURE_WORK
}

static void OnWlMeasureTimeout(void *arg)
{
    (void)arg;
    WL_DEVICE->management.measure.state = WL_MEASURE_REPORT;
    ScheduleWlTask(2, 5);
}

void RunWlBeaconLoss(void)
{
    ReportWlBeaconLoss(WL_DEVICE->link.parentAddress);
}
