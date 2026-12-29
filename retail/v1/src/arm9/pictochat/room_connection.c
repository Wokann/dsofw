#include "nitro/mi.h"
#include "room_network.h"

#define ReadConnectionState() RoomNetworkState
#define WriteConnectionState(state) (RoomNetworkState = (state))
enum { ROOM_RECV_BYTES = 0x2200, ROOM_SEND_BYTES = 0x120, ROSTER_BYTES = 512, ROOM_PACKET_BYTES = 0x10000 };

enum { ROSTER_PORT = 12, STATIONS = 16, INVALID_ID = 0xffff, KEEP_MARKER = 0xe34d };
enum { ROSTER_UPDATE = 4, ROSTER_REPEAT = 5, ROSTER_REQUEST = 6 };

struct RosterHeader {
    u16 type, size;
    u32 nonce;
};

/* Port 12 carries the addresses of all 16 stations, including the host in slot 0.
 * 端口 12 传送全部 16 个成员的地址，0 号为房主。 */
struct RosterMessage {
    struct RosterHeader header;
    struct ChatAddress members[STATIONS];
};

struct TransferEvent {
    u16 command, result, state;
};

int EndRadioTransfer(RadioCallback callback);
int SetRadioGameInfo(RadioCallback callback, const void *info, u16 size, u32 group,
                     u16 session, u16 attr, unsigned char flags);
int DisconnectRadio(RadioCallback callback, u16 player);
int EndRadioParent(RadioCallback callback);
int StartRadioParent(RadioCallback callback);
int SetRadioConfig(RadioCallback callback, const struct RadioConfig *config);

ROOM_STATE volatile u16 LocalRoomId __attribute__((aligned(4)));
ROOM_STATE volatile u16 RoomSequence __attribute__((aligned(4)));
ROOM_STATE volatile u16 RoomReceiveSize __attribute__((aligned(4)));
ROOM_STATE u16 AdvertSize __attribute__((aligned(4)));
ROOM_STATE volatile u16 RoomSendSize __attribute__((aligned(4)));
ROOM_STATE volatile u16 RoomPlayers __attribute__((aligned(4)));
ROOM_STATE u16 HostChannel __attribute__((aligned(4)));
ROOM_STATE struct RadioConfig *HostConfig;
ROOM_STATE struct RoomAdvert *RoomBroadcast;
ROOM_STATE int HostTimeout;
ROOM_STATE int Rejoining;
ROOM_STATE int StartAfterAdvert;
ROOM_STATE int TransferActive;
ROOM_STATE void *RoomSendBuffer;
ROOM_STATE u32 RoomSeed;
ROOM_STATE int RefreshAdvert;
ROOM_STATE int LeavingRoom;
ROOM_STATE int RescanAfterHost;
ROOM_STATE u8 *RosterBuffer;
ROOM_STATE void *RoomReceiveBuffer;
ROOM_STATE int RetryJoin;
ROOM_STATE u64 HostStart;
ROOM_STATE struct TimerAlarm RejoinAlarm;
ROOM_STATE struct ChatAddress Roster[16];
ROOM_STATE struct ChatAddress Rejoined[16];

static inline u32 AdvanceRoomSeed(void)
{
    RoomSeed = RoomSeed * 0x5eedf715 + 0x1b0cb173;
    return RoomSeed;
}

static void OnRetryReady(void *arg);
static void OnRescanReady(void *arg);
static int RejoinRank(void);
static int StopBeforeScan(RadioCallback callback);
static void OnTransferEnded(void *arg);
static RoomRequest EndTransfer(void);
static void OnTransfer(void *arg);
static RoomRequest StartTransfer(void);
static void OnAdvertUpdated(void *arg);
static RoomRequest PublishAdvert(void);
static void OnPlayerDisconnected(void *arg);
static RoomRequest DisconnectPlayer(u16 player);
static void OnConnection(void *arg);
static RoomRequest JoinHost(const struct ScanDescriptor *host);
static void OnHostingEnded(void *arg);
static RoomRequest EndHosting(void);
static void OnHostEvent(void *arg);
static RoomRequest StartHosting(void);
static void OnHostConfigured(void *arg);
static RoomRequest ConfigureHost(void);
static int CheckLeave(void);
static void ReadRoster(const struct RosterMessage *message);
static void OnClientRoster(struct PortEvent *event);
static void OnHostLost(struct ConnectionResponse *event);
static void OnLeaving(struct ConnectionResponse *event);
static void OnJoined(struct ConnectionResponse *event);
static void OnJoining(struct ConnectionResponse *event);
static void ReplyWithRoster(const struct RosterMessage *message);
static void OnHostRoster(struct PortEvent *event);
static void OnMemberLeft(struct PeerEvent *event);
static void OnMemberJoined(struct PeerEvent *event);
static void OnBeacon(struct PeerEvent *event);
static void OnHostStarted(struct PeerEvent *event);
static void OnRosterMessage(void *arg);
static void ClearRoster(void);
static void ReadMemberWords(void);
static void EndRejoin(void *arg);
static int IsKnownHost(struct ScanResponse *response);
static void RepeatRoster(void);
static void BroadcastRoster(void);
static void RequestRoster(void);
static void SetMember(int player, const u16 *address);
static void PrepareHost(void);
static void WriteAdvert(u16 marker, u8 players);
static void ResetConnection(void);

