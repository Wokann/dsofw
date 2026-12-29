#ifndef ROOM_NETWORK_H
#define ROOM_NETWORK_H

#include "nitro/mi.h"
#include "arm9/cache.h"
#include "timer_alarm.h"
#include "room_wireless.h"
#include "radio_scan.h"
#include "radio_work.h"

struct RoomInfo {
    u16 active;
    struct ChatAddress address;
    volatile u16 marker;
    u8 signal, sampleIndex, samples[6];
    struct RoomTable *table;
    u32 reserved[2];
    struct ScanDescriptor scan;
};

struct RoomTable {
    u8 index, count;
    volatile u8 capacity;
    struct RoomInfo *records;
    struct TimerAlarm *alarms;
    void (*notify)(struct RoomInfo *);
};

struct RoomAdvert {
    volatile u16 marker;
    u16 nonce;
    u8 room, players;
    u16 version;
};

enum { ROOM_NEW = 0x2348, ROOM_ESTABLISHED = 0xbd8a, ROOM_VERSION = 4 };
enum { RADIO_PENDING = 2 };

extern void *(*RoomAlloc)(int, int);
extern void (*RoomFree)(void *);
extern volatile int RoomNetworkState;

void FreeRoomScan(void);
void InitRoomScan(int rooms, int capacity);
int ServiceRoomStop(void);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int HasRoomError(void);
    void SetRoomStateIfHealthy(int state);
    void SetRoomStateUnlessFailed(int state);
    void ClearRoomStopping(void);
    void StopRoomRadio(RadioCallback callback, int reset);
#endif
void WaitForRoomReady(int allowOff);

void FreeRoomTable(struct RoomTable *table);
void InitRoomTable(struct RoomTable *table, int index, int capacity);
void ClearRoomTable(struct RoomTable *table);
void SetRoomExpiry(struct RoomTable *table, int timeout);
void CancelRoomExpiry(struct RoomTable *table);
struct RoomInfo *GetRoomRecord(struct RoomTable *table, u8 index);
int CountRoomRecords(struct RoomTable *table);
int UpdateRoomRecord(struct RoomTable *table, int timeout, const u16 *address, u16 marker,
                     u16 signal, const struct ScanDescriptor *scan);

struct RoomQueue {
    u8 *data;
    u32 stride;
    volatile u16 read, write;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u16 capacity;
#endif
};

void ResetRoomQueue(struct RoomQueue *queue);
int RoomQueueEmpty(struct RoomQueue *queue);
int PopRoomQueue(struct RoomQueue *queue, void *dst, u32 size);
int PushRoomQueue(struct RoomQueue *queue, const void *src, u32 size);
void FreeRoomQueue(struct RoomQueue *queue);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void InitRoomQueue(struct RoomQueue *queue, u32 stride);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void InitRoomQueue(struct RoomQueue *queue, u32 stride, u16 capacity);
    void EndRoomHostTransfer(void);
#endif

typedef int (*RoomFilter)(struct ScanResponse *);
/* From V3, four PictoChat state objects preserve the original BSS order.
 * V3 起按无线、扫描、主机和收发分组定义状态，保持原有 BSS 顺序。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define ROOM_STATE
    extern const struct RadioConfig RoomDefaults;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define ROOM_STATE extern
#endif

void SetRoomFilter(RoomFilter filter);
int GetScannedRoom(void);
void SelectRoomChannel(int room);
void RequestRoomReset(void);
struct RadioStatus *GetRoomRadioStatus(void);

void InitRoomConnection(void);
void FreeRoomConnection(void);
/* V3 reports asynchronous request errors through the room state.
 * V3 通过房间状态报告异步请求错误。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    typedef int RoomRequest;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    typedef void RoomRequest;
#endif
RoomRequest ConnectToRoom(struct RoomInfo *room, int retry);
RoomRequest HostRoom(int rescan);
void SetHostChannel(u16 channel);
int GetLocalRoomId(void);
u32 NextRoomRandom(void);

void InitRoomSends(void);
void FreeRoomSends(void);
void ResetRoomSends(void);
void InitRoomPackets(int size);
void FreeRoomPackets(void);
void ResetRoomPackets(void);
int QueueRoomSend(u16 port, void *packet, u16 size, u16 receivers, RadioCallback done);
int RoomSendIdle(void);

#endif
