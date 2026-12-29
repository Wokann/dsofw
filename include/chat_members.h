#ifndef CHAT_MEMBERS_H
#define CHAT_MEMBERS_H

#include "message_box.h"
#include "utf16.h"

struct ChatProfile {
    u16 name[10];
    u16 message[26];
    u16 color;
    unsigned char month, day;
};

struct ChatPeer;
struct ChatPeer *GetChatPeer(int index);
const struct ChatProfile *GetPeerProfile(struct ChatPeer *peer);

struct MemberLabel {
    u16 name[11];
    u16 message[27];
    u16 color;
    struct MessageBox box;
    u16 x;
};

struct MemberLabel *FindMemberAtX(int x);
void DrawMemberLabels(void);
void InitMemberLabels(void);
void RefreshMemberLabels(void);

#endif
