#include "hardware/interrupt.h"
#include "boot_info.h"
#include "boot_transfer.h"

#define IRQ_FLAGS (*(volatile u32 *)0x0380fff8)
#define CARD_IRQ (1UL << 19)
#define CARD_CTL (*(volatile u8 *)0x040001a1)
#define CARD_ROM (*(volatile u32 *)0x040001a4)
#define CARD_CMD ((volatile u8 *)0x040001a8)
#define CARD_FIFO ((volatile u32 *)0x04100010)
#define DMA ((volatile struct DmaRegisters *)0x040000b0)
#define TRANSFER ((struct CardTransfer *)0x0380fc00)
/* ARM7 reuses the boot scratch area until ARM9 takes over.
 * ARM9 接管之前，ARM7 用启动暂存区记录卡带传输状态。 */
struct CardBootState {
    u32 cardId, reserved;
    u16 headerCrc, reserved0a;
    short skipRead, reserved0e;
    volatile short state;
};

struct DmaRegisters {
    volatile u32 *src;
    void *dst;
    u32 control;
};

struct CardCommand {
    u32 dma, control, words[2];
    void (*read)(u32, void *, int, struct CardCommand *);
};

struct CardTransfer {
    u32 offset;
    u8 *dst;
    int remaining, blockSize;
    struct CardCommand cmd;
};

static u32 Block[128];

void Arm7StopDma(u32 channel);
void InitializeBootProcedureCallbacks(void);

static void DisableTransferIrq(u32 mask);
static void FinishCardTransfer(void);
static void EnableTransferIrq(void);
static void InitCardTransfer(int length, struct CardTransfer *transfer);
static void ReadCardPage(u32 offset, void *dst, int size, struct CardCommand *cmd);
static void StartCardDma(void *dst, int size, struct CardCommand *cmd);
static void WaitCard(u32 dma);
static void WriteCardCommand(struct CardCommand *cmd);
static void QueueImage(u32 offset, u32 address, int length);

/* Keep the last page clear of the running loader. / 避开正在执行的引导代码。 */
int StartCardTransfer(void)
{
    struct CardBootState *boot = (struct CardBootState *)SCRATCH;
    struct CardHeader *header = CARD_HEADER;
    volatile short *state = &boot->state;
    switch (*state) {
    case 0:
        if (boot->skipRead == 0) {
            u32 offset = header->arm9Offset;
            u32 dst = header->arm9.start;
            int length = header->arm9.length;
            int skip = 0x8000 - offset;
            if (skip < 0)
                skip = 0;
            offset += skip;
            dst += skip;
            length -= skip;
            if (dst >= 0x02000000 && dst < 0x023bfe01) {
                u32 end = dst + length;
                if (end > 0x023bfe01)
                    length -= end - 0x023bfe01;
                if (length > 0) {
                    QueueImage(offset, dst, length);
                    *state = 1;
                } else {
                    *state = 2;
                }
            } else {
                *state = 2;
            }
        } else {
            *state = 6;
        }
        break;
    case 1:
        if (IRQ_FLAGS & CARD_IRQ) {
            FinishCardTransfer();
            *state = 2;
        }
        break;
    case 2: {
        u32 offset = header->arm7Offset;
        u32 dst = header->arm7.start;
        u32 end = 0;
        int length = header->arm7.length;
        if (dst >= 0x037f8000 && dst < 0x03807e01) {
            end = dst + length;
            if (end > 0x03807e01)
                length -= end - 0x03807e01;
        }
        if (dst >= 0x02000000 && dst < 0x023bfe01) {
            end = dst + length;
            if (end > 0x023bfe01)
                length -= end - 0x023bfe01;
        }
        if (end) {
            if (length > 0) {
                QueueImage(offset, dst, length);
                *state = 3;
            } else {
                *state = 4;
            }
        } else {
            *state = 4;
        }
        break;
    }
    case 3:
        if (IRQ_FLAGS & CARD_IRQ) {
            FinishCardTransfer();
            *state = 4;
        }
        break;
    default:
        InitializeBootProcedureCallbacks();
        break;
    }
    return *state;
}

static void QueueImage(u32 offset, u32 address, int length)
{
    struct CardTransfer *t = TRANSFER;
    t->cmd.control = CARD_HEADER->control | 0xa1000000;
    t->cmd.dma = 3;
    t->cmd.read = ReadCardPage;
    t->offset = offset;
    t->dst = (u8 *)address;
    InitCardTransfer(length, t);
    t->cmd.read(t->offset, Block, t->blockSize, &t->cmd);
}

/* One IRQ per 512-byte card block. / 每次中断搬运一个 512 字节的卡带数据块。 */
void CardBlockReady(void)
{
    struct CardTransfer *t = TRANSFER;
    int size = t->blockSize;
    t->remaining -= size;
    t->offset += size;
    Arm7SwiCpuFastSet(Block, t->dst, sizeof(Block) / 4);
    t->dst += size;
    if (t->remaining > 0)
        t->cmd.read(t->offset, Block, size, &t->cmd);
    else
        IRQ_FLAGS |= CARD_IRQ;
}

static void WriteCardCommand(struct CardCommand *cmd)
{
    int i;
    WaitCard(cmd->dma);
    CARD_CTL = 0xc0;
    for (i = 0; i < 2; i++) {
        u32 word = cmd->words[1 - i];
        volatile u8 *dst = CARD_CMD + i * 4;
        dst[0] = word >> 24;
        dst[1] = word >> 16;
        dst[2] = word >> 8;
        dst[3] = word;
    }
}

static void WaitCard(u32 dma)
{
    while (CARD_ROM & 0x80000000) {}
    if (dma <= 3)
        Arm7StopDma(dma);
}

static void StartCardDma(void *dst, int size, struct CardCommand *cmd)
{
    WriteCardCommand(cmd);
    if (cmd->dma > 3)
        return;
    {
        volatile struct DmaRegisters *dma = &DMA[cmd->dma];
        dma->src = CARD_FIFO;
        dma->dst = dst;
        dma->control = 0xa7000001;
        (void)DMA->src;
    }
    CARD_ROM = cmd->control;
}

static void ReadCardPage(u32 offset, void *dst, int size, struct CardCommand *cmd)
{
    cmd->words[0] = offset << 24;
    cmd->words[1] = 0xb7000000 | (offset >> 8);
    CARD_ROM = 0x20000000;
    StartCardDma(dst, size, cmd);
}

static void InitCardTransfer(int length, struct CardTransfer *transfer)
{
    transfer->remaining = length;
    transfer->blockSize = sizeof(Block);
    WaitCard(transfer->cmd.dma);
    EnableTransferIrq();
}

static void EnableTransferIrq(void)
{
    REG_IME = 0;
    IRQ_FLAGS &= ~CARD_IRQ;
    REG_IF = CARD_IRQ;
    REG_IE |= CARD_IRQ;
    REG_IME = 1;
}

static void FinishCardTransfer(void)
{
    struct CardTransfer *t = TRANSFER;
    WaitCard(t->cmd.dma);
    DisableTransferIrq(CARD_IRQ | (1UL << 20));
}

static void DisableTransferIrq(u32 mask)
{
    u16 ime = REG_IME;
    REG_IME = 0;
    REG_IE &= ~mask;
    REG_IF = mask;
    REG_IME = ime;
}
