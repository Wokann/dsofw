#include "nitro/mi.h"
#include "arm9/cache.h"
#include "room_network.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
typedef int ScanResult;
typedef void JoinResult;
#define PEER_WAIT_MS 800
#define CanSelectChannel() ((unsigned)RoomNetworkState <= ROOM_READY)
#define ScanRoomState() RoomNetworkState
#define SetRoomStateIfHealthy(state) (RoomNetworkState = (state))
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
typedef void ScanResult;
typedef int JoinResult;
#define PEER_WAIT_MS 500
#define CanSelectChannel() (GetRoomNetworkState() == ROOM_OFF || GetRoomNetworkState() == ROOM_READY)
#define ScanRoomState GetRoomNetworkState
#endif

enum { ROOM_SLOTS = 8, SCAN_EMPTY = 4, SCAN_FOUND = 5 };

ROOM_STATE u8 RoomCount __attribute__((aligned(4)));
ROOM_STATE u8 ScannedRoom __attribute__((aligned(4)));
ROOM_STATE u8 RoomCapacity __attribute__((aligned(4)));
ROOM_STATE u16 ScanChannel __attribute__((aligned(4)));
ROOM_STATE int ConnectAfterScan;
ROOM_STATE int JoinWhenDone;
ROOM_STATE volatile int FinishScan;
ROOM_STATE RoomFilter FilterRoom;
ROOM_STATE struct ScanParameters *RoomScanParams;
ROOM_STATE int WaitingForPeers;
ROOM_STATE struct ScanDescriptor *RoomScanResult;
ROOM_STATE int HostIfEmpty;
ROOM_STATE struct RoomTable *RoomTables;
ROOM_STATE int FirstScan;
ROOM_STATE int ScanTimeout;
ROOM_STATE struct TimerAlarm ScanAlarm;
ROOM_STATE struct TimerAlarm PeerWaitAlarm;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    const struct RadioConfig RoomDefaults = {
        0, 0, 0, 0, 0,
        1, 15, 0, 0, 0, 200,
        { 0 }, 8, 192, 192, { 0 }
    };
#endif

static void OnScanEnded(void *arg);
static ScanResult EndRoomScan(void);
static void OnRoomScan(void *arg);
static ScanResult StartRoomScan(void);
static int AcceptRoom(struct ScanResponse *response, const struct RoomAdvert *advert);
static JoinResult JoinScannedRoom(void);
static void SelectScannedRoom(void);
static void OnPeerWait(void *arg);
static void ReadRoomAdvert(struct ScanResponse *response);
static void PrepareRoomScan(void);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    static int FinishRoomScan(void);
#endif
static int AdvanceRoomScan(void);
static void OnScanTimeout(void *arg);
static void SetScanChannel(u16 channel);

void InitRoomScan(int rooms, int capacity)
{
    u8 i;

    RoomCapacity = capacity;
    RoomCount = rooms;
    ScanChannel = 8;
    ScannedRoom = 0;
    if (RoomAlloc) {
        RoomScanParams = RoomAlloc(sizeof(*RoomScanParams), 32);
        RoomScanResult = RoomAlloc(sizeof(*RoomScanResult), 32);
        RoomTables = RoomAlloc(RoomCount * sizeof(*RoomTables), 4);
        for (i = 0; i < RoomCount; i++)
            InitRoomTable(&RoomTables[i], i, RoomCapacity);
        CreateAlarm(&PeerWaitAlarm);
        CreateAlarm(&ScanAlarm);
    }
}

void FreeRoomScan(void)
{
    u8 i;

    if (RoomFree) {
        for (i = 0; i < RoomCount; i++)
            FreeRoomTable(&RoomTables[i]);
        RoomFree(RoomTables);
        RoomFree(RoomScanParams);
        RoomFree(RoomScanResult);
    }
    FilterRoom = 0;
    ConnectAfterScan = 0;
    WaitingForPeers = 0;
    CancelAlarm(&PeerWaitAlarm);
    HostIfEmpty = 0;
    FirstScan = 0;
    CancelAlarm(&ScanAlarm);
}

void SetRoomFilter(RoomFilter filter)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    FilterRoom = filter;
    Arm9RestoreIrqMask(mask);
}

static void SetScanChannel(u16 channel)
{
    if (CanSelectChannel())
        ScanChannel = channel;
}

