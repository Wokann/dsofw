#include "hardware/interrupt.h"
#include "arm7_irq.h"

#define BIOS_IRQ_FLAGS (*(volatile u32 *)0x0380fff8)
#define VBLANK_COUNT (*(volatile u32 *)0x027ffc3c)

typedef void (*IrqHandler)(void);
typedef void (*IrqCallback)(void *);

struct CallbackSlot {
    IrqCallback callback;
    int keepEnabled;
    void *arg;
};

/* Slots 0–3 serve DMA, 4–7 timers, 8 VBlank. / DMA 用前四槽，定时器用后四槽，垂直消隐用第九槽。 */
struct CallbackSlot Arm7IrqCallbacks[9];
ThreadQueue Arm7IrqWaiters;

void Arm7HandleVBlank(void);
void Arm7DispatchIrqCallback(int index);
void Arm7IgnoreIrq(void);
void Arm7HandleTimer3(void);
void Arm7HandleTimer2(void);
void Arm7HandleTimer1(void);
void Arm7HandleTimer0(void);
void Arm7HandleDma3(void);
void Arm7HandleDma2(void);
void Arm7HandleDma1(void);
void Arm7HandleDma0(void);

u16 Arm7CallbackIrqBits[] = { 8, 9, 10, 11, 3, 4, 5, 6, 0 };
IrqHandler Arm7IrqHandlers[25] = {
    Arm7HandleVBlank, Arm7IgnoreIrq, Arm7IgnoreIrq,
    Arm7HandleTimer0, Arm7HandleTimer1, Arm7HandleTimer2, Arm7HandleTimer3, Arm7IgnoreIrq,
    Arm7HandleDma0, Arm7HandleDma1, Arm7HandleDma2, Arm7HandleDma3,
    Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq,
    Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq,
    Arm7IgnoreIrq, Arm7IgnoreIrq, Arm7IgnoreIrq
};

void Arm7InitIrq(void)
{
    Arm7IrqWaiters = 0;
    VBLANK_COUNT = 0;
}

void Arm7SetIrqHandlers(u32 bits, IrqHandler handler)
{
    int i;

    for (i = 0; i < 25; bits >>= 1, i++) {
        if (bits & 1) {
            struct CallbackSlot *slot = 0;

            if (i >= 8 && i <= 11)
                slot = &Arm7IrqCallbacks[i - 8];
            else if (i >= 3 && i <= 6)
                slot = &Arm7IrqCallbacks[i + 1];
            else if (i == 0)
                slot = &Arm7IrqCallbacks[8];
            else
                Arm7IrqHandlers[i] = handler;
            if (slot) {
                slot->callback = (IrqCallback)handler;
                slot->arg = 0;
                slot->keepEnabled = 1;
            }
        }
    }
}

void Arm7SetTimerCallback(int timer, IrqCallback callback, void *arg)
{
    (Arm7IrqCallbacks + 4)[timer].callback = callback;
    (Arm7IrqCallbacks + 4)[timer].arg = arg;
    Arm7EnableIrqMask(1UL << (timer + 3));
    (Arm7IrqCallbacks + 4)[timer].keepEnabled = 1;
}

u32 Arm7SetIrqMask(u32 bits)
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

u32 Arm7EnableIrqMask(u32 bits)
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

u32 Arm7DisableIrqMask(u32 bits)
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

u32 Arm7ClearIrqFlags(u32 bits)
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

void Arm7IgnoreIrq(void)
{
}

void Arm7DispatchIrqCallback(int index)
{
    u32 mask = 1UL << Arm7CallbackIrqBits[index];
    IrqCallback callback = Arm7IrqCallbacks[index].callback;

    /* The callback can register its successor. / 回调可自行登记下一次的处理函数。 */
    Arm7IrqCallbacks[index].callback = 0;
    if (callback)
        callback(Arm7IrqCallbacks[index].arg);
    BIOS_IRQ_FLAGS |= mask;
    if (!Arm7IrqCallbacks[index].keepEnabled)
        Arm7DisableIrqMask(mask);
}

void Arm7HandleDma0(void)
{
    Arm7DispatchIrqCallback(0);
}

void Arm7HandleDma1(void)
{
    Arm7DispatchIrqCallback(1);
}

void Arm7HandleDma2(void)
{
    Arm7DispatchIrqCallback(2);
}

void Arm7HandleDma3(void)
{
    Arm7DispatchIrqCallback(3);
}

void Arm7HandleTimer0(void)
{
    Arm7DispatchIrqCallback(4);
}

void Arm7HandleTimer1(void)
{
    Arm7DispatchIrqCallback(5);
}

void Arm7HandleTimer2(void)
{
    Arm7DispatchIrqCallback(6);
}

void Arm7HandleTimer3(void)
{
    Arm7DispatchIrqCallback(7);
}

void Arm7HandleVBlank(void)
{
    IrqHandler handler = (IrqHandler)Arm7IrqCallbacks[8].callback;

    /* VBlank keeps its handler. DMA and timer callbacks clear theirs before dispatch.
     * 垂直消隐保留处理函数，DMA 和定时器在调用前清空回调槽。 */
    VBLANK_COUNT++;
    if (handler)
        handler();
    BIOS_IRQ_FLAGS |= 1;
}