static void ResetConnection(void)
{
    struct ChatAddress empty, member;
    int i;

    LocalRoomId = INVALID_ID;
    RefreshAdvert = 0;
    LeavingRoom = 0;
    RescanAfterHost = 0;
    RetryJoin = 0;
    Rejoining = 0;
    StartAfterAdvert = 0;
    TransferActive = 0;
    HostChannel = 8;
    HostStart = 0;
    HostTimeout = 0;
    MI_CpuFill8(&empty, 0, sizeof(empty));
    i = 0;
    member = empty;
    for (; i < STATIONS; i++) {
        Roster[i] = member;
        Rejoined[i] = member;
    }
    ResetRoomPackets();
    ResetRoomSends();
}

void InitRoomConnection(void)
{
    if (RoomAlloc) {
        HostConfig = RoomAlloc(sizeof(*HostConfig), 32);
        RoomBroadcast = RoomAlloc(112, 32);
        RoomReceiveSize = ROOM_RECV_BYTES;
        RoomReceiveBuffer = RoomAlloc(RoomReceiveSize, 32);
        RoomSendSize = ROOM_SEND_BYTES;
        RoomSendBuffer = RoomAlloc(RoomSendSize, 32);
        RosterBuffer = RoomAlloc(ROSTER_BYTES, 32);
        InitRoomPackets(ROOM_PACKET_BYTES);
        InitRoomSends();
    }
    CreateAlarm(&RejoinAlarm);
    RoomSeed = GetTick();
    ResetConnection();
}

void FreeRoomConnection(void)
{
    if (RoomFree) {
        FreeRoomSends();
        FreeRoomPackets();
        RoomFree(RosterBuffer);
        RoomFree(RoomSendBuffer);
        RoomFree(RoomReceiveBuffer);
        RoomFree(RoomBroadcast);
        RoomFree(HostConfig);
    }
    SetPortCallback(ROSTER_PORT, 0, 0);
}

int BeginRoomConnection(int index, struct RoomInfo *room)
{
    Rejoining = 0;
    CancelAlarm(&RejoinAlarm);
    SetRoomFilter(0);

    LeavingRoom = 0;
    WaitForRoomReady(0);
    if (RoomNetworkState == ROOM_READY) {
        const struct ChatAddress *station = GetStationAddress();

        RoomSeed = ((u32)station->words[1] << 16) | station->words[2];
        SetPortCallback(ROSTER_PORT, OnRosterMessage, 0);
        SelectRoomChannel(index);
        ResetRoomPackets();
        ClearRoster();
        if (!room)
            return RequestRoomScan(index, 1, 1, 1000 + AdvanceRoomSeed() % 5 * 700);
        return ConnectToRoom(room, 0);
    }

    return 0;
}

void DisconnectRoom(void)
{
    u32 mask;

    Rejoining = 0;
    CancelAlarm(&RejoinAlarm);
    SetRoomFilter(0);
    mask = Arm9DisableIrqReturnPriorMask();
    {
        int state = RoomNetworkState;

        if (state == ROOM_HOST) {
            LeavingRoom = 1;
            RescanAfterHost = 0;
        } else if (state != ROOM_OFF && state != ROOM_READY) {
            RequestRoomReset();
        }
    }
    Arm9RestoreIrqMask(mask);
    WaitForRoomReady(0);
}

u32 NextRoomRandom(void)
{
    return AdvanceRoomSeed();
}

int GetLocalRoomId(void)
{
    return LocalRoomId;
}

