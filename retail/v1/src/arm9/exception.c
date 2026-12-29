#include "thread.h"

struct ExceptionInfo {
    struct ThreadContext thread;
    u32 exceptionStatus;
    u32 reserved;
    u32 exception;
    void *registers;
    u32 handlerCpsr;
    u32 reserved2;
    u32 spsr;
};

typedef void (*Handler)(void);
typedef void (*ExceptionCallback)(struct ExceptionInfo *, void *);

#define BIOS_DEBUG_VECTOR (*(Handler volatile *)0x027ffd9c)
#define DTCM_DEBUG_VECTOR (*(Handler volatile *)(DtcmRuntimeStart + 0x3fdc))

extern unsigned char DtcmRuntimeStart[];
void ExceptionEntry(void);
u32 GetConsoleType(void);

ExceptionCallback UserExceptionHandler;
Handler PreviousExceptionHandler;
void *UserExceptionArgument;
struct ExceptionInfo ExceptionContext;

void InitExceptionHandler(void)
{
    Handler vector = BIOS_DEBUG_VECTOR;

    /* Keep only a debug entry in the expected RAM window. / 只保留指定 RAM 区间内的调试入口。 */
    if ((u32)vector >= 0x02600000 && (u32)vector < 0x02800000)
        PreviousExceptionHandler = vector;
    else
        PreviousExceptionHandler = 0;
    if (!PreviousExceptionHandler || !(GetConsoleType() & 0x40000000)) {
        BIOS_DEBUG_VECTOR = ExceptionEntry;
        DTCM_DEBUG_VECTOR = ExceptionEntry;
    }
    UserExceptionHandler = 0;
}
