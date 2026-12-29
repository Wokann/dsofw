#include "room_network.h"

u8 ScannedRoom __attribute__((aligned(4)));
u8 RoomCapacity __attribute__((aligned(4)));
u8 RoomCount __attribute__((aligned(4)));
u16 ScanChannel __attribute__((aligned(4)));
struct ScanParameters *RoomScanParams;
int JoinWhenDone;
volatile int FinishScan;
struct RoomTable *RoomTables;
RoomFilter FilterRoom;
int WaitingForPeers;
int ConnectAfterScan;
int HostIfEmpty;
struct ScanDescriptor *RoomScanResult;
int FirstScan;
int ScanTimeout;
struct TimerAlarm ScanAlarm;
struct TimerAlarm PeerWaitAlarm;
