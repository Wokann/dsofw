#include "arm9/cache.h"
#include "timer_alarm.h"
#include "timer.h"
#include "room_network.h"

enum { STOP_NONE, STOP_RESET, STOP_RELEASE, STOP_SUSPEND };
enum { RADIO_BUSY = 4, STOP_RETRY_LIMIT = 16 };

ROOM_STATE u16 RoomDma __attribute__((aligned(4)));
ROOM_STATE volatile int RoomNetworkState;
ROOM_STATE struct RadioWork *RoomWork;
ROOM_STATE volatile int RoomStopRetries;
ROOM_STATE void (*RoomFree)(void *);
ROOM_STATE volatile int RoomStopTarget;
ROOM_STATE int RoomStopRequest;
ROOM_STATE void *(*RoomAlloc)(int, int);
ROOM_STATE int RoomStopping;

static void OnRoomStopped(void *arg);
static void OnRoomEnded(void *arg);
static void OnRoomStarted(void *arg);
static int StartRoomRadio(void);
static int StopRoomRadio(void);
#define ReadRoomState() RoomNetworkState
#define SetRoomStateIfHealthy(state) (RoomNetworkState = (state))
#define BeginRoomStop() StopRoomRadio()
static void ResetRoomRadio(void);
static void FreeRoomWireless(void);
static void SuspendRoomRadio(void);
static void ShutdownRoomRadio(void);

int InitRoomWireless(int dma, void *(*alloc)(int, int), void (*release)(void *))
{
    InitTick();
    InitAlarms();
    RoomStopRetries = 0;
    if (!ReadRoomState()) {
        RoomDma = dma;
        RoomAlloc = alloc;
        RoomFree = release;
        RoomStopTarget = ROOM_READY;
        RoomWork = alloc(0x1300, 32);
        if (StartRoomRadio()) {
            InitRoomScan(4, 8);
            InitRoomConnection();
            return 1;
        }
        FreeRoomWireless();
    }
    return 0;
}

void RequestRoomReset(void)
{
    RoomStopTarget = ROOM_READY;
    if (ReadRoomState() == ROOM_READY || (ReadRoomState() >= ROOM_ERROR && ReadRoomState() != ROOM_FAILED))
        ResetRoomRadio();
    else if (ReadRoomState() != ROOM_OFF && ReadRoomState() < ROOM_ERROR)
        RoomStopRequest = STOP_RESET;
}

void WaitForRoomDisconnect(void)
{
    if (ReadRoomState() != ROOM_SUSPENDED) {
        DisconnectRoom();
        WaitForRoomReady(1);
        if (ReadRoomState()) {
            SuspendRoomRadio();
            while (ReadRoomState() != ROOM_SUSPENDED) {
            }
        }
    }
}

void ResumeRoomWireless(void)
{
    RoomStopTarget = ROOM_READY;
    StartRoomRadio();
    WaitForRoomReady(0);
}

int ServiceRoomStop(void)
{
    int handled = 0;

    if (RoomStopping)
        return 1;
    switch (RoomStopRequest) {
    case STOP_RESET:
        ResetRoomRadio();
        handled = 1;
        break;
    case STOP_RELEASE:
        ShutdownRoomRadio();
        handled = 1;
        break;
    case STOP_SUSPEND:
        SuspendRoomRadio();
        handled = 1;
        break;
    }
    if (handled)
        RoomStopping = 1;
    return handled;
}

static void ShutdownRoomRadio(void)
{
    if (ReadRoomState()) {
        RoomStopTarget = ROOM_OFF;
        BeginRoomStop();
    }
}

static void SuspendRoomRadio(void)
{
    if (ReadRoomState()) {
        RoomStopTarget = ROOM_SUSPENDED;
        BeginRoomStop();
    }
}

static void FreeRoomWireless(void)
{
    RoomFree(RoomWork);
    FreeRoomConnection();
    FreeRoomScan();
    RoomAlloc = 0;
    RoomFree = 0;
}

static void ResetRoomRadio(void)
{
    if (ReadRoomState())
        BeginRoomStop();
}