const struct ChatAddress *GetRoomAddresses(void)
{
    return Roster;
}

void SetHostChannel(u16 channel)
{
    if ((unsigned)RoomNetworkState <= ROOM_READY)
        HostChannel = channel;
}

static void WriteAdvert(u16 marker, u8 players)
{
    struct RoomAdvert advert;

    if (marker == KEEP_MARKER)
        MI_CpuCopy8(RoomBroadcast, &advert, sizeof(advert));
    else
        advert.marker = marker;
    advert.nonce = AdvanceRoomSeed();
    advert.room = GetScannedRoom();
    advert.players = players;
    advert.version = ROOM_VERSION;
    MI_CpuCopy8(&advert, RoomBroadcast, sizeof(advert));
}

static void PrepareHost(void)
{
    RoomPlayers = 1;
    WriteAdvert(ROOM_NEW, RoomPlayers);
    AdvertSize = sizeof(struct RoomAdvert);

    MIi_CpuCopy32(&RoomDefaults, HostConfig, sizeof(*HostConfig));
    RoomSequence++;
    HostConfig->sequence = RoomSequence;
    HostConfig->channel = HostChannel;
    HostConfig->gameInfo = RoomBroadcast;
    HostConfig->gameInfoSize = AdvertSize;
}

RoomRequest HostRoom(int rescan)
{
    if (RoomNetworkState == ROOM_READY) {
        RoomNetworkState = ROOM_HOSTING;
        RescanAfterHost = rescan;
        PrepareHost();
        if (ConfigureHost())
            return 1;
        RoomNetworkState = ROOM_ERROR;
    }
    return 0;
}

RoomRequest ConnectToRoom(struct RoomInfo *room, int retry)
{
    if (RoomNetworkState == ROOM_READY) {
        RoomNetworkState = ROOM_JOINING;
        RetryJoin = retry;
        if (JoinHost(&room->scan))
            return 1;
        RoomNetworkState = ROOM_ERROR;
    }
    return 0;
}

static void SetMember(int player, const u16 *address)
{
    volatile struct ChatAddress member;
    int i;

    if (address) {
        member.words[0] = address[0];
        member.words[1] = address[1];
        member.words[2] = address[2];
    } else {
        member.words[0] = 0;
        member.words[1] = 0;
        member.words[2] = 0;
    }
    if (Rejoining) {
        /* Preserve old slot numbers for the filter until EndRejoin installs the new roster.
         * 重连期间另存新编号，旧表仍用于筛选房主。 */
            Rejoined[player] = member;
            for (i = 0; i < STATIONS; i++) {
                if (member.words[0] == Roster[i].words[0] &&
                    member.words[1] == Roster[i].words[1] &&
                    member.words[2] == Roster[i].words[2]) {

                    return;
                }
            }
            for (i = 0; i < STATIONS; i++) {
                if (!Roster[i].words[0] && !Roster[i].words[1] && !Roster[i].words[2]) {
                    Roster[i] = member;
                    return;
                }
            }
    } else {
        Roster[player] = member;
        ReadMemberWords();
    }
}

static void RequestRoster(void)
{
    struct RosterHeader header;

    header.type = ROSTER_REQUEST;
    header.size = sizeof(struct RosterMessage);
    header.nonce = AdvanceRoomSeed();
    MI_CpuCopy8(&header, RosterBuffer, sizeof(header));
    MI_CpuCopy8(Roster, RosterBuffer + sizeof(header), sizeof(Roster));
    QueueRoomSend(ROSTER_PORT, RosterBuffer, sizeof(struct RosterMessage), 1, 0);
}

static void BroadcastRoster(void)
{
    struct RosterHeader header;

    header.type = ROSTER_UPDATE;
    header.size = sizeof(struct RosterMessage);
    header.nonce = AdvanceRoomSeed();
    MI_CpuCopy8(&header, RosterBuffer, sizeof(header));
    MI_CpuCopy8(Roster, RosterBuffer + sizeof(header), sizeof(Roster));

    QueueRoomSend(ROSTER_PORT, RosterBuffer, sizeof(struct RosterMessage), 0xffff, 0);
}

static void RepeatRoster(void)
{
    struct RosterHeader header;

    header.type = ROSTER_REPEAT;
    header.size = sizeof(struct RosterMessage);
    header.nonce = AdvanceRoomSeed();
    MI_CpuCopy8(&header, RosterBuffer, sizeof(header));
    MI_CpuCopy8(Roster, RosterBuffer + sizeof(header), sizeof(Roster));
    QueueRoomSend(ROSTER_PORT, RosterBuffer, sizeof(struct RosterMessage), 0xffff, 0);
}

