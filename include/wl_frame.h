#ifndef WL_FRAME_H
#define WL_FRAME_H

#include "wl_irq.h"

void CopyWlAddress(u16 *dst, const u16 *src);
unsigned AllocateWlAssociation(unsigned index);
u8 ReadWlByte(const u8 *address);
unsigned AppendWlSsid(u8 *dst);
unsigned AppendWlRates(u8 *dst);
unsigned AppendWlChannel(u8 *dst);
unsigned AppendWlVendor(u8 *dst);

/* MAC header and FCS are included in the frame length.
 * 帧长包含 MAC 头和帧校验序列。 */
enum { WL_MAC_OVERHEAD = 24 + 4 };

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    enum { WL_POLL_MAX_DATA = 512 };
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void InitWlTxHeader(struct WlTxHeader *header, const u16 *address);
    enum { WL_POLL_MAX_DATA = 516 };
#endif

#endif
