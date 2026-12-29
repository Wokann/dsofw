#include "types.h"
#include "sound_driver.h"

#define CAPTURE_CONTROL(i) (*(volatile u8 *)(0x04000508 + (i)))

void ConfigureSoundCapture(unsigned id, unsigned format, void *dest, unsigned length,
                           int repeat, unsigned input, unsigned output)
{
    unsigned once;
    unsigned offset = id * 8;

    /* The capture control bit selects one shot when repeat is off.
     * 未请求重复采集时，置位单次采集标志。 */
    switch (repeat) {
    default:
        once = 0;
        break;
    case 0:
        once = 1;
        break;
    }
    CAPTURE_CONTROL(id) = output | ((input << 1) | ((format << 3) | (once << 2)));
    *(volatile u32 *)(0x04000510 + offset) = (u32)dest;
    *(volatile u16 *)(0x04000514 + offset) = length;
}

int IsCaptureActive(unsigned id)
{
    return (CAPTURE_CONTROL(id) & 0x80) != 0;
}
