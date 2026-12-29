#include "radio_service.h"
#include "wl_registers.h"

const u16 WlDefaultRateMasks[2] = { 3, 3 };

const u16 WlNullAddress[3] __attribute__((aligned(4))) = { 0 };
const u16 WlMulticastAddress10[3] __attribute__((aligned(4))) = { 0x0903, 0x00bf, 0x1000 };
const u16 WlBroadcastAddress[3] __attribute__((aligned(4))) = { 0xffff, 0xffff, 0xffff };
const u16 WlMulticastAddress00[3] __attribute__((aligned(4))) = { 0x0903, 0x00bf, 0x0000 };

const u16 WlDefaultSsidMask[16] = { 0 };
const u16 WlCrcTable[16] = WL_CRC_TABLE;

/* Rate mask bits in units of 500 kbit/s. / 速率掩码各位对应的值，单位为 500 kbit/s。 */
const u16 WlRates[16] __attribute__((aligned(4))) = { 2, 4, 11, 12, 18, 22, 24, 36, 48, 72, 96, 108 };

/* Each offset receives one halfword from flash starting at 0x44.
 * 从闪存 0x44 起依次取半字，写入各偏移对应的寄存器。 */
const u16 WlRfOffsets[16] = {
    0x146, 0x148, 0x14a, 0x14c, 0x120, 0x122, 0x154, 0x144,
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    0x130, 0x132,
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* V3 writes 0x132 twice and initializes 0x130 in WlInitRegisters.
     * V3 连续写两次 0x132，0x130 改由初始化表设置。 */
    0x132, 0x132,
#endif
    0x140, 0x142, 0x038, 0x124, 0x128, 0x150
};

const u16 WlDefaultKeys[4][10] = { 0 };
