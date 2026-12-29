#ifndef SLOT2_H
#define SLOT2_H

#include "types.h"
#include "bus_lock.h"

struct Slot2Identity {
    union { u16 id; u8 bytes[2]; } module;
    u8 info[3];
    u8 checkGameCode : 1;
    u8 removed : 1;
    u16 makerCode;
    u32 gameCode;
};

struct GbaHeader {
    u32 entry;
    u8 logo[0x9c];
    u8 title[12];
    u32 gameCode;
    u16 makerCode;
    u8 fixed;
    u8 unit, device;
    u8 info[3];
    u8 reserved[6];
    u16 moduleId;
};

#define SLOT2_IDENTITY ((struct Slot2Identity *)0x027ffc30)

static inline struct Slot2Identity *BootCartridge(void)
{
    return SLOT2_IDENTITY;
}

#endif
