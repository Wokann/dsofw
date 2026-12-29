#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define RadioCallViaR2 __call_via_r2
#endif

#include "wl_device.h"
#include "wl_registers.h"

#define WL_TX_LOCATION(i) WL_REGISTER(0x0a0 + (i) * 4)
#define WL_WEP_CNT WL_REGISTER(0x032)

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define COUNT_TX(field) ((field)++)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    #define COUNT_TX(field) ((field) = (field) + 1)
#endif

void FinishWlTxSlots(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define TX_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define TX_LINK (*link)
#endif
    struct WlTransmit *tx = &WL_DEVICE->tx;
    int i;

    /* Check slots in descending priority order, skipping those still owned by hardware.
     * 从 2 号槽向下检查，跳过硬件仍在使用的槽。 */
    for (i = 2; i >= 0; i--) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        struct WlTxSlot *slot = &WL_DEVICE->tx.slots[i];
        if ((WL_TX_LOCATION(i) & 0x8000) || !slot->active)
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        struct WlTxSlot *slot = &tx->slots[i];
        volatile u16 *location = &WL_TX_LOCATION(i);
        if ((WL_TX_LOCATION((unsigned)i) & 0x8000) || !slot->active)
    #endif
            continue;
        if (slot->source) {
            volatile u16 *frame;
            slot->source->header.status = slot->frame[0];
            slot->source->header.control = slot->frame[6];
            frame = slot->frame;
            if (frame[6] & 0x4000) {
                if (WL_DEVICE->rxOptions & 8) {
                    volatile u16 *tail = (volatile u16 *)(((u32)(frame + 6) + frame[5] - 7) & ~1);
                    if (!tail[0] && !tail[1]) {
                        u16 age = TX_LINK.maintenanceTicks - slot->source->header.queuedAt;
                        WL_WEP_CNT = 0;
                        WL_WEP_CNT = 0x8000;
                        COUNT_TX(TX_LINK.frameResets);
                        /* Expired frames complete with status 2. Otherwise retry the same slot.
                         * 帧已过期时按状态 2 完成，否则用原槽重试。 */
                        if (age > TX_LINK.lifetimeLimit) {
                            slot->source->header.status = 2;
                            COUNT_TX(slot->completions);
                            COUNT_TX(tx->expiredFrames);
                            RadioCallViaR2((u32)slot->source, WL_TX_EXPIRED_AFTER_RETRY_CHECK, slot->complete);
                        } else {
                            slot->source->header.retries = 0;
                        #if FW_REGION == INTL && FW_INTL_VERSION < 3
                            WL_TX_LOCATION(i) |= 0x8000;
                        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                            *location |= 0x8000;
                        #endif
                        }
                        continue;
                    }
                }
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                slot->source->header.retries += (u16)(frame[2] & 255);
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                slot->source->header.retries = slot->source->header.retries + (frame[2] & 255);
            #endif
            } else {
                slot->source->header.retries = frame[2] & 255;
            }
            COUNT_TX(slot->completions);
            RadioCallViaR2((u32)slot->source, WL_TX_SOURCE_COMPLETE, slot->complete);
        } else {
            /* Direct frames have no queued source. CountWlDirectTx reads the hardware buffer.
             * 直接发送没有队列源帧，CountWlDirectTx 从硬件缓冲区读取结果。 */
            COUNT_TX(slot->completions);
            RadioCallViaR2((u32)slot->frame, WL_TX_DIRECT_COMPLETE, slot->complete);
        }
    }
}
#undef TX_LINK
