#include "hardware/interrupt.h"
#include "types.h"
#include "dtcm.h"

typedef void (*IrqHandler)(void);
typedef void (*IrqCallback)(void *);

struct CallbackSlot {
    IrqCallback callback;
    int keepEnabled;
    void *arg;
};

/* DMA channels occupy slots 0–3, timers 4–7. / 前四项供 DMA 使用，后四项供定时器使用。 */
struct CallbackSlot IrqCallbacks[8];

void DispatchIrqCallback(int index);
u32 Arm9DisableIrqs(u32 bits);
u32 Arm9EnableIrqs(u32 bits);
void IgnoreIrq(void);
void HandleTimer3(void);
void HandleTimer2(void);
void HandleTimer1(void);
void HandleTimer0(void);
void HandleDma3(void);
void HandleDma2(void);
void HandleDma1(void);
void HandleDma0(void);

u16 CallbackIrqBits[] = { 8, 9, 10, 11, 3, 4, 5, 6 };
IrqHandler Arm9IrqHandlers[22] = {
    IgnoreIrq, IgnoreIrq, IgnoreIrq,
    HandleTimer0, HandleTimer1, HandleTimer2, HandleTimer3, IgnoreIrq,
    HandleDma0, HandleDma1, HandleDma2, HandleDma3,
    IgnoreIrq, IgnoreIrq, IgnoreIrq, IgnoreIrq, IgnoreIrq,
    IgnoreIrq, IgnoreIrq, IgnoreIrq, IgnoreIrq, IgnoreIrq
};

void InitIrqWaitMask(void)
{
    IrqWaitQueue = 0;
}

void Arm9SetIrqHandlers(u32 bits, IrqHandler handler)
{
    int i;

    for (i = 0; i < 22; bits >>= 1, i++) {
        if (bits & 1) {
            struct CallbackSlot *slot = 0;

            if (i >= 8 && i <= 11)
                slot = &IrqCallbacks[i - 8];
            else if (i >= 3 && i <= 6)
                slot = &IrqCallbacks[i + 1];
            else
                Arm9IrqHandlers[i] = handler;
            if (slot) {
                slot->callback = (IrqCallback)handler;
                slot->arg = 0;
                slot->keepEnabled = 1;
            }
        }
    }
}

void SetTimerCallback(int timer, IrqCallback callback, void *arg)
{
    (IrqCallbacks + 4)[timer].callback = callback;
    (IrqCallbacks + 4)[timer].arg = arg;
    Arm9EnableIrqs(1UL << (timer + 3));
    (IrqCallbacks + 4)[timer].keepEnabled = 1;
}

u32 Arm9SetIrqMask(u32 bits)
{
    u16 saved = REG_IME;
    u32 previous;

    REG_IME = 0;
    previous = REG_IE;
    REG_IE = bits;
    (void)REG_IME;
    REG_IME = saved;
    return previous;
}

u32 Arm9EnableIrqs(u32 bits)
{
    u16 saved = REG_IME;
    u32 previous;

    REG_IME = 0;
    previous = REG_IE;
    REG_IE = previous | bits;
    (void)REG_IME;
    REG_IME = saved;
    return previous;
}

u32 Arm9DisableIrqs(u32 bits)
{
    u16 saved = REG_IME;
    u32 previous;

    REG_IME = 0;
    previous = REG_IE;
    REG_IE = previous & ~bits;
    (void)REG_IME;
    REG_IME = saved;
    return previous;
}

u32 ClearIrqFlags(u32 bits)
{
    u16 saved = REG_IME;
    u32 previous;

    REG_IME = 0;
    previous = REG_IF;
    REG_IF = bits;
    (void)REG_IME;
    REG_IME = saved;
    return previous;
}

void IgnoreIrq(void)
{
}

void DispatchIrqCallback(int index)
{
    u32 mask = 1UL << CallbackIrqBits[index];
    IrqCallback callback = IrqCallbacks[index].callback;

    /* The callback can register its successor. / 回调可自行登记下一次的处理函数。 */
    IrqCallbacks[index].callback = 0;
    if (callback)
        callback(IrqCallbacks[index].arg);
    SetIrqFlags(mask);
    if (!IrqCallbacks[index].keepEnabled)
        Arm9DisableIrqs(mask);
}

void HandleDma0(void)
{
    DispatchIrqCallback(0);
}

void HandleDma1(void)
{
    DispatchIrqCallback(1);
}

void HandleDma2(void)
{
    DispatchIrqCallback(2);
}

void HandleDma3(void)
{
    DispatchIrqCallback(3);
}

void HandleTimer0(void)
{
    DispatchIrqCallback(4);
}

void HandleTimer1(void)
{
    DispatchIrqCallback(5);
}

void HandleTimer2(void)
{
    DispatchIrqCallback(6);
}

void HandleTimer3(void)
{
    DispatchIrqCallback(7);
}
