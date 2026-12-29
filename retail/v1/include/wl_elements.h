#ifndef WL_ELEMENTS_H
#define WL_ELEMENTS_H

#include "wl_fragment.h"

enum {
    WL_MATCH_SSID = 1,
    WL_MATCH_CHANNEL = 2,
    WL_MATCH_RATES = 4,
    WL_MATCH_BSSID = 8,
    WL_MATCH_BSS_TYPE = 0x10,
    WL_MATCH_PRIVACY = 0x20,
    WL_HAS_TIM = 0x100,
    WL_HAS_CF = 0x200,
    WL_HAS_VENDOR = 0x400,
    WL_ALLOW_EMPTY_SSID = 0x800
};

struct WlBeaconInfo {
    u16 timestamp[4], interval, capability;
};

struct WlBeaconFrame {
    struct WlRxFrame frame;
    struct WlBeaconInfo info;
};

struct WlAssociationResponse {
    u16 capability, status, id;
};

union WlCapability {
    u16 value;
    struct {
        u16 ess : 1;
        u16 other : 3;
        u16 privacy : 1;
        u16 shortPreamble : 1;
        u16 reserved : 10;
    } bits;
};

struct WlAssociationRequest {
    union WlCapability capability;
    u16 listenInterval;
    u8 elements[];
};

struct WlReassociationRequest {
    union WlCapability capability;
    u16 listenInterval, previousAddress[3];
    u8 elements[];
};

struct WlElements {
    const u8 *start;
    u16 flags, capability, length, matches, present;
    u16 field0E, field10, channel;
    struct WlRateSet rates;
    const u8 *ssid, *cf, *tim, *vendor;
};

int MatchWlSsid(u16 length, const u8 *ssid);
void DecodeWlRates(const u8 *element, struct WlRateSet *rates);
void ParseWlElements(struct WlElements *elements);
void RecordWlBeacon(unsigned channel, const struct WlBeaconFrame *beacon, const u8 *ssid);
void ReceiveWlProbeResponse(struct WlRxFrame *frame, struct WlElements *elements);

void ChangeWlPeerState(unsigned index, unsigned state);
void ChangeWlState(u16 state);
void CopyWlAddress(u16 *dst, const u16 *src);
void SetWlAssociationId(u16 id);
void BuildWlPsPoll(u16 associationId);
void CancelWlTimeout(void);
void ClearWlAssociationId(void);
int ReportWlDisassociation(const u16 *address, u16 reason);
int ReportWlDeauthentication(const u16 *address, u16 reason);
struct WlTxFrame *BuildWlDisassociation(const u16 *address, u16 reason);
struct WlTxFrame *BuildWlDeauthentication(const u16 *address, u16 reason);

#endif
