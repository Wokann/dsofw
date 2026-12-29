#include "nitro/mi.h"
#include "arm9/cache.h"
#include "text_chars.h"
#include "byte_memory.h"
#include "messages.h"
#include "chat_members.h"
#include "chat_sound.h"
#include "input.h"
#include "pictochat.h"
#include "rtc.h"
#include "user_settings.h"
#include "room_wireless.h"
#include "utf16.h"

enum { PEER_LIMIT = 16, BUFFER_BYTES = 0x4000, CHAT_PROTOCOL = 3 };
enum { FREE, PENDING, READY };
enum { JOIN, REPLY, DRAWING };

struct ChatPeer {
    struct ChatAddress address;
    struct ChatProfile profile;
    int state;
};

struct ChatHeader {
    u8 protocol, type;
    struct ChatAddress sender;
};

/* The drawing starts 28 bytes after the packet header.
 * 公共头之后有 26 字节音效和 2 字节保留区，随后才是笔迹。 */
enum {
    DRAWING_PREFIX = sizeof(struct ChatEffect) + sizeof(u16),
    PIXEL_OFFSET = sizeof(struct ChatHeader) + DRAWING_PREFIX
};

struct Drawing {
    struct ChatEffect effect;
    u16 reserved;
    u8 pixels[BUFFER_BYTES - PIXEL_OFFSET];
};

struct ChatPacket {
    struct ChatHeader header;
    union {
        struct ChatProfile profile;
        struct Drawing drawing;
    };
};

#if FW_REGION == INTL
    int JoinStatus;
    volatile int ChatReceivedBytes;
    struct ChatAddress RoomAddresses[PEER_LIMIT];
    struct ChatPeer ChatPeers[PEER_LIMIT];
    u32 ChatSendBuffer[BUFFER_BYTES / sizeof(u32)];
    struct ChatPacket ChatReceiveBuffer[1];
#elif FW_REGION == IQUE || FW_REGION == KOR
    struct ChatPacket *ChatReceiveBuffer;
    u32 *ChatSendBuffer;
    struct ChatPeer *ChatPeers;
    struct ChatAddress *RoomAddresses;
    volatile int ChatReceivedBytes;
    int JoinStatus;
    void CleanEntireDataCacheByIndex(void);
#endif

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void StartVibration(int pattern, int playOnce);
void ReadCurrentDate(struct Date *date);

struct ChatPeer *FindChatPeer(const struct ChatAddress *address);
struct ChatPeer *FreePeerSlot(void);
void StoreChatProfile(const struct ChatAddress *address, const struct ChatProfile *profile, int joining);
int SameStation(const struct ChatAddress *left, const struct ChatAddress *right);
void InitChatPacket(struct ChatPacket *packet);

static inline void ClearPacket(struct ChatPacket *packet)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, packet, sizeof(*packet));
}

void *AllocAlignedUiMemory(int size, int alignment);
void FreeUiMemory(void *block);

void ProcessChatPacket(void);
void UpdateJoinStatus(void);
void AnnounceChatJoin(void);
void CheckDepartedPeers(void);
void ReplyToNewPeers(void);
void ReceiveChatPacket(int source, const void *data, int size);
void FormatChatText(u16 *out, unsigned room, const u16 *name, int message);

static inline void ClearPeerList(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, ChatPeers, PEER_LIMIT * sizeof(*ChatPeers));
}

void FormatRoomJoin(u16 *text, unsigned room, const u16 *name)
{
    FormatChatText(text, room, name, 8);
}

void FormatRoomExit(u16 *text, unsigned room, const u16 *name)
{
    FormatChatText(text, room, name, 9);
}

void FormatChatBirthday(u16 *text, const u16 *name)
{
    FormatChatText(text, 0, name, 6);
}

void FormatRoomNotice(u16 *text, unsigned room)
{
    FormatChatText(text, room, 0, 60);
}

/* Each language uses ∩ for the nickname and ⊿ for the room icon.
 * 各语言的消息用 ∩ 标记昵称位置，用 ⊿ 标记房间图标位置。 */
