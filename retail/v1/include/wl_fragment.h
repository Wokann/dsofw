#ifndef WL_FRAGMENT_H
#define WL_FRAGMENT_H

#include "wl_device.h"

struct WlMacHeader {
    union {
        u16 value;
        struct {
            u16 version : 2;
            u16 type : 2;
            u16 subtype : 4;
            u16 toDs : 1;
            u16 fromDs : 1;
            u16 more : 1;
            u16 retry : 1;
            u16 powerSave : 1;
            u16 moreData : 1;
            u16 protectedFrame : 1;
            u16 order : 1;
        } bits;
    } control;
    u16 duration;
    u16 addr1[3], addr2[3], addr3[3];
    union WlSequence sequence;
};

struct WlRxHeader {
    u16 flags, unknown02, unknown04, info;
    u16 length, signal;
    struct WlMacHeader mac;
    u8 data[];
};

struct WlRxFrame {
    u16 field00, peer, field04, bodyLength;
    struct WlRxHeader rx;
};

enum {
    WL_MAC_HEADER = 24,
    WL_MAX_FRAGMENT_BODY = 0x5e4,
    WL_REASSEMBLY_TICKS = 5,
    WL_RX_DATA = 4,
    WL_RX_MANAGEMENT = 6,
    WL_RX_FRAGMENTS = 7
};

/* Match the two MAC addresses and the 12-bit sequence, ignoring the fragment number.
 * 比较收发地址和 12 位序列号，忽略分片编号。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
#define SAME_FRAGMENT_KEY(a, b) \
    ((a)->destination[2] == (b)->destination[2] && (a)->destination[1] == (b)->destination[1] \
     && (a)->destination[0] == (b)->destination[0] && (a)->source[2] == (b)->source[2] \
     && (a)->source[1] == (b)->source[1] && (a)->source[0] == (b)->source[0] \
     && (a)->control.bits.sequence == (b)->control.bits.sequence)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
#define SAME_FRAGMENT_KEY(a, b) \
    (WlAddressesEqual((b)->destination, (a)->destination) && WlAddressesEqual((b)->source, (a)->source) \
     && (a)->control.bits.sequence == (b)->control.bits.sequence)
#endif

void WriteWlChallenge(unsigned peer, struct WlTxFrame *frame);
int CheckWlChallenge(const struct WlRxFrame *frame);
void ReceiveWlAuthentication(struct WlRxFrame *frame);
void BeginWlReassembly(struct WlRxHeader *rx, const struct WlFragmentKey *key);
void AppendWlFragment(struct WlRxHeader *rx, const struct WlFragmentKey *key);

#endif