void WaitForRoomReady(int allowOff)
{
    u64 start = GetTick();

    while (ReadRoomState() != ROOM_READY && (!allowOff || ReadRoomState() != ROOM_OFF)) {
        if (ReadRoomState() == ROOM_FAILED)
            break;
        if (!allowOff && ReadRoomState() == ROOM_OFF) {
            SetRoomStateIfHealthy(ROOM_FAILED);
            return;
        }
        /* Convert ticks to milliseconds before testing the two-second timeout.
         * 先把计时器读数换算为毫秒，超过两秒才请求重置。 */
        if (((GetTick() - start) << 6) / 33514 > 2000 || ReadRoomState() >= ROOM_ERROR) {
            RequestRoomReset();
            SetRoomStateIfHealthy(ROOM_RESETTING);
            start = GetTick();
        }
    }
}

int GetRoomNetworkState(void)
{
    return RoomNetworkState;
}

struct RadioStatus *GetRoomRadioStatus(void)
{
    return RoomWork->status;
}

const struct ChatAddress *GetStationAddress(void)
{
    if (RoomNetworkState == ROOM_OFF)
        return 0;
    return (const struct ChatAddress *)GetRoomRadioStatus()->localAddress;
}

int GetChatSignalLevel(void)
{
    if (!RoomNetworkState || RoomNetworkState >= ROOM_ERROR)
        return 5;
    if ((unsigned)(RoomNetworkState - ROOM_CLIENT) <= ROOM_HOST - ROOM_CLIENT) {
        switch (GetConnectionSignal()) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        default: return 5;
        }
    }
    return 4;
}

int GetRoomIconLevel(const struct RoomInfo *room)
{
    if (room) {
        switch (room->signal) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        }
    }
    return 5;
}

int GetRoomPlayerCount(const struct RoomInfo *room)
{
    if (room) {
        struct RoomAdvert advert;

        MI_CpuCopy8(&room->scan.beacon, &advert, sizeof(advert));
        return advert.players;
    }
    return 0;
}

static int StartRoomRadio(void)
{
    int result;

    do {
        result = InitRadio(RoomWork, OnRoomStarted, RoomDma);
    } while (result == RADIO_BUSY);
    if (result != RADIO_PENDING) {
        SetRoomStateIfHealthy(ROOM_OFF);
        return 0;
    }
    return 1;
}

static void OnRoomStarted(void *arg)
{
    struct RadioPacket *reply = arg;

    if (!reply->result) {
        SetRoomStateIfHealthy(ROOM_READY);
    } else
        SetRoomStateIfHealthy(ROOM_OFF);
}

static int EndRoomRadio(void)
{
    if (EndRadio(OnRoomEnded) != RADIO_PENDING) {
        SetRoomStateIfHealthy(ROOM_ERROR);
        return 0;
    }
    return 1;
}

static void OnRoomEnded(void *arg)
{
    struct RadioPacket *reply = arg;

    /* Suspend keeps the buffers for the next start. / 挂起时保留缓冲区供恢复使用。 */
    if (!reply->result) {
        if (RoomStopTarget == ROOM_OFF) {
            FreeRoomWireless();
            SetRoomStateIfHealthy(ROOM_OFF);
        } else if (RoomStopTarget == ROOM_SUSPENDED) {
            SetRoomStateIfHealthy(ROOM_SUSPENDED);
        }
    } else {
        SetRoomStateIfHealthy(ROOM_ERROR);
    }
}

static int StopRoomRadio(void)
{
    if (StopRadio(OnRoomStopped) != RADIO_PENDING) {
        SetRoomStateIfHealthy(ROOM_ERROR);
        return 0;
    }
    return 1;
}

static void OnRoomStopped(void *arg)
{
    struct RadioPacket *reply = arg;

    RoomStopRequest = STOP_NONE;

    if (!reply->result) {
        RoomStopRetries = 0;
        RoomStopping = 0;

        SetRoomStateIfHealthy(ROOM_READY);
        if (RoomStopTarget == ROOM_OFF || RoomStopTarget == ROOM_SUSPENDED)
            EndRoomRadio();
    } else {
        RoomStopRetries++;
        if (RoomStopRetries > STOP_RETRY_LIMIT)
            SetRoomStateIfHealthy(ROOM_FAILED);
        else
            BeginRoomStop();
    }
}
