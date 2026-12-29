#ifndef ROOM_WIRELESS_H
#define ROOM_WIRELESS_H

struct ChatAddress {
    unsigned short words[3];
};

struct RoomInfo;

enum {
    ROOM_OFF = 0, ROOM_READY = 1, ROOM_RESETTING = 2, ROOM_SCANNING = 3,
    ROOM_HOSTING = 4, ROOM_JOINING = 5, ROOM_CLIENT = 6, ROOM_HOST = 7,
    ROOM_SYNCING = 8,
    ROOM_SUSPENDED = 9, ROOM_ERROR = 10, ROOM_REJECTED = 11, ROOM_FAILED = 12
};

int InitRoomWireless(int dma, void *(*alloc)(int, int), void (*release)(void *));
void ResumeRoomWireless(void);
void WaitForRoomDisconnect(void);
int BeginRoomConnection(int index, struct RoomInfo *room);
void DisconnectRoom(void);
const struct ChatAddress *GetRoomAddresses(void);
int GetRoomNetworkState(void);
int RequestRoomScan(int index, int connect, int host, int timeout);
struct RoomInfo *FindRoomInfo(int index);
const struct ChatAddress *GetStationAddress(void);
int GetChatSignalLevel(void);
int GetRoomIconLevel(const struct RoomInfo *room);
int GetRoomPlayerCount(const struct RoomInfo *room);

typedef void (*RoomReceiver)(int sender, const void *data, int size);
void SetRoomReceiveHandler(RoomReceiver receive);
int QueueRoomPacket(const void *packet, unsigned size);
int CanQueueRoomPacket(void);

#endif
