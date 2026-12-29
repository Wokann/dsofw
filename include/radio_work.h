#ifndef RADIO_WORK_H
#define RADIO_WORK_H

#include "radio.h"
#include "timer_alarm.h"
#include "thread.h"

enum { SEND_SLOTS = 64, SEND_PRIORITIES = 4, NO_SEND = 0xffff };

struct RadioSend {
    u16 next, port, receivers, size, sequence, retries;
    void *data;
    RadioCallback callback;
    void *arg;
};

struct SendList {
    u16 head, tail;
};

struct RadioStatus {
    u16 state;
    u16 currentCommand;
    int commandBusy;
    unsigned char unknown08[4];
    u32 field0C;
    int transferring;
    int field14, field18;
    unsigned char unknown1C[8];
    int inSync;
    /* WlReadVersion returns the RF type last. RadioStatus stores it after the ID.
     * 驱动版本应答末尾的射频类型，在状态表中紧跟无线硬件 ID。 */
    u16 driverVersion[4];
    u16 wirelessId, rfType, basebandReg0, configCrc;
    u16 lastRound, childSendPending, frequency, roundsLeft;
    u16 field40;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Command 39 uses the mask and header saved by SendParentRadioData.
     * 命令 39 复用父机发送时保存的接收掩码和帧头。 */
    u16 lastParentMask, lastParentHeader;
#endif
    u16 receiveIndex, field44, receiveBytes;
    unsigned char *receive[2];
    void *send;
    u16 sendBytes;
    u16 ackDeadline;
    struct TimerAlarm transferAlarm;
    u16 awaitingAck, sendMask, broadcast, childSent, checkAck, finishSend, selected;
    u16 useSendMask, singlePacket, option3, retryCount, pollAll, pollCountdown;
    unsigned char unknown9E[0xaa - 0x9e];
    u16 frameIndex;
    struct RadioFrame *frames[2];
    u16 unknownB4;
    u16 session;
    u16 signal;
    unsigned char unknownBA[0xcc - 0xba];
    u32 adjustedTime, previousTime, phaseDelta;
    u16 syncFrames;
    u16 option4;
    u16 localAddress[3];
    u16 role;
    struct RadioConfig config;
    u16 childAddresses[15][3];
    u16 connectedMask;
    unsigned char *scanResult;
    u16 playerId;
    u16 parentAddress[3], scanChannel;
    u16 sendSize, receiveSize;
    u16 optionIndex;
    int useOptions;
    u16 options[40];
    u16 rateMode, shortPreamble;
    unsigned char unknown1EC[4];
    /* Driver bit n selects channel n. ARM9 uses bit n-1.
     * 驱动用第 n 位表示信道 n，ARM9 用第 n-1 位。 */
    u16 driverChannels;
    u16 channels;
    u16 sequences[16][8];
    struct RadioSend entries[SEND_SLOTS];
    struct SendList freeList;
    struct SendList active[SEND_PRIORITIES], pending[SEND_PRIORITIES];
    struct Mutex sendLock;
    int sending;
};

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum { RADIO_CALLBACK_COUNT = 37 };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { RADIO_CALLBACK_COUNT = 38 };
#endif

struct RadioWork {
    unsigned char *system;
    struct RadioStatus *status;
    void *field08;
    unsigned char *request, *response;
    RadioCallback callbacks[RADIO_CALLBACK_COUNT];
    RadioCallback indication;
    RadioCallback ports[16];
    void *portArgs[16];
    unsigned char reservedBeforeField13C[0x10 - (RADIO_CALLBACK_COUNT - 37) * 4];
    u32 field13C;
    unsigned char unknown140[0x560 - 0x140];
    u16 dma;
    unsigned char reserved562[0x600 - 0x562];
};

int CheckRadioState(int count, ...);
int CheckRadioReady(void);
int CheckRadioInit(void);
struct RadioWork *GetRadioWork(void);
int SendRadioCommand(u16 command, u16 count, ...);
void RegisterRadioCallback(int command, RadioCallback callback);
int PrepareRadio(void *work, u16 dma);

#endif
