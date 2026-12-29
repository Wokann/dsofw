#include "pxi_fifo.h"
#include "system_work.h"

#define AVAILABLE(cpu) GetSystemWork()->pxiAvailable[cpu]

u16 PxiInitialized;
ReceiveCallback Arm9PxiReceiveCallbacks[32];

u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void Arm9SetIrqHandlers(u32 mask, void (*callback)(void));
u32 Arm9EnableIrqs(u32 mask);
void HandlePxiReceive(void);
void InitPxiFifo(void);

static inline int ReceiveWord(u32 *word)
{
    u32 mask;
    if (REG_IPCFIFOCNT & FIFO_ERROR) {
        REG_IPCFIFOCNT |= FIFO_ENABLE | FIFO_ERROR;
        return RECV_ERROR;
    }
    mask = Arm9DisableIrqReturnPriorMask();
    if (REG_IPCFIFOCNT & RECV_EMPTY) {
        Arm9RestoreIrqMask(mask);
        return RECV_BUSY;
    }
    *word = REG_IPCFIFORECV;
    Arm9RestoreIrqMask(mask);
    return 0;
}

static inline int SendWord(u32 word)
{
    u32 mask;
    if (REG_IPCFIFOCNT & FIFO_ERROR) {
        REG_IPCFIFOCNT |= FIFO_ENABLE | FIFO_ERROR;
        return SEND_ERROR;
    }
    mask = Arm9DisableIrqReturnPriorMask();
    if (REG_IPCFIFOCNT & SEND_FULL) {
        Arm9RestoreIrqMask(mask);
        return SEND_BUSY;
    }
    REG_IPCFIFOSEND = word;
    Arm9RestoreIrqMask(mask);
    return 0;
}

void InitPxiFifo(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (!PxiInitialized) {
        int i;

        PxiInitialized = 1;
        AVAILABLE(0) = 0;
        for (i = 0; i < 32; i++)
            Arm9PxiReceiveCallbacks[i] = 0;
        Arm9SetIrqHandlers(FIFO_IRQ, HandlePxiReceive);
        Arm9EnableIrqs(FIFO_IRQ);
        REG_IPCFIFOCNT = FIFO_ENABLE | FIFO_ERROR | RECV_IRQ_ENABLE | SEND_CLEAR;

        /* Echo each ARM7 sync token. / 逐个回送 ARM7 发来的同步值。 */
        for (i = 0;; i++) {
            int timeout;
            int token = REG_IPCSYNC & 15;

            REG_IPCSYNC = token << 8;
            if (token == 0 && i > 4)
                break;
            timeout = 1000;
            while ((REG_IPCSYNC & 15) == token) {
                if (timeout <= 0) {
                    i = 0;
                    break;
                }
                timeout--;
            }
        }
    }
    Arm9RestoreIrqMask(mask);
}

void Arm9SetPxiReceiveCallback(u32 tag, ReceiveCallback callback)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    Arm9PxiReceiveCallbacks[tag] = callback;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (callback)
        AVAILABLE(0) |= 1UL << tag;
    else
        AVAILABLE(0) &= ~(1UL << tag);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (callback) {
        u32 available = AVAILABLE(0);
        available |= (1UL << tag);
        AVAILABLE(0) = available;
    } else {
        u32 available = AVAILABLE(0);
        available &= ~(1UL << tag);
        AVAILABLE(0) = available;
    }
#endif

    Arm9RestoreIrqMask(mask);
}

int IsPxiCallbackReady(u32 tag, u32 cpu)
{
    volatile struct SystemWork *work = GetSystemWork();

    return (work->pxiAvailable[cpu] & (1UL << tag)) != 0;
}

int SendPxiWord(u32 tag, u32 data, int error)
{
    union Message msg;

    msg.fields.tag = tag;
    msg.fields.error = error;
    msg.fields.data = data;
    return SendWord(msg.raw);
}

void HandlePxiReceive(void)
{
    union Message msg;
    int result;

    for (;;) {
        result = ReceiveWord(&msg.raw);
        if (result == RECV_BUSY)
            break;
        if (result == RECV_ERROR)
            continue;
        if (msg.fields.tag) {
            ReceiveCallback callback = Arm9PxiReceiveCallbacks[msg.fields.tag];

            if (callback)
                callback(msg.fields.tag, msg.fields.data, msg.fields.error);
            else if (!msg.fields.error) {
                /* Return unhandled requests once. / 无接收者时只退回一次。 */
                msg.fields.error = 1;
                SendWord(msg.raw);
            }
        }
    }
}

void InitPxi(void)
{
    InitPxiFifo();
}