void FormatChatText(u16 *out, unsigned room, const u16 *name, int message)
{
    const u16 *text = GetMessage(message);
    const u16 *suffix = Utf16StrChr(text, TEXT_NICKNAME);
    u16 *mark;
    Utf16StrCpy(out, text);
    if (name) {
        mark = Utf16StrChr(out, TEXT_NICKNAME);
        if (mark)
            Utf16StrCpy(mark, name);
        Utf16StrCat(out, suffix + 1);
    }
    mark = Utf16StrChr(out, TEXT_ROOM);
    while (mark) {
        *mark = TEXT_ROOM_ICON_BASE + room;
        mark = Utf16StrChr(mark + 1, TEXT_ROOM);
    }
}

#if FW_REGION == IQUE || FW_REGION == KOR
static inline void ClearRoomAddresses(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, RoomAddresses, PEER_LIMIT * sizeof(*RoomAddresses));
}
#endif

void InitChatNetwork(void)
{
#if FW_REGION == IQUE || FW_REGION == KOR
    ChatPeers = AllocAlignedUiMemory(PEER_LIMIT * sizeof(*ChatPeers), 4);
    ChatSendBuffer = AllocAlignedUiMemory(BUFFER_BYTES, 4);
    ChatReceiveBuffer = AllocAlignedUiMemory(sizeof(*ChatReceiveBuffer), 4);
    RoomAddresses = AllocAlignedUiMemory(PEER_LIMIT * sizeof(*RoomAddresses), 4);
    ClearPacket((struct ChatPacket *)ChatSendBuffer);
    ClearPacket(ChatReceiveBuffer);
    ClearRoomAddresses();
    CleanEntireDataCacheByIndex();
#endif

    InitRoomWireless(2, AllocAlignedUiMemory, FreeUiMemory);
    SetRoomReceiveHandler(ReceiveChatPacket);
    ChatReceivedBytes = 0;
    JoinStatus = FREE;
    ClearPeerList();
}

void FinishRoomExit(int leaving)
{
    ChatReceivedBytes = 0;
    JoinStatus = FREE;
    if (leaving)
        DisconnectRoom();
    ClearPeerList();
}

void UpdateChatNetwork(void)
{
    ProcessChatPacket();
    UpdateJoinStatus();
    AnnounceChatJoin();
    CheckDepartedPeers();
    ReplyToNewPeers();
    GetRoomNetworkState();
}

int GetChatExitAction(void)
{
    switch (GetRoomNetworkState()) {
    case ROOM_ERROR: case ROOM_REJECTED: return 1;
    case ROOM_FAILED: return 2;
    default: return 0;
    }
}

void QueueChatMessage(const u8 *pixels, unsigned size)
{
    if (CanQueueRoomPacket()) {
        struct ChatPacket *packet = (struct ChatPacket *)ChatSendBuffer;
        ClearPacket(packet);
        InitChatPacket(packet);
        packet->header.type = DRAWING;
        MI_CpuCopy8(&ChatPresets.normal, &packet->drawing.effect, sizeof(struct ChatEffect));
        if (KeysHeld(KEY_L)) {
            if (KeysHeld(KEY_UP))
                MI_CpuCopy8(&ChatPresets.up, &packet->drawing.effect, sizeof(struct ChatEffect));
            else if (KeysHeld(KEY_LEFT))
                MI_CpuCopy8(&ChatPresets.left, &packet->drawing.effect, sizeof(struct ChatEffect));
            else if (KeysHeld(KEY_DOWN))
                MI_CpuCopy8(&ChatPresets.down, &packet->drawing.effect, sizeof(struct ChatEffect));
            else if (KeysHeld(KEY_RIGHT))
                MI_CpuCopy8(&ChatPresets.right, &packet->drawing.effect, sizeof(struct ChatEffect));
        }
        MI_CpuCopy8(pixels, packet->drawing.pixels, size);
        CleanDataCacheRange(ChatSendBuffer, sizeof(*packet));
        QueueRoomPacket(ChatSendBuffer, size + PIXEL_OFFSET);
    }
}

int CanSendChatMessage(void)
{
    if (GetRoomNetworkState() == 6 || GetRoomNetworkState() == 7)
        return CanQueueRoomPacket();
    if (GetRoomNetworkState() == 3 || GetRoomNetworkState() == 4 || GetRoomNetworkState() == 5 ||
        GetRoomNetworkState() == 8 || GetRoomNetworkState() == 2)
        return 1;
    return 0;
}

