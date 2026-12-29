#include "nitro/mi.h"
#include "arm9/cache.h"
#include "radio_work.h"
#include "download_list.h"

static unsigned char GameInfo[128];

static int RadioReceiveSize(void);
static int RadioSendSize(void);
static int CheckParentTiming(const struct RadioConfig *config);

int SetRadioGameInfo(RadioCallback callback, const void *info, u16 size, u32 group,
                     u16 session, u16 attr, unsigned char flags)
{
    int result = CheckRadioState(2, 7, 9);
    if (result)
        return result;
    if (!info)
        return 6;
    if (size > 112)
        return 6;
    MIi_CpuCopy32(info, GameInfo, size);
    CleanDataCacheRange(GameInfo, size);
    RegisterRadioCallback(24, callback);
    result = SendRadioCommand(24, 6, GameInfo, size, group, session, attr, flags);
    return result ? result : 2;
}

int SetRadioParameters(RadioCallback callback, u16 mask, u16 value, u16 count)
{
    int result = CheckRadioReady();
    if (result)
        return result;
    RegisterRadioCallback(29, callback);
    result = SendRadioCommand(29, 3, mask, value, count);
    return result ? result : 2;
}

int StartRadioTransfer(RadioCallback callback, void *receive, u16 receiveSize, void *send,
                       u16 sendSize, u16 frequency, u16 retryCount, int useSendMask, int singlePacket,
                       int option3, int option4)
{
    struct RadioWork *work = GetRadioWork();
    int result = CheckRadioState(2, 7, 8);
    if (result)
        return result;
    InvalidateDataCacheRange(&work->status->transferring, 4);
    if (work->status->transferring == 1)
        return 3;
    if (receiveSize < RadioReceiveSize())
        return 6;
    if (receiveSize & 63)
        return 6;
    if (sendSize < RadioSendSize())
        return 6;
    if (sendSize & 31)
        return 6;
    RegisterRadioCallback(14, callback);
    /* Only the receive buffer is split into two halves.
     * 接收缓冲区分成两半，发送缓冲区按完整长度上报。 */
    result = SendRadioCommand(14, 10, receive, receiveSize / 2, send, (u32)sendSize,
                              frequency, retryCount, useSendMask, singlePacket, option3, option4);
    return result ? result : 2;
}

int SetRadioDataWithArg(RadioCallback callback, void *arg, void *packet, u16 size,
                        u16 mask, u16 port, u16 priority)
{
    u16 limit, receivers = 1;
    struct RadioWork *work = GetRadioWork();
    int result = CheckRadioState(2, 9, 10);
    int parent;
    if (result)
        return result;
    InvalidateDataCacheRange(&work->status->sendSize, 2);
    limit = work->status->sendSize;
    InvalidateDataCacheRange(&work->status->playerId, 2);
    parent = work->status->playerId == 0 ? 1 : 0;
    if (parent == 1) {
        InvalidateDataCacheRange(&work->status->connectedMask, 2);
        receivers = work->status->connectedMask;
        InvalidateDataCacheRange(&work->status->sendMask, 2);
    }
    if (!packet)
        return 6;
    if (!receivers)
        return 7;
    if (size + (parent ? 4 : 2) > limit)
        return 6;
    CleanDataCacheRange(packet, size);
    result = SendRadioCommand(15, 7, packet, size, mask, port, priority, callback, arg);
    return result ? result : 2;
}

int SetRadioData(RadioCallback callback, void *packet, u16 size, u16 mask, u16 port, u16 priority)
{
    return SetRadioDataWithArg(callback, 0, packet, size, mask, port, priority);
}

int EndRadioTransfer(RadioCallback callback)
{
    struct RadioWork *work = GetRadioWork();
    int result = CheckRadioState(2, 9, 10);
    if (result)
        return result;
    InvalidateDataCacheRange(&work->status->transferring, 4);
    if (!work->status->transferring)
        return 3;
    RegisterRadioCallback(16, callback);
    result = SendRadioCommand(16, 0);
    return result ? result : 2;
}

