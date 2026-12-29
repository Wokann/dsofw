#include "radio_commands.h"

void HandleRadioInitialize(struct RadioPacket *packet);
void HandleRadioReset(struct RadioPacket *packet);
void HandleRadioEnd(struct RadioPacket *packet);
void HandleRadioEnable(struct RadioPacket *packet);
void HandleRadioDisable(struct RadioPacket *packet);
void HandleRadioPowerOn(struct RadioPacket *packet);
void HandleRadioPowerOff(struct RadioPacket *packet);
void HandleRadioConfigureParent(struct RadioPacket *packet);
void HandleRadioStartParent(struct RadioPacket *packet);
void HandleRadioEndParent(struct RadioPacket *packet);
void HandleRadioScan(struct RadioPacket *packet);
void HandleRadioEndScan(struct RadioPacket *packet);
void HandleRadioConnect(struct RadioPacket *packet);
void HandleRadioDisconnect(struct RadioPacket *packet);
void HandleRadioStartTransfer(struct RadioPacket *packet);
void HandleRadioSend(struct RadioPacket *packet);
void HandleRadioEndTransfer(struct RadioPacket *packet);
void HandleRadioSetGameInfo(struct RadioPacket *packet);
void HandleRadioCommand25(struct RadioPacket *packet);
void HandleRadioTransferTick(struct RadioPacket *packet);
void HandleRadioSetParameters(struct RadioPacket *packet);
void HandleRadioCommand30(struct RadioPacket *packet);
void HandleRadioClearCounters(struct RadioPacket *packet);
void HandleRadioReadCounters(struct RadioPacket *packet);
void HandleRadioSetEntry(struct RadioPacket *packet);
void HandleRadioRejectStation(struct RadioPacket *packet);
void HandleRadioSetFrequency(struct RadioPacket *packet);
void HandleRadioAutoDisconnect(struct RadioPacket *packet);
void HandleRadioSendParent(struct RadioPacket *packet);
void HandleRadioSendChild(struct RadioPacket *packet);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void HandleRadioRetryParent(struct RadioPacket *packet);
#endif

/* ARM7 command IDs are the indices. Unused commands share a return stub.
 * ARM7 以命令号为下标，未使用的项共用同一个返回入口。 */
const RadioHandler RadioCommands[] = {
    HandleRadioInitialize,            /*  0 */
    HandleRadioReset,                 /*  1 */
    HandleRadioEnd,                   /*  2 */
    HandleRadioEnable,                /*  3 */
    HandleRadioDisable,               /*  4 */
    HandleRadioPowerOn,               /*  5 */
    HandleRadioPowerOff,              /*  6 */
    HandleRadioConfigureParent,       /*  7 */
    HandleRadioStartParent,           /*  8 */
    HandleRadioEndParent,             /*  9 */
    HandleRadioScan,                  /* 10 */
    HandleRadioEndScan,               /* 11 */
    HandleRadioConnect,               /* 12 */
    HandleRadioDisconnect,            /* 13 */
    HandleRadioStartTransfer,         /* 14 */
    HandleRadioSend,                  /* 15 */
    HandleRadioEndTransfer,           /* 16 */
    HandleRadioIgnore,                /* 17 */
    HandleRadioIgnore,                /* 18 */
    HandleRadioIgnore,                /* 19 */
    HandleRadioIgnore,                /* 20 */
    HandleRadioIgnore,                /* 21 */
    HandleRadioIgnore,                /* 22 */
    HandleRadioIgnore,                /* 23 */
    HandleRadioSetGameInfo,           /* 24 */
    HandleRadioCommand25,             /* 25 */
    HandleRadioIgnore,                /* 26 */
    HandleRadioIgnore,                /* 27 */
    HandleRadioTransferTick,          /* 28 */
    HandleRadioSetParameters,         /* 29 */
    HandleRadioCommand30,             /* 30 */
    HandleRadioClearCounters,         /* 31 */
    HandleRadioReadCounters,          /* 32 */
    HandleRadioSetEntry,              /* 33 */
    HandleRadioRejectStation,         /* 34 */
    HandleRadioSetFrequency,          /* 35 */
    HandleRadioAutoDisconnect,        /* 36 */
    HandleRadioSendParent,            /* 37 */
    HandleRadioSendChild,             /* 38 */
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    HandleRadioRetryParent,           /* 39 */
#endif
};
