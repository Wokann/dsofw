#include "wl_registers.h"

const struct WlRegister WlInitRegisters[] = {
    { 0x004, 0 }, { 0x008, 0 }, { 0x00a, 0 }, { 0x012, 0 },
    { 0x010, 0xffff }, { 0x254, 0 }, { 0x0b4, 0xffff }, { 0x080, 0 },
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    { 0x08e, 1 }, { 0x088, 0 },
#endif
    { 0x02a, 0 }, { 0x028, 0 }, { 0x0e8, 0 }, { 0x0ea, 0 },
    { 0x0ee, 1 }, { 0x0ec, 0x3f03 }, { 0x1a2, 1 }, { 0x1a0, 0 },
    { 0x110, 0x0800 }, { 0x0bc, 1 }, { 0x0d4, 3 }, { 0x0d8, 4 },
    { 0x0da, 0x0602 }, { 0x076, 0 },
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    { 0x130, 0x0146 },
#endif
};

u16 WlTxResetMasks[6] = { 1, 4, 8 };
