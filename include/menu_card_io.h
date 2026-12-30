#ifndef MENU_CARD_IO_H
#define MENU_CARD_IO_H

#include "bus_lock.h"

/* PXI channel 2 carries a 26-bit main RAM address for menu reads.
 * One request owns complete cache lines, including the final partial page. */
enum { MENU_DUMMY, MENU_HEADER, MENU_CHIP, MENU_ID, MENU_PAGE };
enum { MENU_PENDING, MENU_OK, MENU_FAILED };
struct MenuCardRead {
    volatile u32 result;
    u32 op, offset, timing;
    u32 owner, reserved[3];
    u32 data[128];
};
/* Keep the mailbox within the active ARM9 BSS window.
 * 按当前布局限制 ARM9 邮箱的地址范围。 */
#if defined(FW_RESIDENT_ABI)
#define MENU_IO_MIN 0x023e0000UL
#define MENU_IO_LIMIT 0x023f8000UL
#elif FW_REGION == INTL
#define MENU_IO_MIN 0x02320000UL
#define MENU_IO_LIMIT 0x02360000UL
#else
#define MENU_IO_MIN 0x02320000UL
#define MENU_IO_LIMIT 0x02362000UL
#endif

void ServeMenuCardRead(volatile struct MenuCardRead *read);
int LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int TryLockShared(u16 id, struct BusLock *lock, BusCallback acquire);

#endif
