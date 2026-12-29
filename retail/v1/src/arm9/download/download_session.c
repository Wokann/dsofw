#include "nitro/mi.h"
#include "arm9/cache.h"
#include "download_transfer.h"
#include "layout.h"
#include "dma.h"
#include "radio.h"

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    struct ScanResult {
        struct ScanDescriptor host;
        struct ScanResponse response;
        unsigned char reserved[8];
    };
#endif

struct DownloadSession {
    unsigned char radio[0x1300];
    struct RadioConfig config;
    struct ScanDescriptor scan;
    u16 parentSize, childSize;
    void *sendBuffer, *receiveBuffer;
    RadioCallback callback;
    unsigned char sending, started;
    unsigned char reserved1412[6];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned char status[0x930];
    unsigned char reserved1D48[0xd0];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned char status[0x934];
    unsigned char reserved1D4C[0xcc];
#endif

    u16 sendSize, receiveSize;
    DownloadNotification event;
    const struct ScanDescriptor *host;
    u16 mode, stopping, active, connected, field1E2C;
    u16 reserved1E2E;
    union {
        u16 text[20];
        struct {
            u16 reserved[12], id;
        } game;
    } info;
    unsigned char unknown1E58[0x1ee0 - 0x1e58];

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 hostCount;
    u16 playerId;
    int scanning, changeChannel, scanIndex;
    unsigned char reserved1EF0[16];
    struct ScanResult scanResults[HOSTS];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int scanning, changeChannel;
    u16 playerId;
    unsigned char reserved1EEA[0x1f00 - 0x1eea];
#endif
};

extern u16 RadioDma;
static struct DownloadSession *Session;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    static struct ScanParameters ScanParameters __attribute__((aligned(16)));
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    static struct ScanParameters ScanParameters __attribute__((aligned(32)));
#endif
const u16 AllHosts[3] = { 0xffff, 0xffff, 0xffff };

void SetScanPeriod(u16 duration);
static void ProcessDownloadResponse(void *response);
int FinishDownloadSession(void);
void InitDownloadScan(void);
void SetDownloadCallback(DownloadNotification callback);
void HandleDownloadEvent(int event, void *arg);
static int BeginDownloadSession(void);
static int SubmitDownloadPacket(RadioCallback callback, void *packet, u16 size, u16 unused, u16 mask);
static int NextScanChannel(struct ScanParameters *params);

#define VBLANK_COUNT (*(volatile u32 *)0x027ffc3c)

extern u16 MultiBootIdentifier[];
static u16 *DownloadIdentifier = MultiBootIdentifier;
void GetMacAddress(unsigned char *address);
static u32 GetBeaconOffset(void);

struct RadioResponse {
    u16 command, result, state;
};

void ReportDownloadError(int command, int result);
static int CanSendDownloadPacket(void);
static void NotifyDownloadState(void *arg);

static int NextScanChannel(struct ScanParameters *params)
{
    u16 channels = GetAllowedChannels();
    u16 channel, count, start;

    if (!channels)
        return 0;
    count = 0;
    start = params->channel;
    channel = start;
    do {
        if ((channels & (1 << (channel - 1))) && start != channel) {
            params->channel = channel;
            break;
        }
        count++;
        channel = channel == 16 ? 1 : channel + 1;
    } while (count < 16);
    return 1;
}

static int CanSendDownloadPacket(void)
{
    return ((Session->active == 1 && !Session->sending) && !Session->stopping)
        && Session->connected;
}

