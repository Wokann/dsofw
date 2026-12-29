#ifndef HARDWARE_IPC_H
#define HARDWARE_IPC_H

#include "types.h"

#define REG_IPCSYNC         (*(vu16 *)0x04000180)
#define REG_IPCFIFOCNT      (*(vu16 *)0x04000184)
#define REG_IPCFIFOSEND     (*(vu32 *)0x04000188)
#define REG_IPCFIFORECV     (*(vu32 *)0x04100000)

#endif
