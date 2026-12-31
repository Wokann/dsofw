#ifndef LEGACY_SLOT1_H
#define LEGACY_SLOT1_H

#include "boot_launch.h"
#include "card_reply.h"
#include "layout_checks.h"

/* The page and control line fit below the UI. Only the final jump reuses it.
 * 控制行和数据页共用交接前的空闲区，最后才由跳转代码覆盖。 */
struct LegacyRequest {
    u32 ticket, result, owner, op, offset, reserved[3];
    u32 page[128];
};
CHECK_SIZE(LegacyRequest, 0x220);
#define LEGACY_IO ((volatile struct LegacyRequest *)LEGACY_WORK_ADDRESS)
/* PXI carries 26 bits. Keep the main RAM address range for menu hotplug.
 * PXI 数据共 26 位，主内存地址范围留给热拔插读卡请求。 */
#define LEGACY_TAG 0x01000000UL
#define LEGACY_DRAIN 0x00800000UL
#define LEGACY_LIMIT 0x01000000UL
enum { LEGACY_OPEN, LEGACY_PAGE, LEGACY_CLOSE };
enum { LEGACY_PENDING, LEGACY_OK, LEGACY_FAILED, LEGACY_DRAINED };

void ReceiveLegacyRequest(u32 tag, u32 data, int error);
int BeginLegacyCard(volatile u32 *header);
int BootLegacySlot1(void);
int DrainLegacyRequest(void);
#endif
