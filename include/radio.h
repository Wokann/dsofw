#ifndef RADIO_H
#define RADIO_H

#include "timer.h"

typedef void (*RadioCallback)(void *response);

struct RadioPacket {
    u16 command, result;
    u32 arguments[63];
};

struct PortEvent {
    u16 command, result, state, port;
    void *receive, *data;
    u16 size, player, address[3], sequence;
    void *arg;
    u16 localPlayer;
};

struct SendEvent {
    u16 command, result;
    unsigned char unknown04[4];
    u16 state, port, receivers, size;
    void *data;
    RadioCallback callback;
    void *arg;
    u16 sequence;
};

enum RadioPeerState { RADIO_PEER_CONNECTED = 7, RADIO_PEER_DISCONNECTED = 9 };

struct PeerEvent {
    u16 command, result, reserved[2], state, address[3], player, reason;
    unsigned char ssid[24]; /* Join event only. / 仅在加入时写入。 */
};

struct ConnectionResponse {
    u16 command, result, reserved[2], state, playerId, reason;
};

struct ScanRequest {
    u16 command, channel;
    void *result;
    u16 period, bssid[3];
};

struct ScanResponse {
    u16 command, result;
    u16 reserved[2];
    u16 state, bssid[3];
    u16 channel, signal;
    u16 ssidLength, ssid[16];
    u16 length;
    struct { u16 words[64]; } gameInfo;
};

struct ScanDescriptor;

struct ConnectRequest {
    u16 command, reserved;
    const struct ScanDescriptor *host;
    unsigned char ssid[24];
};

struct ScanParameters {
    void *result;
    u16 channel, period, bssid[3];
    unsigned char reserved[18];
};

struct RadioConfig {
    const void *gameInfo;
    u16 gameInfoSize, groupLow, groupHigh, sequence;
    u16 entry, capacity, field10, field12, field14, beaconPeriod;
    unsigned char unknown18[0x18];
    u16 channel, parentSize, childSize;
    unsigned char unknown36[10];
};

int GetConnectionSignal(void);
u16 GetAllowedChannels(void);
int InitRadio(void *work, RadioCallback callback, u16 dma);
int SetRadioCallback(RadioCallback callback);
int ReadRadioStatus(void *status);
int StopRadio(RadioCallback callback);
int EndRadio(RadioCallback callback);
int SetRadioParameters(RadioCallback callback, u16 mask, u16 value, u16 count);
int RequestScan(RadioCallback callback, struct ScanParameters *params);
int EndRadioScan(RadioCallback callback);
int RequestRadioConnection(RadioCallback callback, const struct ScanDescriptor *host, const void *ssid);
int SetPortCallback(u16 port, RadioCallback callback, void *arg);
int StartRadioTransfer(RadioCallback callback, void *receive, u16 receiveSize, void *send,
                       u16 sendSize, u16 frequency, u16 retryCount, int useSendMask, int singlePacket,
                       int option3, int option4);
int SetRadioData(RadioCallback callback, void *packet, u16 size, u16 mask, u16 port, u16 priority);

#endif
