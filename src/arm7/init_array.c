#include "types.h"

typedef void (*Initializer)(void);

/* V1 has only the terminator, so the startup loop never executes its BLX.
 * V1 的初始化表只有结束标记，启动循环不会执行其中的 BLX。 */
static const Initializer InitArray[] = { 0 };
/* ARM7TDMI cannot execute the Thumb BLX in this loop.
 * ARM7TDMI 无法执行循环内的 Thumb BLX，表内只允许结束标记。 */
typedef char EmptyInitializerTable[sizeof(InitArray) == sizeof(Initializer) ? 1 : -1];
static u32 RuntimeWord;
static u32 RuntimeState[6];

u32 *Arm7GetRuntimeState(void)
{
    return RuntimeState;
}

u32 *Arm7GetRuntimeWord(void)
{
    return &RuntimeWord;
}

void RunFunctionPointerList(void)
{
    const Initializer *entry = InitArray;

    while (entry && *entry) {
        (*entry)();
        entry++;
    }
}