void SelectRoomChannel(int room)
{
    int channel;
    u16 mask;

    if (CanSelectChannel()) {
        mask = GetAllowedChannels();
        if (mask) {
            int i = 0;

            ScannedRoom = room;
            /* Room D skips the fourth allowed channel. / 房间 D 跳过第 4 个可用信道。 */
            if (room >= 3)
                room++;
            do {
                for (;;) {
                    if (mask & (1 << i)) {
                        channel = i + 1;
                        break;
                    }
                    i = (i + 1) & 15;
                }
                i = channel & 15;
            } while (--room >= 0);
            SetScanChannel(channel);
            SetHostChannel(channel);
        } else {
            SetRoomStateIfHealthy(ROOM_FAILED);
        }
    }
}

int GetScannedRoom(void)
{
    return ScannedRoom;
}

int RequestRoomScan(int index, int connect, int host, int timeout)
{
    WaitForRoomReady(0);
    if (ScanRoomState() == ROOM_READY) {
        SelectRoomChannel(index);
        SetRoomStateIfHealthy(ROOM_SCANNING);
        if (connect) {
            ClearRoomTable(&RoomTables[ScannedRoom]);
        } else {
            SetRoomExpiry(&RoomTables[ScannedRoom], 500);
            SetRoomFilter(0);
        }
        FinishScan = 0;
        ConnectAfterScan = connect;
        WaitingForPeers = 0;
        CancelAlarm(&PeerWaitAlarm);
        JoinWhenDone = 0;
        HostIfEmpty = host;
        FirstScan = 1;
        ScanTimeout = timeout;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
        return StartRoomScan();
    }
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        StartRoomScan();
    }
    /* V3 reports failures through the room state. / V3 通过房间状态报告错误。 */
    return 1;
#endif
}

static void OnScanTimeout(void *arg)
{
    /* A pending host selection takes precedence over the scan timeout.
     * 正在等待其他主机时，由选房定时器结束扫描。 */
    if (!WaitingForPeers)
        FinishRoomScan();
}

static int AdvanceRoomScan(void)
{
    if (!FinishScan) {
#if FW_REGION == INTL && FW_INTL_VERSION < 3
        return StartRoomScan();
    }
    if (FinishScan == 1) {
        CancelRoomExpiry(&RoomTables[ScannedRoom]);
        return EndRoomScan();
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        StartRoomScan();
        return 1;
    }
    if (FinishScan == 1) {
        CancelRoomExpiry(&RoomTables[ScannedRoom]);
        EndRoomScan();
        return 1;
#endif
    }
    return 0;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static
#endif
int FinishRoomScan(void)
{
    FinishScan = 1;
    CancelAlarm(&ScanAlarm);
    return 1;
}

static void PrepareRoomScan(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION == 2
    /* ARM7 now writes only the returned halfwords. Clear the rest before scanning.
     * ARM7 只写回应答中的半字，扫描前先清空整个接收区。 */
    MI_CpuFill8(RoomScanResult, 0, sizeof(*RoomScanResult));
    CleanDataCacheRange(RoomScanResult, sizeof(*RoomScanResult));
#endif
    RoomScanParams->result = RoomScanResult;
    RoomScanParams->channel = ScanChannel;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    RoomScanParams->period = 30;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    RoomScanParams->period = 20;
#endif
    RoomScanParams->bssid[0] = 0xffff;
    RoomScanParams->bssid[1] = 0xffff;
    RoomScanParams->bssid[2] = 0xffff;
}

static void ReadRoomAdvert(struct ScanResponse *response)
{
    struct RoomAdvert data;
    struct RoomAdvert *advert = &data;

    InvalidateDataCacheRange(RoomScanResult, sizeof(*RoomScanResult));
#if (FW_REGION == INTL && FW_INTL_VERSION >= 2) || FW_REGION == IQUE || FW_REGION == KOR
    if (RoomScanResult->header.gameInfoSize)
#endif
    {
        MI_CpuCopy8(&RoomScanResult->beacon, advert, sizeof(*advert));
        CleanDataCacheRange(advert, sizeof(*advert));
        if (AcceptRoom(response, advert)) {
            UpdateRoomRecord(&RoomTables[ScannedRoom], 4000, response->bssid, advert->marker,
                             response->signal, RoomScanResult);
            if (ConnectAfterScan) {
                if (advert->marker == ROOM_ESTABLISHED) {
                    SelectScannedRoom();
                } else if (advert->marker == ROOM_NEW && !WaitingForPeers) {
                    CancelAlarm(&PeerWaitAlarm);
                    /* Wait for other hosts. / 等待其他主机广播。 */
                    SetAlarm(&PeerWaitAlarm, PEER_WAIT_MS * 33514 / 64, OnPeerWait, 0);
                    WaitingForPeers = 1;
                }
            }
        }
    }
    AdvanceRoomScan();
}

static void OnPeerWait(void *arg)
{
    SelectScannedRoom();
}

static void SelectScannedRoom(void)
{
    JoinWhenDone = 1;
    CancelAlarm(&PeerWaitAlarm);
    FinishRoomScan();
}

static JoinResult JoinScannedRoom(void)
{
    u8 i;
    struct RoomInfo *best = 0;

    /* Prefer an established room. New hosts are ranked by the last two address words.
     * 优先加入已有房间。多个新建房间按地址后两个半字的组合值择大。 */
    for (i = 0; i < ROOM_SLOTS; i++) {
        struct RoomInfo *room = GetRoomRecord(&RoomTables[ScannedRoom], i);

        if (room->active) {
            if (room->marker == ROOM_ESTABLISHED) {
                best = room;
                break;
            }
            if (room->marker == ROOM_NEW) {
                if (best) {
                    u32 current = ((u32)room->address.words[1] << 16) | room->address.words[2];
                    u32 previous = ((u32)best->address.words[1] << 16) | best->address.words[2];

                    if (current > previous)
                        best = room;
                } else {
                    best = room;
                }
            }
        }
    }
    if (best) {
        ConnectToRoom(best, 1);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        return 1;
    }
    return 0;
#endif
}

static int AcceptRoom(struct ScanResponse *response, const struct RoomAdvert *advert)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (RoomScanResult->game.groupLow == RoomDefaults.groupLow &&
        RoomScanResult->game.groupHigh == RoomDefaults.groupHigh &&
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!RoomScanResult->game.groupLow && !RoomScanResult->game.groupHigh &&
#endif
        advert->room == GetScannedRoom() && advert->version == ROOM_VERSION) {
        if (FilterRoom)
            return FilterRoom(response);
        return 1;
    }
    return 0;
}

