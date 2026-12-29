#include "pxi_fifo.h"
#include "system_work.h"
#include "arm7_irq.h"

#define AVAILABLE(cpu) GetSystemWork()->pxiAvailable[cpu]

ReceiveCallback Arm7PxiReceiveCallbacks[32];
static u16 Arm7PxiInitialized;

void Arm7WaitCycles(unsigned cycles);
void HandleArm7Receive(void);
void InitArm7Fifo(void);

static inline int ReceiveWord(u32 *word)
{
    u32 mask;
    if (REG_IPCFIFOCNT & FIFO_ERROR) {
        REG_IPCFIFOCNT |= FIFO_ENABLE | FIFO_ERROR;
        return RECV_ERROR;
    }
    mask = Arm7DisableIrq();
    if (REG_IPCFIFOCNT & RECV_EMPTY) {
        Arm7RestoreIrq(mask);
        return RECV_BUSY;
    }
    *word = REG_IPCFIFORECV;
    Arm7RestoreIrq(mask);
    return 0;
}

static inline int SendWord(u32 word)
{
    u32 mask;
    if (REG_IPCFIFOCNT & FIFO_ERROR) {
        REG_IPCFIFOCNT |= FIFO_ENABLE | FIFO_ERROR;
        return SEND_ERROR;
    }
    mask = Arm7DisableIrq();
    if (REG_IPCFIFOCNT & SEND_FULL) {
        Arm7RestoreIrq(mask);
        return SEND_BUSY;
    }
    REG_IPCFIFOSEND = word;
    Arm7RestoreIrq(mask);
    return 0;
}

void InitArm7Fifo(void)
{
    u32 mask = Arm7DisableIrq();

    if (!Arm7PxiInitialized) {
        int i;

        Arm7PxiInitialized = 1;
        AVAILABLE(1) = 0;
        for (i = 0; i < 32; i++)
            Arm7PxiReceiveCallbacks[i] = 0;
        Arm7SetIrqHandlers(FIFO_IRQ, HandleArm7Receive);
        Arm7EnableIrqMask(FIFO_IRQ);
        REG_IPCFIFOCNT = FIFO_ENABLE | FIFO_ERROR | RECV_IRQ_ENABLE | SEND_CLEAR;

        /* Send sync tokens from 8 to 0. / 从 8 倒数到 0，等待 ARM9 回送同步值。 */
        for (i = 8; i >= 0; i--) {
            REG_IPCSYNC = i << 8;
            Arm7WaitCycles(1000);
            if ((REG_IPCSYNC & 15) != i)
                i = 8;
        }
    }
    Arm7RestoreIrq(mask);
}

void Arm7SetPxiReceiveCallback(u32 tag, ReceiveCallback callback)
{
    u32 mask = Arm7DisableIrq();

    Arm7PxiReceiveCallbacks[tag] = callback;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (callback)
        AVAILABLE(1) |= 1UL << tag;
    else
        AVAILABLE(1) &= ~(1UL << tag);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (callback) {
        u32 bits = AVAILABLE(1);
        bits |= 1U << tag;
        AVAILABLE(1) = bits;
    } else {
        u32 bits = AVAILABLE(1);
        bits &= ~(1U << tag);
        AVAILABLE(1) = bits;
    }
#endif

    Arm7RestoreIrq(mask);
}

int Arm7SendPxiWord(u32 tag, u32 data, int error)
{
    union Message msg;

    msg.fields.tag = tag;
    msg.fields.error = error;
    msg.fields.data = data;
    return SendWord(msg.raw);
}

void HandleArm7Receive(void)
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
            ReceiveCallback callback = Arm7PxiReceiveCallbacks[msg.fields.tag];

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

void Arm7InitPxi(void)
{
    InitArm7Fifo();
}