int InitRadio(void *memory, RadioCallback callback, u16 dma)
{
    struct RadioWork *work;
    int result = PrepareRadio(memory, dma);
    if (result)
        return result;
    RegisterRadioCallback(0, callback);
    work = GetRadioWork();
    result = SendRadioCommand(0, 3, work->system, work->status, work->response);
    return result ? result : 2;
}

int StopRadio(RadioCallback callback)
{
    int result = CheckRadioReady();
    if (result)
        return result;
    RegisterRadioCallback(1, callback);
    result = SendRadioCommand(1, 0);
    return result ? result : 2;
}

int EndRadio(RadioCallback callback)
{
    int result = CheckRadioState(1, 2);
    if (result)
        return result;
    RegisterRadioCallback(2, callback);
    result = SendRadioCommand(2, 0);
    return result ? result : 2;
}

int SetRadioConfig(RadioCallback callback, const struct RadioConfig *config)
{
    int result = CheckRadioState(1, 2);
    if (result)
        return result;
    if (!config)
        return 6;
    if (config->gameInfoSize && !config->gameInfo)
        return 6;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum { MAX_FRAME_BYTES = 510 };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { MAX_FRAME_BYTES = 508 };
#endif
    if (config->parentSize + (config->field12 ? 42 : 0) > MAX_FRAME_BYTES ||
        config->childSize + (config->field12 ? 6 : 0) > MAX_FRAME_BYTES)
        return 6;
    /* The caller still submits the parameters if this timing check fails.
     * 时序检查的返回值在此处被忽略，随后照常提交参数。 */
    CheckParentTiming(config);
    RegisterRadioCallback(7, callback);
    CleanDataCacheRange(config, sizeof(*config));
    if (config->gameInfoSize)
        CleanDataCacheRange(config->gameInfo, config->gameInfoSize);
    result = SendRadioCommand(7, 1, config);
    return result ? result : 2;
}

static int CheckParentTiming(const struct RadioConfig *config)
{
    int time;
    if (config->gameInfoSize > 112)
        return 0;
    if (config->beaconPeriod < 10 || config->beaconPeriod > 1000)
        return 0;
    if (config->channel < 1 || config->channel > 14)
        return 0;
    time = 330 + 4 * (config->parentSize + 38)
         + config->capacity * (112 + 4 * (config->childSize + 32));
    return time <= 5600 ? 1 : 0;
}

int StartRadioParent(RadioCallback callback)
{
    int result = CheckRadioState(1, 2);
    if (result)
        return result;
    RegisterRadioCallback(8, callback);
    result = SendRadioCommand(8, 0);
    return result ? result : 2;
}

int EndRadioParent(RadioCallback callback)
{
    int result = CheckRadioState(1, 7);
    if (result)
        return result;
    RegisterRadioCallback(9, callback);
    result = SendRadioCommand(9, 0);
    return result ? result : 2;
}

int RequestScan(RadioCallback callback, struct ScanParameters *params)
{
    struct ScanRequest *request;
    int result = CheckRadioState(3, 2, 3, 5);
    if (result)
        return result;
    if (!params)
        return 6;
    if (!params->result)
        return 6;
    if (params->channel < 1 || params->channel > 14)
        return 6;
    CleanDataCacheRange(params, sizeof(*params));
    RegisterRadioCallback(10, callback);
    request = (void *)GetRadioWork()->request;
    request->command = 10;
    request->channel = params->channel;
    request->result = params->result;
    request->period = params->period;
    request->bssid[0] = params->bssid[0];
    request->bssid[1] = params->bssid[1];
    request->bssid[2] = params->bssid[2];
    result = SendRadioCommand(10, 0);
    return result ? result : 2;
}

int EndRadioScan(RadioCallback callback)
{
    int result = CheckRadioState(1, 5);
    if (result)
        return result;
    RegisterRadioCallback(11, callback);
    result = SendRadioCommand(11, 0);
    return result ? result : 2;
}