static void NotifyDownloadState(void *arg)
{
    struct RadioResponse *response = arg;
    if (response->result)
        return;
    switch (response->state) {
    case 7:
    case 9:
        break;
    case 21:
        Session->event(9, arg);
        break;
    }
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline void CacheScanResult(struct DownloadSession *session, struct ScanResponse *reply)
{
    struct ScanResult *results;
    int i;
    u16 count;
    /* Refresh the game info on a repeat. Save the complete reply for a new host.
     * 同一主机只更新游戏信息，新主机才保存整条扫描响应。 */
    results = session->scanResults;
    i = 0;
    count = session->hostCount;
    for (; i < count; i++) {
        if (reply->bssid[0] == results[i].response.bssid[0] &&
            reply->bssid[1] == results[i].response.bssid[1] &&
            reply->bssid[2] == results[i].response.bssid[2]) {
            results[i].response.length = reply->length;
            results[i].response.gameInfo = reply->gameInfo;
            InvalidateDataCacheRange(&session->scanResults[i].host, sizeof(session->scan));
            DmaCopy16(RadioDma, &session->scan, &session->scanResults[i].host, sizeof(session->scan));
            session->scanIndex = i;
            return;
        }
    }
    if (i < HOSTS) {
        session->hostCount = i + 1;
        MIi_CpuCopy16(reply, &results[i].response, sizeof(*reply));
        InvalidateDataCacheRange(&session->scanResults[i].host, sizeof(session->scan));
        DmaCopy16(RadioDma, &session->scan, &session->scanResults[i].host, sizeof(session->scan));
        session->scanIndex = i;
    }
}
#endif

static void ProcessDownloadResponse(void *arg)
{
    struct ScanResponse *reply = arg;
    struct DownloadSession *session = Session;

    if (session->stopping) {
        if (reply->command == 1) {
            if (reply->result == 0) {
                ReportDownloadError(2, EndRadio(ProcessDownloadResponse));
            } else {
                session->stopping = 0;
                session->event(256, arg);
            }
        } else if (reply->command == 2) {
            if (reply->result == 0) {
                session->started = 0;
                DownloadTransfer->initialized = 0;
            #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                session->stopping = 0;
            #endif
                session->event(17, arg);
            } else {
                session->stopping = 0;
                session->event(256, arg);
            }
        }
        return;
    }
    switch (reply->command) {
    case 0:
        if (reply->result == 0) {
            session->event(21, arg);
            ReportDownloadError(131, ReadRadioStatus(session->status));
            ReportDownloadError(29, SetRadioParameters(ProcessDownloadResponse, 0xffff, 40, 5));
        } else {
            session->event(256, arg);
        }
        break;
    case 29:
        if (reply->result == 0) {
            ScanParameters.result = &session->scan;
            if (!ScanParameters.channel)
                ScanParameters.channel = 1;
            if (!ScanParameters.period)
                ScanParameters.period = 200;
            ScanParameters.bssid[0] = 0xffff;
            ScanParameters.bssid[1] = 0xffff;
            ScanParameters.bssid[2] = 0xffff;
            session->scanning = 1;
            session->changeChannel = 1;
            ReportDownloadError(10, RequestScan(ProcessDownloadResponse, &ScanParameters));
        } else {
            session->event(256, arg);
        }
        break;
    case 10:
        if (reply->result == 0) {
            switch (reply->state) {
            case 3:
                break;
            case 5: {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
                CacheScanResult(session, reply);
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                /* V3 consumes the current scan instead of caching one reply per host.
                 * V3 直接读取本次扫描结果，不再为每台主机另存一份应答。 */
                InvalidateDataCacheRange(&session->scan, sizeof(session->scan));
        #endif
                session->event(4, arg);
                if (session->scanning) {
                    if (session->changeChannel && !NextScanChannel(&ScanParameters))
                        ReportDownloadError(2, FinishDownloadSession());
                    ReportDownloadError(10, RequestScan(ProcessDownloadResponse, &ScanParameters));
                }
                break;
            }
            case 4:
                session->event(5, arg);
                if (session->scanning) {
                    if (session->changeChannel && !NextScanChannel(&ScanParameters))
                        ReportDownloadError(2, FinishDownloadSession());
                    ReportDownloadError(10, RequestScan(ProcessDownloadResponse, &ScanParameters));
                }
                break;
            default:
                session->event(256, arg);
                break;
            }
        } else {
            session->event(256, arg);
        }
        break;
    case 11:
        if (reply->result == 0)
            ReportDownloadError(12, RequestRadioConnection(ProcessDownloadResponse, session->host, 0));
        else
            session->event(256, arg);
        break;
    case 12:
        if (reply->result == 0) {
            switch (reply->state) {
            case 6:
                break;
            case 7:
                session->playerId = ((struct ConnectionResponse *)arg)->playerId;
                session->event(6, arg);
                session->connected = 1;
                if (SetPortCallback(1, NotifyDownloadState, 0) == 0) {
                    ReportDownloadError(14, StartRadioTransfer(ProcessDownloadResponse,
                        session->receiveBuffer, session->receiveSize, session->sendBuffer,
                        session->sendSize, session->field1E2C == 0 ? 1 : 0, 0, 0, 0, 1, 1));
                }
                break;
            case 9:
                session->event(10, arg);
                session->connected = 0;
                break;
            default:
                session->event(256, arg);
                break;
            }
        } else {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            session->hostCount = 0;
        #endif
            session->event(11, arg);
        }
        break;
    case 14:
        switch (((struct RadioResponse *)arg)->state) {
        case 10:
            session->active = 1;
            if (CanSendDownloadPacket())
                session->event(25, 0);
            break;
        case 12:
        case 13:
            break;
        default:
            session->event(256, arg);
            break;
        }
        break;
    case 15:
        session->sending = 0;
        if (reply->result == 0)
            session->event(8, arg);
        else if (reply->result == 9)
            session->event(41, arg);
        else
            session->event(18, arg);
        session->event(25, 0);
        break;
    case 21:
        if (CanSendDownloadPacket())
            session->event(25, 0);
        break;
    case 128:
        break;
    default:
        session->event(256, arg);
        break;
    }
}

static u32 GetBeaconOffset(void)
{
    unsigned char mac[6];
    u32 sum;
    int i;
    GetMacAddress(mac);
    for (i = 0, sum = 0; i < 6; i++)
        sum += mac[i];
    return (sum + VBLANK_COUNT) * 7 % 20;
}

int InitDownloadWorkspace(void *work, const struct DownloadPlayer *player,
                          u32 low, u32 high, u16 sequence, u32 dma)
{
    struct DownloadSession *session;
    struct DownloadTransfer *transfer;
    struct RadioConfig *config;
    u32 mask;
    int i;
    u16 *text;

    if (DownloadTransfer && DownloadTransfer->initialized)
        return 2;
    session = (struct DownloadSession *)(((u32)work + 31) & ~31);
    transfer = (struct DownloadTransfer *)(((u32)session + sizeof(*session) + 31) & ~31);
    mask = Arm9DisableIrqReturnPriorMask();
    RadioDma = dma;
    Session = session;
    DownloadTransfer = transfer;
    {
        volatile u32 zero = 0;
        MIi_CpuClear32(zero, session, sizeof(*session));
    }
    {
        volatile u16 zero = 0;
        MIi_CpuClear16(zero, transfer, OFFSET(DownloadTransfer, scan));
    }
    /* These writes overlap. The identifier starts at the fifth halfword.
     * 标识串从第 5 个半字起写入，与前面的名字缓冲区重叠。 */
    text = session->info.text;
    for (i = 0; i < 10; i++) {
        if (!player->name[i])
            break;
        *text++ = player->name[i];
    }
    text = session->info.text + 4;
    for (i = 0; i < 16; i++) {
        if (!*DownloadIdentifier)
            break;
        *text++ = *DownloadIdentifier++;
    }
    MI_CpuCopy8(player, &transfer->request, sizeof(transfer->request));
    session->parentSize = 256;
    session->childSize = 8;
    session->sendSize = 0;
    session->receiveSize = 0;
    session->field1E2C = 1;
    session->sendBuffer = transfer;
    session->receiveBuffer = transfer->workspace + 0x400;
    config = &session->config;
    config->field14 = 1;
    config->field12 = 0;
    config->groupLow = low;
    config->groupHigh = high;
    config->sequence = sequence;
    config->entry = 1;
    config->field10 = 0;
    config->beaconPeriod = GetBeaconOffset() + 200;
    config->capacity = 15;
    session->sending = 0;
    session->started = 0;
    Arm9RestoreIrqMask(mask);
    transfer->initialized = 1;
    return 0;
}

static int BeginDownloadSession(void)
{
    int result;
    Session->active = 0;
    Session->connected = 0;
    Session->stopping = 0;
    Session->info.game.id = 0;
    SetScanPeriod(10);
    do {
        result = InitRadio(Session, Session->callback, RadioDma);
    } while (result == 4);
    if (result != 2)
        return 8;
    SetRadioCallback(Session->callback);
    Session->started = 1;
    return 0;
}

int StartDownloadSession(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    DownloadNotification callback = DownloadTransfer->callback;
    volatile u16 zero = 0;
    int result;

    MIi_CpuClear16(zero, &DownloadTransfer->scan, sizeof(*DownloadTransfer) - OFFSET(DownloadTransfer, scan));
    SetDownloadCallback(callback);
    DownloadTransfer->state = 0;
    Session->mode = 2;
    Session->event = HandleDownloadEvent;
    Session->callback = ProcessDownloadResponse;
    Session->scanning = 0;
    Session->changeChannel = 1;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    Session->scanIndex = -1;
#endif
    InitDownloadScan();
    result = BeginDownloadSession();
    Arm9RestoreIrqMask(mask);
    return result;
}

int FinishDownloadSession(void)
{
    int result;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (!Session->stopping) {
        Session->scanning = 0;
        Session->stopping = 1;
        result = StopRadio(Session->callback);
        return result == 2 ? 0 : result;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (DownloadTransfer && DownloadTransfer->initialized && !Session->stopping) {
        Session->scanning = 0;
        Session->stopping = 1;
        result = StopRadio(Session->callback);
        if (result == 2)
            result = 0;
        if (result)
            Session->stopping = 0;
        return result;
    }
#endif

    return 1;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void StopDownloadSession(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    FinishDownloadSession();
    Arm9RestoreIrqMask(mask);
}

int GetScanIndex(void)
{
    return Session->scanIndex;
}

const struct ScanDescriptor *GetScanResult(int index)
{
    return &Session->scanResults[index].host;
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int IsDownloadSessionInactive(void)
{
    int inactive = 1;
    if (DownloadTransfer && DownloadTransfer->initialized)
        inactive = 0;
    return inactive ? 1 : 0;
}

int StopDownloadSession(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    int result = FinishDownloadSession();
    Arm9RestoreIrqMask(mask);
    return result;
}

const struct ScanDescriptor *GetCurrentScanResult(void)
{
    return &Session->scan;
}
#endif

void EnableChannelScan(int enabled)
{
    Session->changeChannel = enabled;
}

void SelectScanAddress(const u16 *bssid)
{
    if (!bssid)
        bssid = AllHosts;
    ScanParameters.bssid[0] = bssid[0];
    ScanParameters.bssid[1] = bssid[1];
    ScanParameters.bssid[2] = bssid[2];
}

static int SubmitDownloadPacket(RadioCallback callback, void *packet, u16 size, u16 unused, u16 mask)
{
    return SetRadioData(callback, packet, size, mask, 1, 3);
}

int QueueDownloadPacket(void *packet, int size, int mask)
{
    int result;
    u16 length = size;
    u16 receivers = mask;
    if (!Session->active || Session->stopping == 1)
        return 1;
    switch (Session->mode) {
    case 1:
        result = SubmitDownloadPacket(Session->callback, packet, length,
                                      Session->field1E2C == 0 ? 1000 : 0, receivers);
        if (result == 2)
            Session->sending = 1;
        return result == 2 ? 0 : result;
    case 2:
        result = SubmitDownloadPacket(ProcessDownloadResponse, packet, length, 0, receivers);
        if (result == 2)
            Session->sending = 1;
        return result == 2 ? 0 : result;
    default:
        return 1;
    }
}

int ConnectDownloadHost(const struct ScanDescriptor *host)
{
    int result;
    const struct ScanGameInfo *game = &host->game;
    Session->parentSize = game->parentSize;
    Session->childSize = game->childSize;
    DownloadTransfer->blockSize = Session->parentSize - 6;
    DownloadTransfer->fragmentSize = Session->childSize - 2;
    DownloadTransfer->fragmentCount = 30 / (Session->childSize - 2);
    Session->receiveSize = ((host->game.parentSize + 85) & ~31) * 2;
    Session->sendSize = (host->game.childSize + 33) & ~31;
    Session->host = host;
    Session->info.game.id = host->game.session;
    Session->scanning = 0;
    result = EndRadioScan(Session->callback);
    return result == 2 ? 0 : result;
}

int RestartDownloadScan(void)
{
    int result;
    Session->scanning = 1;
    if (Session->changeChannel && !NextScanChannel(&ScanParameters))
        ReportDownloadError(2, FinishDownloadSession());
    result = RequestScan(ProcessDownloadResponse, &ScanParameters);
    return result == 2 ? 0 : result;
}

void SetScanPeriod(u16 duration)
{
    ScanParameters.period = duration;
}

u16 GetDownloadPlayerId(void)
{
    return Session->playerId;
}

void ReportDownloadError(int command, int result)
{
    u16 error[2];
    if (result != 2 && result != 0) {
        error[0] = command;
        error[1] = result;
        Session->event(255, error);
    }
}
