#ifndef RADIO_SCAN_H
#define RADIO_SCAN_H

struct ScanPlayer {
    unsigned char color : 4;
    unsigned char id : 4;
    unsigned char length;
    unsigned short name[10];
};

struct Beacon {
    unsigned long group;
    unsigned char type : 2;
    unsigned char fileId : 6;
    unsigned char infoVersion, playerVersion, sequence;
    unsigned short checksum;
    union {
        struct {
            unsigned char index, count, size, reserved;
            unsigned char bytes[98];
        } info;
        struct {
            unsigned char count, reserved;
            unsigned short mask, changed;
            struct ScanPlayer entries[4];
        } players;
    } data;
};

struct ScanGameInfo {
    unsigned short version, reserved;
    union {
        unsigned long groupId;
        struct { unsigned short groupLow, groupHigh; };
    };
    unsigned short session;
    unsigned char size, flags;
    unsigned short parentSize, childSize;
};

/* The fixed scan header is 64 bytes. Length counts the whole record in halfwords.
 * 扫描记录固定头为 64 字节，length 以半字计入后面的游戏信息。 */
struct ScanHeader {
    unsigned short length, signal, bssid[3], ssidLength, ssid[16];
    unsigned short capability, basicRates, supportedRates, beaconInterval, dtimPeriod, channel;
    unsigned short cfpPeriod, unknown3A, gameInfoSize, unknown3E;
};

struct ScanDescriptor {
    struct ScanHeader header;
    struct ScanGameInfo game;
    struct Beacon beacon;
};

#endif