static int IsKnownHost(struct ScanResponse *response)
{
    int i;

    for (i = 0; i < STATIONS; i++) {
        if (response->bssid[0] == Roster[i].words[0] &&
            response->bssid[1] == Roster[i].words[1] &&
            response->bssid[2] == Roster[i].words[2])
            return 1;
    }
    return 0;
}

static void EndRejoin(void *arg)
{
    Rejoining = 0;
    SetRoomFilter(0);
    if (!LocalRoomId && ReadConnectionState() == ROOM_HOST) {
        MI_CpuCopy8(Rejoined, Roster, sizeof(Roster));
        BroadcastRoster();
        ReadMemberWords();
    } else if (ReadConnectionState() != ROOM_CLIENT) {
        LocalRoomId = INVALID_ID;
        ClearRoster();
        SetMember(0, GetRoomRadioStatus()->localAddress);
    }
}

static void ReadMemberWords(void)
{
    int i;

    /* Only the first halfword is read. / 每个地址仅读取首个半字。 */
    for (i = 0; i < STATIONS; i++)
        (void)*(volatile u16 *)&Roster[i].words[0];
}

static void ClearRoster(void)
{
    if (Rejoining) {
        volatile u16 clear = 0;

        MIi_CpuClear16(clear, Rejoined, sizeof(Rejoined));
    } else {
        volatile u16 clear = 0;

        MIi_CpuClear16(clear, Roster, sizeof(Roster));
    }
}

static void OnRosterMessage(void *arg)
{
    struct PortEvent *event = arg;

    if (!CheckLeave()) {
        if (LocalRoomId && LocalRoomId < STATIONS)
            OnClientRoster(event);
        else
            OnHostRoster(event);
    }
}

static void OnHostStarted(struct PeerEvent *event)
{
    HostStart = GetTick();

    HostTimeout = AdvanceRoomSeed() % 3 * 1000 + 3000;
    StartAfterAdvert = 0;
    TransferActive = 0;
}

static void OnBeacon(struct PeerEvent *event)
{
    if (RoomNetworkState == ROOM_HOSTING) {
        if (((GetTick() - HostStart) << 6) / 33514 > HostTimeout) {
            RoomNetworkState = ROOM_RESETTING;
            EndHosting();
        }
    }

    if (RefreshAdvert) {
        WriteAdvert(KEEP_MARKER, RoomPlayers);
        PublishAdvert();
        RefreshAdvert = 0;
    }
}

static void OnMemberJoined(struct PeerEvent *event)
{
    RoomPlayers++;
    RefreshAdvert = 1;

    if (RoomNetworkState == ROOM_HOSTING) {
        RoomNetworkState = ROOM_SYNCING;

        LocalRoomId = 0;
        RescanAfterHost = 0;
        ResetRoomSends();
        ClearRoster();
        StartAfterAdvert = 1;
        WriteAdvert(ROOM_ESTABLISHED, RoomPlayers);
        PublishAdvert();
    }
    SetMember(event->player, event->address);
}

static void OnMemberLeft(struct PeerEvent *event)
{
    SetMember(event->player, 0);
    BroadcastRoster();
    RoomPlayers--;
    RefreshAdvert = 1;
    if (RoomPlayers <= 1) {
        RoomNetworkState = ROOM_RESETTING;
        if (!LeavingRoom) {
            ResetRoomPackets();
            StopBeforeScan(OnRescanReady);
        }
    }
}

static void OnHostRoster(struct PortEvent *event)
{
    if (event->size) {
        struct { u16 type, size; } header;

        MI_CpuCopy8(event->data, &header, sizeof(header));
        switch (header.type) {
        case ROSTER_UPDATE:
        case ROSTER_REPEAT:
            break;
        case ROSTER_REQUEST:
            ReplyWithRoster(event->data);
            break;
        }
    }
}

static void ReplyWithRoster(const struct RosterMessage *message)
{
    struct RosterHeader header;

    MI_CpuCopy8(message, &header, sizeof(header));
    BroadcastRoster();
}

static void OnJoining(struct ConnectionResponse *event)
{
}

static void OnJoined(struct ConnectionResponse *event)
{
    RoomNetworkState = ROOM_SYNCING;
    LocalRoomId = event->playerId;
    StartTransfer();
}

