#include "nitro/mi.h"
#include "download_transfer.h"
#include "layout.h"
#include "boot_channel.h"

#define DOWNLOAD_AREA ((void *)0x02000000)
#define STAGING_AREA ((void *)0x022c0000)
#define CARD_HEADER ((void *)0x027ffe00)

/* The high nibble is the player ID. Preserve the profile color below it.
 * 高四位记录玩家编号，写入时保留低四位的个人颜色。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define SET_PLAYER_ID(profile, value) ((profile).id = (value))
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define SET_PLAYER_ID(profile, id) \
    (*(unsigned char *)&(profile) = (*(unsigned char *)&(profile) & ~0xf0) | (((id) & 15) << 4))
#endif

u16 RadioDma;
struct DownloadTransfer *DownloadTransfer;

struct RequestPacket {
    unsigned char type, reserved;
    union {
        struct {
            unsigned char index, payload[17];
        } join;
        struct {
            u16 block;
            unsigned char data[16];
        } progress;
    } body;
};

struct ResponsePacket {
    unsigned char type, reserved;
    u16 fileId, block;
};

struct JoinRequest {
    u32 group;
    struct DownloadPlayer player;
    unsigned char fileId;
};

struct ReceivedPacket {
    unsigned char reserved[12];
    const unsigned char *data;
};

unsigned char CopyRequestFragment(void *dst, const void *src);
unsigned char *EncodeDownloadPacket(const struct RequestPacket *packet, unsigned char *dst);
int ConnectDownloadHost(const struct ScanDescriptor *host);

void SetDownloadStateAndNotify(int state, void *data);
int SendJoinRequest(unsigned char fileId, u32 group);

u16 GetDownloadPlayerId(void);
int FinishDownloadSession(void);
const unsigned char *DecodeDownloadPacket(struct ResponsePacket *packet, const unsigned char *src);
void NotifyDownloadError(u16 code);
int HasDownloadBlock(int block);
void MarkDownloadBlock(int block);
u16 RemainingDownloadBlocks(void);

void NotifyDownloadScan(int event, struct DownloadHost *data, int slot);
int RestartDownloadScan(void);
void RequestNextDownloadPacket(void);
void ClearDownloadMemory(void);

void NotifyDownloadUi(int event, void *data);
void ReceiveDownloadPacket(const struct ReceivedPacket *input);
u16 FindMissingBlock(void);

int SelectDownloadHost(int slot)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    const struct DownloadScan *scan = GetLiveDownloadScan();
    unsigned char fileId = scan->hosts[slot].fileId;
    int result;

    DownloadTransfer->slot = slot;
    DownloadTransfer->fileId = fileId;
    DownloadTransfer->lastBlock = -1;
    MIi_CpuCopy16(&scan->hosts[slot].scan, &DownloadTransfer->scan, sizeof(DownloadTransfer->scan));
    result = ConnectDownloadHost(&DownloadTransfer->scan);
    Arm9RestoreIrqMask(mask);
    return result;
}

int SendJoinRequest(unsigned char fileId, u32 group)
{
    struct RequestPacket packet;
    struct JoinRequest request;

    request.group = group;
    /* Only the color, length and ten name characters come from the profile.
     * 只从个人资料复制颜色、名字长度和十个字符，末尾半字另填。 */
    MI_CpuCopy8(&DownloadTransfer->request, &request.player, sizeof(DownloadTransfer->request));
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    request.player.padding = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    request.player.padding = 2;
#endif
    request.fileId = fileId;
    packet.type = 7;
    packet.body.join.index = CopyRequestFragment(packet.body.join.payload, &request);
    return !EncodeDownloadPacket(&packet, DownloadTransfer->workspace)
        ? 21 : SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
}

void SetDownloadCallback(DownloadNotification callback)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();
    DownloadTransfer->callback = callback;
    Arm9RestoreIrqMask(mask);
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int GetDownloadState(void)
{
    if (DownloadTransfer)
        return DownloadTransfer->state;
    return 0;
}
#endif

/* Accept a reply once. The next data packet advances state 7 to 8.
 * 只确认一次回复，由后续数据包触发状态 7 到 8 的转换。 */
