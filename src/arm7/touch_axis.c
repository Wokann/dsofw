#include "touch_service.h"

int SampleTouchAxis(u16 *result, int tolerance, int retries, int axis)
{
    int values[2];
    int i, invalid;
    u16 command;

    if (axis == 0) {
        command = 0xd1;
        invalid = INVALID_X;
    } else {
        command = 0x91;
        invalid = INVALID_Y;
    }
    WaitSpi();
    SPI_CONTROL = TOUCH_HOLD;
    SPI_DATA = command & 0xff;
    WaitSpi();
    SPI_DATA = 0;
    WaitSpi();
    values[0] = ReadSpiByte() << 8;
    SPI_DATA = command & 0xff;
    WaitSpi();
    values[0] |= ReadSpiByte();
    values[0] = (values[0] & 0x7ff8) >> 3;

    SPI_DATA = 0;
    WaitSpi();
    values[1] = ReadSpiByte() << 8;
    SPI_DATA = command & 0xff;
    WaitSpi();
    values[1] |= ReadSpiByte();
    values[1] = (values[1] & 0x7ff8) >> 3;
    if (!retries) {
        *result = (values[0] + values[1]) >> 1;
        invalid = 0;
    }

    /* Average a stable sample with the newer of the two previous readings.
     * 新采样与前两次读数均接近时，取它与最近一次读数的均值。 */
    for (i = 0; i < retries; i++) {
        int sample;

        SPI_DATA = 0;
        WaitSpi();
        sample = ReadSpiByte() << 8;
        SPI_DATA = command & 0xff;
        WaitSpi();
        sample |= ReadSpiByte();
        sample = (sample & 0x7ff8) >> 3;
        if (values[0] - sample >= -tolerance && values[0] - sample <= tolerance &&
            values[1] - sample >= -tolerance && values[1] - sample <= tolerance) {
            *result = (sample + values[(i + 1) % 2]) >> 1;
            invalid = 0;
            break;
        }
        values[i % 2] = sample;
    }
    if (invalid)
        *result = (values[0] + values[1]) >> 1;
    SPI_CONTROL = TOUCH_SELECT;
    SPI_DATA = 0;
    WaitSpi();
    *result &= ~7;
    return invalid;
}
