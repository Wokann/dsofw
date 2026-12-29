#ifndef ROOM_PACKETS_H
#define ROOM_PACKETS_H

#include "room_network.h"

enum { CONTROL_PORT = 13, DATA_PORT = 14, TO_HOST = 1, TO_ROOM = 0xffff, NO_SENDER = 0xffff };
enum { REQUEST = 0, GRANT = 1, FRAGMENT = 2, FINISH = 3 };
enum { IDLE, REQUESTED, SENDING };
enum { FRAGMENT_SIZE = 160, MIRROR_OFFSET = 256, RADIO_RECEIVED = 21 };

/* Port 13 carries 20-byte requests, grants and completion notices.
 * 端口 13 用 20 字节的控制消息申请、授予和结束发送。 */
struct Control {
    u16 command, size;
    u8 sender, reserved;
    u16 mask;
    int length;
    u8 accepted, padding[3];
    u32 nonce;
};

void SendNextFragment(void);
void FinishPacket(int accepted);
void ProcessRequests(void);
void RequestTransfer(void);
void OnDataPort(void *arg);
void OnControlPort(void *arg);
void HandleGrant(struct PortEvent *event, struct Control *msg);
void HandleRequest(struct PortEvent *event, struct Control *msg);

#endif