static void OnLeaving(struct ConnectionResponse *event)
{
}

static void OnHostLost(struct ConnectionResponse *event)
{
    ResetRoomPackets();
    SetMember(0, 0);
    if (!LeavingRoom) {
        Rejoining = 1;
        StopBeforeScan(OnRescanReady);
    }
}

static void OnClientRoster(struct PortEvent *event)
{
    if (event->size) {
        struct { u16 type, size; } header;

        MI_CpuCopy8(event->data, &header, sizeof(header));
        switch (header.type) {
        case ROSTER_UPDATE:
            ReadRoster(event->data);
            break;
        case ROSTER_REPEAT:
            break;
        case ROSTER_REQUEST:
            break;
        }
    }
}

static void ReadRoster(const struct RosterMessage *message)
{
    struct RosterHeader header;

    MI_CpuCopy8(message, &header, sizeof(header));
    MI_CpuCopy8(message->members, Roster, sizeof(Roster));
    ReadMemberWords();

    if (RoomNetworkState == ROOM_SYNCING)
        RoomNetworkState = ROOM_CLIENT;
}

static int CheckLeave(void)
{
    if (LeavingRoom) {
        EndTransfer();
        return 1;
    }

    return 0;
}

static RoomRequest ConfigureHost(void)
{
    if (SetRadioConfig(OnHostConfigured, HostConfig) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnHostConfigured(void *arg)
{
    struct RadioPacket *reply = arg;

    if (!reply->result) {
        if (!StartHosting())
            WriteConnectionState(ROOM_ERROR);
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}

static RoomRequest StartHosting(void)
{
    if (StartRadioParent(OnHostEvent) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnHostEvent(void *arg)
{
    struct PeerEvent *event = arg;

    if (ServiceRoomStop())
        return;
    if (!event->result && event->state == RADIO_PEER_DISCONNECTED && LeavingRoom) {
        RequestRoomReset();
        return;
    }

    if (!event->result) {
        switch (event->state) {
        case 0: OnHostStarted(event); break;
        case 2: OnBeacon(event); break;
        case RADIO_PEER_CONNECTED: OnMemberJoined(event); break;
        case RADIO_PEER_DISCONNECTED: OnMemberLeft(event); break;
        }
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}

static RoomRequest EndHosting(void)
{
    if (EndRadioParent(OnHostingEnded) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnHostingEnded(void *arg)
{
    struct RadioPacket *reply = arg;

    if (ServiceRoomStop())
        return;
    if (!reply->result) {
        RoomNetworkState = ROOM_READY;
        LocalRoomId = INVALID_ID;
        LeavingRoom = 0;
        if (RescanAfterHost) {
            AdvanceRoomSeed();
            RequestRoomScan(GetScannedRoom(), 1, 1, 1000 + RoomSeed % 5 * 700);
        } else {
            ResetConnection();
        }
    } else {
        RoomNetworkState = ROOM_ERROR;
    }
}

static RoomRequest JoinHost(const struct ScanDescriptor *host)
{
    if (RequestRadioConnection(OnConnection, host, 0) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnConnection(void *arg)
{
    struct ConnectionResponse *event = arg;

    if (ServiceRoomStop())
        return;
    if (!event->result && event->state == RADIO_PEER_DISCONNECTED && LeavingRoom) {
        RequestRoomReset();
        return;
    }
    if (!event->result) {
        switch (event->state) {
        case 6: OnJoining(event); break;
        case RADIO_PEER_CONNECTED: OnJoined(event); break;
        case 8: OnLeaving(event); break;
        case RADIO_PEER_DISCONNECTED: OnHostLost(event); break;
        default: WriteConnectionState(ROOM_ERROR); break;
        }
    } else if (event->result == 1) {
        WriteConnectionState(ROOM_READY);
        if (RetryJoin)
            StopBeforeScan(OnRetryReady);
    } else if (event->result == 12) {
        WriteConnectionState(ROOM_REJECTED);
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}

static RoomRequest DisconnectPlayer(u16 player)
{
    if (DisconnectRadio(OnPlayerDisconnected, player) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnPlayerDisconnected(void *arg)
{
    struct RadioPacket *reply = arg;

    if (ServiceRoomStop())
        return;
    if (!reply->result) {
        WriteConnectionState(ROOM_READY);
        LeavingRoom = 0;
        ResetConnection();
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}

static RoomRequest PublishAdvert(void)
{
    if (SetRadioGameInfo(OnAdvertUpdated, RoomBroadcast, AdvertSize, RoomDefaults.groupLow,
                         RoomDefaults.groupHigh, RoomSequence, 1) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnAdvertUpdated(void *arg)
{
    struct RadioPacket *reply = arg;

    if (ServiceRoomStop())
        return;
    if (!reply->result) {
        if (StartAfterAdvert)
            StartTransfer();
    } else if (StartAfterAdvert) {
        WriteConnectionState(ROOM_ERROR);
    }
}

static RoomRequest StartTransfer(void)
{
    if (StartRadioTransfer(OnTransfer, RoomReceiveBuffer, RoomReceiveSize, RoomSendBuffer,
                           RoomSendSize, 4, 4, 1, 1, 0, 0) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnTransfer(void *arg)
{
    struct TransferEvent *event = arg;

    if (ServiceRoomStop())
        return;
    if (!event->result) {
        switch (event->state) {
        case 10:
            StartAfterAdvert = 0;
            TransferActive = 1;

            ResetRoomSends();
            ResetRoomPackets();
            if (!LocalRoomId) {
                SetMember(0, GetRoomRadioStatus()->localAddress);
                BroadcastRoster();
                if (RoomNetworkState != ROOM_HOST)
                    RoomNetworkState = ROOM_HOST;
            } else {
                RequestRoster();
            }

            break;
        case 11:
            CheckLeave();
            if (RoomSendIdle())
                RepeatRoster();
            break;
        case 12:
            CheckLeave();
            break;
        case 13:
            break;
        }
    } else if (event->result != 9 && event->result != 13 && event->result != 15) {
        RoomNetworkState = ROOM_ERROR;
    }
}

static RoomRequest EndTransfer(void)
{
    if (EndRadioTransfer(OnTransferEnded) == RADIO_PENDING)
        return 1;
    return 0;
}

static void OnTransferEnded(void *arg)
{
    struct RadioPacket *reply = arg;

    if (ServiceRoomStop())
        return;
    if (!reply->result) {
        if (LeavingRoom) {
            if (!LocalRoomId && !EndHosting()) {
                WriteConnectionState(ROOM_ERROR);
                return;
            }
            if (LocalRoomId && !DisconnectPlayer(0))
                WriteConnectionState(ROOM_ERROR);
        }
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}

static int StopBeforeScan(RadioCallback callback)
{
    if (StopRadio(callback) != RADIO_PENDING) {
        RoomNetworkState = ROOM_ERROR;
        return 0;
    }
    return 1;
}

static int RejoinRank(void)
{
    int rank = 1;
    u32 local = ((u32)Roster[LocalRoomId].words[1] << 16) | Roster[LocalRoomId].words[2];
    int i;

    for (i = 0; i < STATIONS; i++) {
        u32 other = ((u32)Roster[i].words[1] << 16) | Roster[i].words[2];

        if (other > local)
            rank++;
    }
    return rank;
}

static void OnRescanReady(void *arg)
{
    struct RadioPacket *reply = arg;

    if (!reply->result) {
        RoomNetworkState = ROOM_READY;

        if (Rejoining) {
            /* Stagger scans using the old roster. Higher address keys scan first.
             * 按旧成员表错开重扫时间，地址后两段合成的数值越大，等待越短。 */
            int rank = RejoinRank();

            SetRoomFilter(IsKnownHost);
            RequestRoomScan(GetScannedRoom(), 1, 1, rank * 800);
            CancelAlarm(&RejoinAlarm);
            SetAlarm(&RejoinAlarm, 5000 * 33514 / 64, EndRejoin, 0);
        } else {
            AdvanceRoomSeed();

            RequestRoomScan(GetScannedRoom(), 1, 1, 1000 + RoomSeed % 5 * 700);
        }
    } else {
        RoomNetworkState = ROOM_ERROR;
    }
}

static void OnRetryReady(void *arg)
{
    struct RadioPacket *reply = arg;

    if (!reply->result) {
        WriteConnectionState(ROOM_READY);
        if (Rejoining) {
            CancelAlarm(&RejoinAlarm);
            SetAlarm(&RejoinAlarm, 5000 * 33514 / 64, EndRejoin, 0);
        }
        RequestRoomScan(GetScannedRoom(), 1, 1, 4000);
    } else {
        WriteConnectionState(ROOM_ERROR);
    }
}