int AcceptDownloadReply(void)
{
    int accepted = 0;
    u32 mask = Arm9DisableIrqReturnPriorMask();
    if (DownloadTransfer && DownloadTransfer->state == 7 && !DownloadTransfer->acceptData) {
        accepted = 1;
        DownloadTransfer->acceptData = 1;
    }
    Arm9RestoreIrqMask(mask);
    return accepted;
}

void SetDownloadStateAndNotify(int state, void *data)
{
    DownloadTransfer->state = state;
    NotifyDownloadUi(state, data);
}

void NotifyDownloadUi(int event, void *data)
{
    if (DownloadTransfer->callback)
        DownloadTransfer->callback(event, data);
}

void HandleDownloadEvent(int event, void *arg)
{
    switch (event) {
    case 21:
        SetDownloadStateAndNotify(1, arg);
        break;
    case 4:
        UpdateDownloadScan(NotifyDownloadScan, ((u16 *)arg)[9]);
        /* Fall through. / 继续更新扫描列表。 */
    case 5:
        ExpireDownloadHosts(NotifyDownloadScan, event);
        break;
    case 6:
        SetDownloadStateAndNotify(2, arg);
        break;
    case 9:
        ReceiveDownloadPacket(arg);
        break;
    case 25:
        RequestNextDownloadPacket();
        break;
    case 17:
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        if (DownloadTransfer->state == 10) {
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (DownloadTransfer->state == 10 && DownloadTransfer->finishRequested == 1) {
    #endif
            MIi_CpuCopy16(&DownloadTransfer->reply, DOWNLOAD_REPLY, sizeof(DownloadTransfer->reply));
            MIi_CpuCopy16(&DownloadTransfer->scan, DOWNLOAD_INFO, sizeof(BOOT_PARAMETERS->scan));
            SetDownloadStateAndNotify(11, 0);
        } else {
            SetDownloadStateAndNotify(12, 0);
            SET_PLAYER_ID(DownloadTransfer->request, 0);
            ClearDownloadMemory();
            DownloadTransfer->state = 0;
        }
        break;
    case 11:
        SetDownloadStateAndNotify(3, arg);
        RemoveDownloadHost(DownloadTransfer->slot);
        DownloadTransfer->slot = 0;
        RestartDownloadScan();
        FinishDownloadSession();
        break;
    case 10:
        SetDownloadStateAndNotify(4, arg);
        RestartDownloadScan();
        FinishDownloadSession();
        break;
    case 255:
        switch (((u16 *)arg)[1]) {
        case 1: case 4: case 5: case 6: case 8:
        case 9:
            NotifyDownloadError(9);
            break;
        case 0: case 2: case 3: case 7:
        case 10: case 11: case 12: case 13: case 14: case 15:
        default:
            NotifyDownloadError(8);
            break;
        }
        break;
    case 256:
        switch (((u16 *)arg)[0]) {
        case 0: case 7: case 8: case 13: case 14:
        case 15: case 17: case 18: case 21: case 25:
        case 29:
            NotifyDownloadError(9);
            break;
        case 1: case 2: case 3: case 4: case 5:
        case 6: case 9: case 10: case 11: case 12:
        case 16: case 19: case 20: case 22: case 23:
        case 24: case 26: case 27: case 28:
        default:
            NotifyDownloadError(8);
            break;
        }
        break;
    }
    if (event == 17) {
        volatile u16 zero = 0;
        MIi_CpuClear16(zero, DownloadTransfer, sizeof(*DownloadTransfer));
        DownloadTransfer = 0;
    }
}

void ReceiveDownloadPacket(const struct ReceivedPacket *input)
{
    struct DownloadTransfer *transfer = DownloadTransfer;
    struct ResponsePacket packet;
    const unsigned char *payload;

    GetDownloadPlayerId();
    payload = DecodeDownloadPacket(&packet, input->data);
    switch (packet.type) {
    case 1:
        if (transfer->state == 2)
            SetDownloadStateAndNotify(5, 0);
        break;
    case 2:
        if (transfer->state == 5)
            SetDownloadStateAndNotify(6, 0);
        break;
    case 6:
        if (transfer->state == 5)
            SetDownloadStateAndNotify(14, 0);
        break;
    case 3:
        if (transfer->state != 5)
            break;
        MI_CpuCopy8(payload, &transfer->reply, sizeof(transfer->reply));
        if (!BuildDownloadBlockTable(&transfer->blockTable, &transfer->reply)) {
            NotifyDownloadError(3);
            return;
        }
        SET_PLAYER_ID(transfer->request, (unsigned char)GetDownloadPlayerId());
        transfer->blockCount = GetDownloadBlockCount(&transfer->blockTable);
        SetDownloadStateAndNotify(7, &transfer->reply);
        break;
    case 4: {
        struct DownloadBlock block;

        if (transfer->state == 7 && transfer->acceptData == 1) {
            SetDownloadStateAndNotify(8, 0);
            transfer->acceptData = 0;
        }
        if (transfer->state != 8)
            break;
        if (!transfer->blockCount || transfer->blockCount >= 0x3000) {
            NotifyDownloadError(5);
            return;
        }
        if (packet.block < transfer->blockCount &&
            GetDownloadBlock(&block, &transfer->blockTable, packet.block, &transfer->reply) == 1) {
            if (packet.fileId == transfer->fileId) {
                if (IsDownloadBuffer(block.segment, block.address, block.size) == 1) {
                    /* Count each block once, even after a repeated request.
                     * 重复包不会再次写入，也不增加计数。 */
                    if (!HasDownloadBlock(packet.block)) {
                        MI_CpuCopy8(payload, block.address, block.size);
                    #if FW_REGION == INTL && FW_INTL_VERSION < 3
                        transfer->receivedBlocks++;
                    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                        transfer->receivedBlocks = transfer->receivedBlocks + 1;
                    #endif
                        MarkDownloadBlock(packet.block);
                    }
                } else {
                    NotifyDownloadError(7);
                }
            } else {
                NotifyDownloadError(6);
            }
        } else {
            NotifyDownloadError(4);
        }

        if (!RemainingDownloadBlocks())
            SetDownloadStateAndNotify(9, 0);
        break;
    }
    case 5:
        if (transfer->state == 9)
            SetDownloadStateAndNotify(10, 0);
        else if (transfer->state == 10) {
        #if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            /* A second type-5 message authorizes the handoff after shutdown.
             * 再次收到类型 5 的消息后，关闭通信时才交接下载数据。 */
            transfer->finishRequested = 1;
        #endif
            FinishDownloadSession();
        }
        break;
    }
}

void RequestNextDownloadPacket(void)
{
    struct RequestPacket packet;
    const struct DownloadScan *scan;

    switch (DownloadTransfer->state) {
    default:
        packet.type = 0;
        EncodeDownloadPacket(&packet, DownloadTransfer->workspace);
        SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
        break;
    case 5:
        scan = GetLiveDownloadScan();
        SendJoinRequest(DownloadTransfer->fileId, scan->hosts[DownloadTransfer->slot].group);
        break;
    case 7:
        packet.type = 8;
        EncodeDownloadPacket(&packet, DownloadTransfer->workspace);
        SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
        break;
    case 8:
        packet.type = 9;
        packet.body.progress.block = FindMissingBlock();
        MI_CpuFill8(packet.body.progress.data, 0, DownloadTransfer->fragmentSize);
        packet.body.progress.data[0] = DownloadTransfer->receivedBlocks;
        packet.body.progress.data[1] = (DownloadTransfer->receivedBlocks & 0xff00) >> 8;
        EncodeDownloadPacket(&packet, DownloadTransfer->workspace);
        SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
        break;
    case 9:
        packet.type = 10;
        EncodeDownloadPacket(&packet, DownloadTransfer->workspace);
        SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
        break;
    case 10:
        packet.type = 11;
        EncodeDownloadPacket(&packet, DownloadTransfer->workspace);
        SendDownloadPacket(8, 0xffff, DownloadTransfer->workspace);
        break;
    }
}

void NotifyDownloadScan(int event, struct DownloadHost *data, int slot)
{
    switch (event) {
    case 1:
        NotifyDownloadUi(15, data);
        break;
    case 2:
        NotifyDownloadUi(16, data);
        break;
    case 3:
        NotifyDownloadUi(17, data);
        break;
    case 4:
        NotifyDownloadUi(18, data);
        break;
    }
}

int HasDownloadBlock(int block)
{
    return (DownloadTransfer->received[block >> 3] & (1 << (block & 7))) != 0;
}

void MarkDownloadBlock(int block)
{
    unsigned char *byte = (unsigned char *)DownloadTransfer + (block >> 3);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    byte[OFFSET(DownloadTransfer, received)] |= 1 << (block & 7);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    byte[OFFSET(DownloadTransfer, received)] = byte[OFFSET(DownloadTransfer, received)] | (1 << (block & 7));
#endif
    DownloadTransfer->lastBlock = block;
}

u16 RemainingDownloadBlocks(void)
{
    return DownloadTransfer->blockCount - DownloadTransfer->receivedBlocks;
}

u16 FindMissingBlock(void)
{
    int block, tries = 0;

    block = DownloadTransfer->lastBlock + 1;

    /* Limit the search per request. The next pass resumes from the saved index.
     * 每次请求限制查找次数，超过上限就记下位置。 */
    for (;;) {
        if (block > -1 && block < DownloadTransfer->blockCount) {
            if (!HasDownloadBlock(block))
                return block;
            block++;
        } else {
            block = 0;
        }
        if (DownloadTransfer->lastBlock == block)
            return DownloadTransfer->blockCount;
        if (++tries > 1000)
            break;
    }
    DownloadTransfer->lastBlock = block;
    return block;
}

void ClearDownloadMemory(void)
{
    volatile u32 zero1 = 0;
#if FW_REGION == INTL
    MIi_CpuClearFast(zero1, DOWNLOAD_AREA, 0x2c0000);
#elif FW_REGION == IQUE || FW_REGION == KOR
    MIi_CpuClearFast(zero1, DOWNLOAD_AREA, 0x280000);
#endif
    volatile u32 zero2 = 0;
    MIi_CpuClearFast(zero2, STAGING_AREA, 0x40000);
    volatile u16 zero3 = 0;
    MIi_CpuClear16(zero3, DOWNLOAD_INFO, 0x124);
    volatile u16 zero4 = 0;
    MIi_CpuClear16(zero4, CARD_HEADER, 0x160);
}

void NotifyDownloadError(u16 code)
{
    u16 error = code;
    NotifyDownloadUi(19, &error);
}

unsigned char CopyRequestFragment(void *dst, const void *src)
{
    DownloadTransfer->fragment =
        (DownloadTransfer->fragment + 1) % DownloadTransfer->fragmentCount;
    MI_CpuCopy8((const unsigned char *)src + DownloadTransfer->fragment * DownloadTransfer->fragmentSize,
              dst, DownloadTransfer->fragmentSize);
    return DownloadTransfer->fragment;
}

unsigned char *EncodeDownloadPacket(const struct RequestPacket *packet, unsigned char *dst)
{
    *dst++ = packet->type;
    switch (packet->type) {
    case 7:
        *dst++ = packet->body.join.index;
        if (packet->body.join.index > DownloadTransfer->fragmentCount)
            return 0;
        MI_CpuCopy8(packet->body.join.payload, dst, DownloadTransfer->fragmentSize);
        dst += DownloadTransfer->fragmentSize;
        break;
    case 9:
        *dst++ = packet->body.progress.block;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        *dst++ = (packet->body.progress.block & 0xff00) >> 8;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        {
            unsigned char *next = dst + 1;
            *dst = (packet->body.progress.block & 0xff00) >> 8;
            dst = next;
        }
    #endif
        MI_CpuCopy8(packet->body.progress.data, dst, DownloadTransfer->fragmentSize);
        dst += DownloadTransfer->fragmentSize;
        break;
    case 8:
    case 10:
    case 11:
        break;
    default:
        return 0;
    }
    return dst;
}

const unsigned char *DecodeDownloadPacket(struct ResponsePacket *packet, const unsigned char *src)
{
    packet->type = *src++;
    switch (packet->type) {
    case 4:
        packet->fileId = *src++;

    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        packet->fileId |= *src++ << 8;
        packet->block = *src++;
        packet->block |= *src++ << 8;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        packet->fileId = packet->fileId | (*src++ << 8);
        packet->block = *src++;
        packet->block = packet->block | (*src++ << 8);
    #endif

        break;
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
        break;
    default:
        return 0;
    }
    return src;
}