struct RoomInfo *FindRoomInfo(int index)
{
    u8 i;
    struct RoomInfo *room;

    for (i = 0; i < ROOM_SLOTS; i++) {
        room = GetRoomRecord(&RoomTables[index], i);
        if (room->active && room->marker == ROOM_ESTABLISHED)
            return room;
    }
    for (i = 0; i < ROOM_SLOTS; i++) {
        room = GetRoomRecord(&RoomTables[index], i);
        if (room->active)
            return room;
    }
    return 0;
}

static ScanResult StartRoomScan(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    PrepareRoomScan();
    if (RequestScan(OnRoomScan, RoomScanParams) != RADIO_PENDING) {
        SetRoomStateIfHealthy(ROOM_ERROR);
        return 0;
    }
    return 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (HasRoomError())
        return;
    PrepareRoomScan();
    if (RequestScan(OnRoomScan, RoomScanParams) != RADIO_PENDING)
        SetRoomStateIfHealthy(ROOM_ERROR);
#endif
}

static void OnRoomScan(void *arg)
{
    struct ScanResponse *response = arg;

    if (ServiceRoomStop())
        return;
    if (!response->result) {
        if (FirstScan && ScanTimeout > 0) {
            FirstScan = 0;
            CancelAlarm(&ScanAlarm);
            SetAlarm(&ScanAlarm, ScanTimeout * 33514 / 64, OnScanTimeout, 0);
        }
        switch (response->state) {
        case SCAN_FOUND:
            ReadRoomAdvert(response);
            break;
        case SCAN_EMPTY:
            AdvanceRoomScan();
            break;
        }
    } else {
        SetRoomStateIfHealthy(ROOM_ERROR);
    }
}

static ScanResult EndRoomScan(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (EndRadioScan(OnScanEnded) == RADIO_PENDING)
        return 1;
    return 0;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!HasRoomError() && EndRadioScan(OnScanEnded) != RADIO_PENDING)
        SetRoomStateIfHealthy(ROOM_ERROR);
#endif
}

static void OnScanEnded(void *arg)
{
    struct RadioPacket *reply = arg;

    if (ServiceRoomStop())
        return;
    if (!reply->result) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        SetRoomStateIfHealthy(ROOM_READY);
        if (JoinWhenDone && CountRoomRecords(&RoomTables[ScannedRoom]) > 0)
            JoinScannedRoom();
        else if (HostIfEmpty && CountRoomRecords(&RoomTables[ScannedRoom]) == 0)
            HostRoom(1);
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        int joined = 0;
        SetRoomStateIfHealthy(ROOM_READY);
        if (JoinWhenDone && CountRoomRecords(&RoomTables[ScannedRoom]) > 0)
            joined = JoinScannedRoom();
        if (HostIfEmpty && !joined)
            HostRoom(1);
    #endif
    } else {
        SetRoomStateIfHealthy(ROOM_ERROR);
    }
}