void RequestChatJoin(void)
{
    JoinStatus = PENDING;
}

int GetRoomIconIndex(int value)
{
    switch (value) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 3;
    case 5: return 0;
    default: return 0;
    }
}

struct ChatPeer *GetChatPeer(int index)
{
    return &ChatPeers[index];
}

const struct ChatProfile *GetPeerProfile(struct ChatPeer *peer)
{
    if (peer->state == READY && !SameStation(GetStationAddress(), &peer->address))
        return &peer->profile;
    return 0;
}

void ShowLocalJoin(void)
{
    struct Date date;
    u16 text[128];
    FormatRoomJoin(text, *GetRoomSelection(), CopyUserName());
    DrawRoomMessage(text, 16);
    ReadCurrentDate(&date);
    const struct Birthday *birthday = &USER_SETTINGS->profile.birthday;
    if (date.month == birthday->month && date.day == birthday->day) {
        FormatChatBirthday(text, CopyUserName());
        DrawRoomMessage(text, 18);
    }
}

void ReceiveChatJoin(const struct ChatAddress *address, const struct ChatProfile *profile)
{
    StoreChatProfile(address, profile, 1);
    ClearPacket(ChatReceiveBuffer);
}

void ReceiveChatReply(const struct ChatAddress *address, const struct ChatProfile *profile)
{
    StoreChatProfile(address, profile, 0);
    ClearPacket(ChatReceiveBuffer);
}

void ReceiveChatDrawing(const struct ChatAddress *address, const struct Drawing *drawing, int size)
{
    int bytes = size - DRAWING_PREFIX;
    if (!SameStation(address, GetStationAddress())) {
        struct ChatPeer *peer = FindChatPeer(address);
        if (peer) {
            PlayReceivedEffect(&drawing->effect);
            AppendHistoryMessage(drawing->pixels, bytes, peer->profile.color, peer->profile.name);
            StartVibration(1, 1);
        }
    }
    ClearPacket(ChatReceiveBuffer);
}

void ProcessChatPacket(void)
{
    struct ChatPacket *packet = ChatReceiveBuffer;
    /* The receive callback publishes the length after copying the packet.
     * 接收回调先复制数据，再写入长度。处理完毕后将长度清零。 */
    if (ChatReceivedBytes) {
        if (packet->header.protocol == CHAT_PROTOCOL) {
            switch (packet->header.type) {
            case JOIN: ReceiveChatJoin(&packet->header.sender, &packet->profile); break;
            case REPLY: ReceiveChatReply(&packet->header.sender, &packet->profile); break;
            case DRAWING:
                ReceiveChatDrawing(&packet->header.sender, &packet->drawing, ChatReceivedBytes - sizeof(packet->header));
                break;
            }
        }
        ChatReceivedBytes = 0;
    }
}

int SendChatProfile(int joining)
{
    if (CanQueueRoomPacket()) {
        struct ChatPacket *packet = (struct ChatPacket *)ChatSendBuffer;
        ClearPacket(packet);
        InitChatPacket(packet);
        packet->header.type = joining ? JOIN : REPLY;
        Utf16StrNCpy(packet->profile.name, CopyUserName(), 10);
        Utf16StrNCpy(packet->profile.message, CopyUserMessage(), 26);
        packet->profile.color = GetUserTheme();
        const struct Birthday *birthday = &USER_SETTINGS->profile.birthday;
        packet->profile.month = birthday->month;
        packet->profile.day = birthday->day;
        CleanDataCacheRange(ChatSendBuffer, sizeof(*packet));
        if (QueueRoomPacket(ChatSendBuffer, sizeof(packet->header) + sizeof(packet->profile)))
            return 1;
    }
    return 0;
}

void ReceiveChatPacket(int source, const void *data, int size)
{
    ClearPacket(ChatReceiveBuffer);
    MIi_CpuCopyFast(data, ChatReceiveBuffer, size);
    ChatReceivedBytes = size;
}

void InitChatPacket(struct ChatPacket *packet)
{
    MI_CpuCopy8(GetStationAddress(), &packet->header.sender, sizeof(packet->header.sender));
    packet->header.protocol = CHAT_PROTOCOL;
}

