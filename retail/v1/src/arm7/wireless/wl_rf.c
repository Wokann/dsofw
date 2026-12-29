#include "wl_device.h"
#include "wl_registers.h"

void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
int DivideWlRfWidth(int dividend, int divisor);

void InitWlRf(void)
{
    u32 i, offset, bytes, count;

    struct WlDevice *device;
#define liveRadio (&WL_DEVICE->radio)
#define radioPtr (&device->radio)
    u32 value, reg = 0;

    for (i = 0; i < 16; i++) {
        CopyWlConfig(0x44 + i * 2, 2, (u8 *)&reg);
        WL_REGISTER(WlRfOffsets[i]) = reg;
    }
    value = ((u32)liveRadio->params.width >> 7) << 8;
    value |= liveRadio->params.width & 0x7f;
    RF_CONTROL = value;
    offset = RF_DATA_OFFSET;
    device = WL_DEVICE;
    bytes = DivideWlRfWidth((radioPtr->params.width & 0x7f) + 7, 8);
    count = radioPtr->params.count;
    /* Type 3 uses one byte per RF register, followed by the baseband row count.
     * 类型 3 每个射频寄存器占一字节，紧接着是基带信道表行数。 */
    if (radioPtr->params.type == 3) {
        CopyWlConfig(RF_DATA_OFFSET + count, 1, (u8 *)&radioPtr->bbChannelRows);
        for (i = 0; i < count; i++, offset++) {
            value = 0;
            CopyWlConfig(offset, 1, (u8 *)&value);
            value |= 0x50000 + (i << 8);
            WriteWlRf(value);
        }
    } else {
        value = 0;
        while (count) {
            CopyWlConfig(offset, bytes, (u8 *)&value);
            WriteWlRf(value);
            /* Channel selection supplies bits 10–14 later. / 选择信道时再填入位 10–14。 */
            if (liveRadio->params.type == 2 && (value >> 18) == 9)
                liveRadio->powerBase = value & ~0x7c00;
            count--;
            offset += bytes;
        }
    }
}
#undef liveRadio
#undef radioPtr
