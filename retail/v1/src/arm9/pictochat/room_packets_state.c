#include "room_packets.h"

u16 RoomSender __attribute__((aligned(4)));
struct Control *ControlBuffer;
u32 RequestNonce;
RoomReceiver ReceiveRoomData;
int LastOffset;
u8 *FragmentBuffer;
int RoomSendState;
int ReceiveLength;
volatile int SendOffset;
u8 *RequestBuffer;
int Relaying;
const u8 *RoomSource;
volatile int SendLength;
int ControlInFlight;
u8 *ReceiveBuffer;
int RoomFrameSize;
int ControlBusy;
struct RoomQueue RequestQueue;
struct RoomQueue RelayQueue;
struct {
    int busy;
    struct RoomQueue queue;
} Outgoing;
