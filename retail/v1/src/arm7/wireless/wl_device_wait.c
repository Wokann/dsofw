#include "wl_device.h"
#include "wl_registers.h"

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
int WaitWlBaseband(void);
int WaitWlRf(void);

/* Only the baseband write reports timeout to its caller.
 * 只有基带写操作向调用方报告超时。 */
int WaitWlBaseband(void)
{
    unsigned i;

    for (i = 0; i < 0x2800; i++)
        if (!(BB_BUSY & 1))
            return 0;
    return 1;
}

int WaitWlRf(void)
{
    unsigned i;

    for (i = 0; i < 0x2800; i++)
        if (!(RF_BUSY & 1))
            return 0;
    return 1;
}
#endif
