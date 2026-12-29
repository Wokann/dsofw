#include "room_network.h"

u16 RoomDma __attribute__((aligned(4)));
void (*RoomFree)(void *);
struct RadioWork *RoomWork;
int RoomStopRequest;
volatile int RoomStopRetries;
int RoomStopping;
volatile int RoomNetworkState;
volatile int RoomStopTarget;
void *(*RoomAlloc)(int, int);
struct ChatAddress RoomStationAddress;
