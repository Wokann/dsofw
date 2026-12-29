#include "types.h"
#include "nitro/mi.h"

u32 Arm9DisableIrqReturnPriorMask(void);
void Arm9WaitForInterrupt(void);

void GetMacAddress(unsigned char *address)
{
    MI_CpuCopy8((const void *)0x027ffcf4, address, 6);
}

void HaltUntilReset(void)
{
    for (;;) {
        Arm9DisableIrqReturnPriorMask();
        Arm9WaitForInterrupt();
    }
}
