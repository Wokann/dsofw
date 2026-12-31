#ifndef MENU_CARD_IO_H
#define MENU_CARD_IO_H

#include "bus_lock.h"
#include "card_reply.h"

/* PXI channel 2 carries a 26-bit main RAM address for menu reads.
 * One request owns complete cache lines, including the final partial page. */
enum { MENU_PROBE, MENU_ID, MENU_PAGE, MENU_PRESENCE, MENU_LEGACY };
enum { PROBE_CARD = 1, PROBE_LEGACY, PROBE_EMPTY };
enum { MENU_PENDING, MENU_OK, MENU_FAILED, MENU_EMPTY };
struct MenuCardRead {
    volatile u32 result;
    u32 op, offset, timing;
    u32 owner, chipId, headerCrc, ticket;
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

/* Low five bits of the aligned PXI address: four request bits and a drain flag.
 * 邮箱地址低五位携带请求尾号及撤销标志，完成时回传完整编号。 */
enum { MENU_TAG_MASK = 15, MENU_DRAIN = 16 };
void ServeMenuCardRead(volatile struct MenuCardRead *read, unsigned tag);
int LockShared(u16 id, struct BusLock *lock, BusCallback acquire);
int TryLockShared(u16 id, struct BusLock *lock, BusCallback acquire);

#endif
