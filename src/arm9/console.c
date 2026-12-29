#include "types.h"

u32 ConsoleType = 0xffffffff;

/* V1 always uses the ARM7 sound driver. / V1 的声音请求始终交给 ARM7。 */
int ShouldSkipSoundDriver(void)
{
    return 0;
}

u32 GetConsoleType(void)
{
    ConsoleType = 0x82000001;
    return ConsoleType;
}