int RequestRadioConnection(RadioCallback callback, const struct ScanDescriptor *host, const void *ssid)
{
    struct ConnectRequest *request;
    int result = CheckRadioState(1, 2);
    if (result)
        return result;
    if (!host)
        return 6;
    CleanDataCacheRange(host, sizeof(*host));
    RegisterRadioCallback(12, callback);
    request = (void *)GetRadioWork()->request;
    request->command = 12;
    request->host = host;
    if (ssid)
        MI_CpuCopy8(ssid, request->ssid, sizeof(request->ssid));
    else
        MI_CpuFill8(request->ssid, 0, sizeof(request->ssid));
    result = SendRadioCommand(12, 0);
    return result ? result : 2;
}

int DisconnectRadio(RadioCallback callback, u16 player)
{
    struct RadioWork *work = GetRadioWork();
    int result = CheckRadioState(5, 7, 9, 8, 10, 11);
    if (result)
        return result;
    if (work->status->state == 7 || work->status->state == 9) {
        if (player < 1 || player > 15)
            return 6;
        InvalidateDataCacheRange(&work->status->connectedMask, 2);
        if (!(work->status->connectedMask & (1 << player)))
            return 7;
    } else if (player != 0) {
        return 6;
    }
    RegisterRadioCallback(13, callback);
    result = SendRadioCommand(13, 1, 1 << player);
    return result ? result : 2;
}

int SetRadioCallback(RadioCallback callback)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    int result = CheckRadioInit();
    if (result) {
        Arm9RestoreIrqMask(mask);
        return result;
    }
    GetRadioWork()->indication = callback;
    Arm9RestoreIrqMask(mask);
    return 0;
}

int SetPortCallback(u16 port, RadioCallback callback, void *arg)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    int result = CheckRadioInit();
    if (result) {
        Arm9RestoreIrqMask(mask);
        return result;
    }
    struct RadioWork *work = GetRadioWork();
    work->ports[port] = callback;
    work->portArgs[port] = arg;
    Arm9RestoreIrqMask(mask);
    return 0;
}

int ReadRadioStatus(void *status)
{
    struct RadioWork *work = GetRadioWork();
    int result = CheckRadioInit();
    if (result)
        return result;
    if (!status)
        return 6;
    InvalidateDataCacheRange(work->status, sizeof(*work->status));
    MIi_CpuCopyFast(work->status, status, sizeof(*work->status));
    return 0;
}

static int RadioSendSize(void)
{
    struct RadioWork *work = GetRadioWork();
    if (CheckRadioState(2, 7, 8))
        return 0;
    InvalidateDataCacheRange(&work->status->transferring, 4);
    if (work->status->transferring == 1)
        return 0;
    InvalidateDataCacheRange(&work->status->sendSize, 4);
    return (work->status->sendSize + 31) & ~31;
}

static int RadioReceiveSize(void)
{
    int parent, size;
    struct RadioWork *work = GetRadioWork();
    if (CheckRadioState(2, 7, 8))
        return 0;
    InvalidateDataCacheRange(&work->status->transferring, 4);
    if (work->status->transferring == 1)
        return 0;
    InvalidateDataCacheRange(&work->status->playerId, 2);
    parent = work->status->playerId == 0 ? 1 : 0;
    InvalidateDataCacheRange(&work->status->receiveSize, 2);
    size = work->status->receiveSize;
    if (parent == 1) {
        InvalidateDataCacheRange(&work->status->config.capacity, 2);
        return (((size + 12) * work->status->config.capacity + 41) & ~31) * 2;
    }
    return ((size + 81) & ~31) * 2;
}

u16 GetAllowedChannels(void)
{
    struct RadioWork *work = GetRadioWork();
    if (CheckRadioReady())
        return 0;
    InvalidateDataCacheRange(&work->status->channels, 2);
    return work->status->channels;
}

int GetConnectionSignal(void)
{
    struct RadioWork *work = GetRadioWork();
    if (CheckRadioInit())
        return 0;
    InvalidateDataCacheRange(&work->status->state, 2);
    switch (work->status->state) {
    case 9:
    #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        /* A parent with no connected children has no signal sample to show.
         * 父机没有连接中的子机时，信号强度显示为零。 */
        InvalidateDataCacheRange(&work->status->connectedMask, 2);
        if (!work->status->connectedMask)
            return 0;
    #endif
    case 10:
    case 11:
        InvalidateDataCacheRange(&work->status->signal, 2);
        return work->status->signal;
    }
    return 0;
}
