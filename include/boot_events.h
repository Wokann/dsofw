#ifndef BOOT_EVENTS_H
#define BOOT_EVENTS_H

#include "bus_lock.h"
#include "layout_checks.h"

struct BootEvents {
    struct BusLock lock;
    volatile u32 flags;
};

#define BOOT_EVENTS ((struct BootEvents *)0x027ff888)

CHECK_SIZE(BusLock, 8);
CHECK_OFFSET(BootEvents, flags, 8);

#endif
