#include "wl_service_calls.h"
#include "wl_alarm.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ScheduleWlTaskVeneer ScheduleWlTask
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void ScheduleWlTaskVeneer(int priority, u16 task);
#endif

int WlScanDivide(int value, int divisor);
void ChangeWlState(u16 state);
void StartWlActivity(void);
void StopWlActivity(void);
int SetWlChannel(unsigned channel, int change);
void FinishWlManagement(void);
u8 ReadWlByte(const u8 *address);
struct WlTxFrame *BuildWlProbeRequest(const u16 *address);
struct WlTxFrame *BuildWlAssociationRequest(const u16 *address);
void ResetWlTxSlot(unsigned slot);
void CompleteWlTxSlot(unsigned slot);

static void OnWlScanTimeout(void *arg);

void RunWlScan(void)
{
    struct WlScanWork *scan = &WL_DEVICE->management.scan;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define SCAN_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define SCAN_LINK (*link)
#endif
    unsigned again = 0;
    unsigned channel;
    struct WlTxFrame *probe;

    switch (scan->state) {
    case WL_SCAN_START:
        ChangeWlState(WL_READY);
        SCAN_LINK.mode = 2;
        scan->reply->count = 0;
        scan->reply->knownMask = 0;
        scan->channelIndex = 0;
        scan->field08 = 0;
        /* Active scans send repeated probes. Passive scans wait for beacons.
         * 主动扫描分次发送探测请求，被动扫描等待信标。 */
        if (!scan->request->params.passive) {
            scan->interval = WlScanDivide(scan->request->params.period + 3, 4);
            if (scan->interval < 10)
                scan->interval = 10;
        } else {
            scan->interval = scan->request->params.period;
        }
        scan->reply->result = 0;
        /* Start the first channel immediately. / 初始化后直接进入首个信道。 */
        /* fall through */
    case WL_SCAN_NEXT:
        channel = ReadWlByte(&scan->request->params.channels[scan->channelIndex]);
        if (!channel) {
            scan->state = WL_SCAN_FINISH;
            again = 1;
            break;
        }
        scan->channelIndex++;
        scan->elapsed = 0;
        if (CheckWlConfig(0)) {
            scan->reply->result = 14;
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            WL_DEVICE->management.scan.state = WL_SCAN_FINISH;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            scan->state = WL_SCAN_FINISH;
        #endif
            again = 1;
            break;
        }
        if (scan->state == WL_SCAN_START) {
            SetWlChannel(channel, 0);
            StartWlActivity();
        } else {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            SetWlChannel(channel, 1);
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            SetWlChannel(channel, 0);
        #endif
        }
        scan->state = WL_SCAN_LISTEN;
        /* fall through */
    case WL_SCAN_LISTEN:
    case WL_SCAN_WAIT:
        scan->state = WL_SCAN_WAIT;
        if (!scan->request->params.passive) {
            probe = BuildWlProbeRequest(scan->request->params.bssid);
            if (!probe) {
                scan->reply->result = 8;
                scan->state = WL_SCAN_FINISH;
                again = 1;
                break;
            }
            QueueWlManagementFrame(probe);
        }
        SetWlTimeoutMs(scan->interval, OnWlScanTimeout);
        break;
    case WL_SCAN_FINISH:
        scan->state = 0;
        StopWlActivity();
        SCAN_LINK.mode = WL_DEVICE->settings.configuredMode;
        FinishWlManagement();
        break;
    }
    if (again)
        ScheduleWlTaskVeneer(2, 0);
#undef SCAN_LINK
}

static void OnWlScanTimeout(void *arg)
{
    struct WlScanWork *scan = &WL_DEVICE->management.scan;

    (void)arg;
    scan->elapsed += scan->interval;
    if (scan->elapsed >= scan->request->params.period) {
        if (scan->channelIndex < 16)
            scan->state = WL_SCAN_NEXT;
        else
            scan->state = WL_SCAN_FINISH;
    }
    ScheduleWlTask(2, 0);
}

static void OnWlJoinTimeout(void *arg);

void RunWlJoin(void)
{
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;

    switch (work->state) {
    case 0x20:
        StartWlActivity();
        work->result = 0;
        work->status = 0;
        work->state = 0x21;
        SetWlTimeoutMs(work->request->data[0], OnWlJoinTimeout);
        break;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case 0x21:
        break;
#endif
    case 0x25:
        work->reply->result = work->result;
        work->reply->data[0] = work->status;
        if (work->result)
            StopWlActivity();
        work->state = 0;
        FinishWlManagement();
        break;
    }
}

static void OnWlJoinTimeout(void *arg)
{
    (void)arg;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->management.mlme.result = 7;
    WL_DEVICE->management.mlme.state = 0x25;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;
    work->result = 7;
    work->state = 0x25;
#endif

    ScheduleWlTask(2, 1);
}

static void OnWlAuthenticationTimeout(void *arg);

void RunWlAuthentication(void)
{
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;
    struct WlTxFrame *frame;

    switch (work->state) {
    case WL_AUTH_START:
        frame = BuildWlAuthentication(work->request->data, 0);
        if (!frame) {
            work->reply->result = 8;
            work->state = WL_AUTH_FINISH;
            ScheduleWlTaskVeneer(2, 2);
            break;
        }
        frame->body.auth.algorithm = work->request->data[3];
        frame->body.auth.sequence = 1;
        frame->body.auth.status = 0;
        work->state = WL_AUTH_WAIT_SECOND;
        QueueWlManagementFrame(frame);
        SetWlTimeoutMs(work->request->data[4], OnWlAuthenticationTimeout);
        break;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case WL_AUTH_WAIT_SECOND:
        break;
#endif
    case WL_AUTH_FINISH:
        ResetWlTxSlot(1);
        CompleteWlTxSlot(1);
        CancelWlTxQueue(1, 0);
        work->state = 0;
        FinishWlManagement();
        break;
    }
}

static void OnWlAuthenticationTimeout(void *arg)
{
    (void)arg;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->management.mlme.reply->result = 7;
    WL_DEVICE->management.mlme.state = WL_AUTH_FINISH;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;
    work->reply->result = 7;
    work->state = WL_AUTH_FINISH;
#endif

    ScheduleWlTask(2, 2);
}

static void OnWlAssociationTimeout(void *arg);

void RunWlAssociation(void)
{
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;
    struct WlTxFrame *frame;

    switch (work->state) {
    case 0x50:
        frame = BuildWlAssociationRequest(work->request->data);
        if (!frame) {
            work->reply->result = 8;
            work->state = 0x53;
            ScheduleWlTaskVeneer(2, 3);
            break;
        }
        work->state = 0x51;
        QueueWlManagementFrame(frame);
        SetWlTimeoutMs(work->request->data[4], OnWlAssociationTimeout);
        break;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    case 0x51:
        break;
#endif
    case 0x53:
        ResetWlTxSlot(1);
        CompleteWlTxSlot(1);
        CancelWlTxQueue(1, 0);
        work->state = 0;
        FinishWlManagement();
        break;
    }
}

static void OnWlAssociationTimeout(void *arg)
{
    (void)arg;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    WL_DEVICE->management.mlme.reply->result = 7;
    WL_DEVICE->management.mlme.state = 0x53;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlMlmeWork *work = &WL_DEVICE->management.mlme;
    work->reply->result = 7;
    work->state = 0x53;
#endif

    ScheduleWlTask(2, 3);
}

void WlEmptyTask(void)
{
}