int SameStation(const struct ChatAddress *left, const struct ChatAddress *right)
{
    return CompareBytes(left, right, sizeof(*left)) == 0;
}

void RemoveChatPeer(struct ChatPeer *peer)
{
    u16 name[32];
    u16 text[128];
    Utf16StrNCpy(name, peer->profile.name, 10);
    name[10] = 0;
    FormatRoomExit(text, *GetRoomSelection(), name);
    {
        volatile u32 zero = 0;
        MIi_CpuClearFast(zero, peer, sizeof(*peer));
    }
    peer->state = FREE;
    DrawRoomMessage(text, 17);
    RefreshMemberLabels();
}

void StoreChatProfile(const struct ChatAddress *address, const struct ChatProfile *profile, int joining)
{
    struct ChatPeer *peer = FindChatPeer(address);
    if (!peer) {
        u16 name[11];
        struct Date date;
        u16 text[128];
        Utf16StrNCpy(name, profile->name, 10);
        name[10] = 0;
        FormatRoomJoin(text, *GetRoomSelection(), name);
        if (joining && !SameStation(GetStationAddress(), address)) {
            DrawRoomMessage(text, 16);
            ReadCurrentDate(&date);
            if (profile->month == date.month && profile->day == date.day) {
                FormatChatBirthday(text, name);
                DrawRoomMessage(text, 18);
            }
        }
        peer = FreePeerSlot();
    }
    /* A join needs a reply. A profile reply can be displayed immediately.
     * 加入请求需要回送本机资料，收到资料回复后可直接更新成员栏。 */
    if (peer) {
        peer->address = *address;
        peer->profile = *profile;
        peer->state = joining ? PENDING : READY;
        if (peer->state == READY)
            RefreshMemberLabels();
    }
}

void AnnounceChatJoin(void)
{
    if (JoinStatus == PENDING && SendChatProfile(1))
        JoinStatus = READY;
}

void ReplyToNewPeers(void)
{
    int i;
    for (i = 0; i < PEER_LIMIT; i++) {
        if (ChatPeers[i].state == PENDING && SendChatProfile(0))
            ChatPeers[i].state = READY;
    }
}

void CheckDepartedPeers(void)
{
    int i, j;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Keep the peer list while the room is in states 8 through 10.
     * 房间处于状态 8 至 10 时，暂不按地址表清退成员。 */
    if ((unsigned)GetRoomNetworkState() - ROOM_SYNCING <= ROOM_SUSPENDED - ROOM_SYNCING - 1)
        return;
#endif
    /* Only the address snapshot needs the interrupt lock.
     * 只在复制地址表期间禁用中断。 */
    u32 mask = Arm9DisableIrqReturnPriorMask();
    MI_CpuCopy8(GetRoomAddresses(), RoomAddresses, PEER_LIMIT * sizeof(*RoomAddresses));
    Arm9RestoreIrqMask(mask);
    for (i = 0; i < PEER_LIMIT; i++) {
        if (ChatPeers[i].state == READY) {
            int present = 0;
            for (j = 0; j < PEER_LIMIT; j++) {
                if (SameStation(&ChatPeers[i].address, &RoomAddresses[j]))
                    present = 1;
            }
            if (!present)
                RemoveChatPeer(&ChatPeers[i]);
        }
    }
}

struct ChatPeer *FreePeerSlot(void)
{
    int i;
    for (i = 0; i < PEER_LIMIT; i++) {
        if (!ChatPeers[i].state)
            return &ChatPeers[i];
    }
    return 0;
}

struct ChatPeer *FindChatPeer(const struct ChatAddress *address)
{
    int i;
    for (i = 0; i < PEER_LIMIT; i++) {
        if (ChatPeers[i].state && SameStation(address, &ChatPeers[i].address))
            return &ChatPeers[i];
    }
    return 0;
}

int RoomConnected(void)
{
    if (GetRoomNetworkState() == 6 || GetRoomNetworkState() == 7)
        return 1;
    return 0;
}

void UpdateJoinStatus(void)
{
    switch (JoinStatus) {
    case FREE:
        if (RoomConnected())
            RequestChatJoin();
        break;
    case PENDING:
    case READY:
        if (!RoomConnected())
            JoinStatus = FREE;
        break;
    }
}
