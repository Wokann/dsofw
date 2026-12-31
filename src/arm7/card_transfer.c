#include "hardware/interrupt.h"
#include "boot_info.h"
#include "boot_transfer.h"
#ifdef EXTEND_HOTPLUG
#include "menu_card_io.h"
u32 Arm7SwiGetCrc16(u32 seed, const volatile void *data, u32 size);
#endif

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
#ifdef EXTEND_HOTPLUG
/* 保持 BIOS 使用的固定工作区布局。 */
CHECK_SIZE(CardTransfer, 0x24);
CHECK_OFFSET(CardTransfer, cmd, 0x10);
#endif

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

#ifdef EXTEND_HOTPLUG
/* The menu's raw header probe leaves a newly inserted card in command mode.
 * The POST BIOS loader cannot be restarted, so enter main-data mode here.
 * BIOSPROT has already locked the KEY1 table when firmware runs. The matching
 * base table is linked into this image for later card insertions. */
#define HOTPLUG_SECURE ((u32 *)0x022c0000)
#define HOTPLUG_KEY_WORDS (0x1048 / sizeof(u32))
#define CARD_SEED0 (*(volatile u32 *)0x040001b0)
#define CARD_SEED1 (*(volatile u32 *)0x040001b4)
#define CARD_SEED0_HI (*(volatile u16 *)0x040001b8)
#define CARD_SEED1_HI (*(volatile u16 *)0x040001ba)
#define CARD_BUSY 0x80000000UL
#define CARD_DATA_READY 0x00800000UL
#define CARD_SEC_ENABLE 0x00006000UL

static const u32 HotplugBaseKeys[HOTPLUG_KEY_WORDS] = {
#include "arm7/bios7_keys.inc"
};
static u32 HotplugKeys[HOTPLUG_KEY_WORDS];
static u32 HotplugCode[3];
static volatile int HotplugTransferActive, HotplugTransferFault;
static volatile int checkCardPending;
static unsigned pagesSinceCheck;

void Arm7SwiWaitByLoop(u32 count);

static u32 SwapKeyWord(u32 word)
{
    return (word << 24) | ((word << 8) & 0x00ff0000UL) |
           ((word >> 8) & 0x0000ff00UL) | (word >> 24);
}

static u32 KeyFunction(u32 word)
{
    u32 value = HotplugKeys[0x012 + ((word >> 24) & 0xff)];
    value += HotplugKeys[0x112 + ((word >> 16) & 0xff)];
    value ^= HotplugKeys[0x212 + ((word >> 8) & 0xff)];
    return value + HotplugKeys[0x312 + (word & 0xff)];
}

static void CryptKeyBlock(u32 *block, int encrypt)
{
    u32 x = block[1], y = block[0], z;
    int i;
    if (encrypt) {
        for (i = 0; i < 16; i++) {
            z = HotplugKeys[i] ^ x;
            x = KeyFunction(z) ^ y;
            y = z;
        }
        block[0] = x ^ HotplugKeys[16];
        block[1] = y ^ HotplugKeys[17];
    } else {
        for (i = 17; i > 1; i--) {
            z = HotplugKeys[i] ^ x;
            x = KeyFunction(z) ^ y;
            y = z;
        }
        block[0] = x ^ HotplugKeys[1];
        block[1] = y ^ HotplugKeys[0];
    }
}

static void ApplyCardKeycode(void)
{
    u32 block[2];
    int i;
    block[0] = 0;
    block[1] = 0;
    CryptKeyBlock(&HotplugCode[1], 1);
    CryptKeyBlock(HotplugCode, 1);
    for (i = 0; i < 0x12; i++)
        HotplugKeys[i] ^= SwapKeyWord(HotplugCode[i & 1]);
    for (i = 0; i < 0x412; i += 2) {
        CryptKeyBlock(block, 1);
        HotplugKeys[i] = block[1];
        HotplugKeys[i + 1] = block[0];
    }
}

static int InitCardKeycode(u32 gameCode, int level)
{
    int i;
    for (i = 0; i < HOTPLUG_KEY_WORDS; i++)
        HotplugKeys[i] = HotplugBaseKeys[i];
    if (HotplugKeys[0] != 0x5f20d599)
        return 0;
    HotplugCode[0] = gameCode;
    HotplugCode[1] = gameCode >> 1;
    HotplugCode[2] = gameCode << 1;
    ApplyCardKeycode();
    ApplyCardKeycode();
    HotplugCode[1] <<= 1;
    HotplugCode[2] >>= 1;
    if (level == 3)
        ApplyCardKeycode();
    return 1;
}

/* Poll without the card IRQ: CardBlockReady advances the game loader.
 * 探测期间关闭卡带中断，避免误推进游戏装载。 */
static int ReadMenuBlock(u8 command, u32 offset, u32 flags, volatile u32 *dst, unsigned words)
{
    unsigned i, seen = 0, timeout = 0x40000;
    if (!(EXMEMCNT & SLOT1_ARM7) || (CARD_ROM & CARD_BUSY))
        return 0;
    CARD_CTL = 0x80;
    CARD_CMD[0] = command;
    for (i = 1; i <= 4; ++i)
        CARD_CMD[i] = offset >> (32 - i * 8);
    for (; i < 8; ++i)
        CARD_CMD[i] = 0;
    CARD_ROM = flags;
    while (timeout--) {
        u32 status = CARD_ROM;
        if (status & CARD_DATA_READY) {
            u32 word = *CARD_FIFO;
            if (seen < words)
                dst[seen] = word;
            ++seen;
        }
        if (!(status & CARD_BUSY))
            return !words || seen == words;
    }
    CARD_ROM = 0;
    return 0;
}

void ServeMenuCardRead(volatile struct MenuCardRead *read, unsigned tag)
{
    int ok = 0;
    u32 ticket = read->ticket;
    if (read->result != MENU_PENDING || ((ticket ^ tag) & MENU_TAG_MASK))
        return;
    if ((tag & MENU_DRAIN) || !read->owner || read->owner != CARD_LOCK->owner) {
        read->result = CardReply(ticket, MENU_FAILED);
        return;
    }

    switch (read->op) {
    case MENU_PROBE:
        if (!ReadMenuBlock(0x9f, 0, 0xad180000, 0, 0) ||
            !ReadMenuBlock(0x00, 0, 0xa93f1fff, read->data, 128))
            break;
        /* BIOS7 checksums the raw header before deriving the ID read timing.
         * 先计算原始卡头的 CRC16，再按卡头时序读取芯片 ID。 */
        read->headerCrc = (u16)Arm7SwiGetCrc16(0xffff, read->data, 0x15e);
        ok = ReadMenuBlock(0x90, 0, (read->data[0x60 / 4] & 0x083f1fffUL) | 0xa7000000,
                           &read->chipId, 1);
        if (!ok) {
            /* A complete header is a timing hint only. / 只有卡头时仅用于延后重试。 */
            read->result = CardReply(ticket, MENU_HEADER_ONLY);
            return;
        }
        break;
    case MENU_PRESENCE:
        ok = ReadMenuBlock(0x90, 0, 0xaf3f1fff, read->data, 1);
        break;
    case MENU_ID:
        ok = ReadMenuBlock(0xb8, 0, read->timing | 0xa7000000, read->data, 1);
        break;
    case MENU_PAGE:
        ok = ReadMenuBlock(0xb7, read->offset, read->timing | 0xa1000000, read->data, 128);
        break;
    }
    read->result = CardReply(ticket, ok ? MENU_OK : MENU_FAILED);
}

static void WriteHotplugCommand(const u8 *command)
{
    int i;
    CARD_CTL = 0xc0;
    for (i = 0; i < 8; i++)
        CARD_CMD[i] = command[7 - i];
}

static int TransferHotplugCommand(const u8 *command, u32 flags, u32 *dst, unsigned words)
{
    unsigned seen = 0, timeout = 0x800000;
    WriteHotplugCommand(command);
    CARD_ROM = flags;
    while (timeout--) {
        u32 status = CARD_ROM;
        if (!(timeout & 0xff) && (BOOT_FLAGS & BOOT_CARD_CANCEL)) {
            CARD_ROM = 0;
            return 0;
        }
        if (status & CARD_DATA_READY) {
            u32 word = *CARD_FIFO;
            if (dst && seen < words)
                dst[seen] = word;
            seen++;
        }
        if (!(status & CARD_BUSY))
            return seen == words;
    }
    CARD_ROM = 0;
    return 0;
}

static void MakeEncryptedCommand(u8 *command, u8 opcode, u32 block, u32 *counter)
{
    u32 iii = 4;
    u32 jjj = 4;
    u32 words[2];
    if (opcode != 0x20)
        block = 4;
    command[7] = (u8)(opcode | (block >> 12));
    command[6] = (u8)(block >> 4);
    command[5] = (u8)((block << 4) | (iii >> 8));
    command[4] = (u8)iii;
    command[3] = (u8)(jjj >> 4);
    command[2] = (u8)((jjj << 4) | (*counter >> 16));
    command[1] = (u8)(*counter >> 8);
    command[0] = (u8)*counter;
    /* The byte array is word aligned only through this local word copy. */
    words[0] = (u32)command[0] | ((u32)command[1] << 8) |
               ((u32)command[2] << 16) | ((u32)command[3] << 24);
    words[1] = (u32)command[4] | ((u32)command[5] << 8) |
               ((u32)command[6] << 16) | ((u32)command[7] << 24);
    CryptKeyBlock(words, 1);
    for (iii = 0; iii < 8; iii++)
        command[iii] = (u8)(words[iii >> 2] >> ((iii & 3) * 8));
    (*counter)++;
}

static void WaitSecureDelay(u16 delay)
{
    Arm7SwiWaitByLoop(((u32)(delay & 0x3fff) + 2) * 64);
}

/* Called with the ARM7 card lock held. The 16 KiB secure buffer is in the
 * already consumed UI staging area; it is copied to the game image before
 * the ordinary DMA loader can reuse that same staging range. */
int InitHotplugCard(void)
{
    const struct CardHeader *header = CARD_HEADER;
    const u8 *bytes = (const u8 *)header;
    u8 command[8];
    u32 counter = 4, chipId = SCRATCH->info.cardId;
    u32 gameCode = *(const u32 *)(bytes + 12);
    u32 keyFlags, secureFlags, normalFlags, id;
    u32 offset, count, i, seedIndex, seedWord;
    int normalChip = (chipId & 0x80000000UL) != 0;

    if (!chipId || chipId == 0xffffffff) {
        return 0;
    }
    if (header->arm9Offset < 0x4000 || header->arm9Offset > 0x8000) {
        return 0;
    }
    if (!InitCardKeycode(gameCode, 2)) {
        return 0;
    }
    normalFlags = header->control & ~0x07000000UL;
    keyFlags = 0xa0000000UL | (header->control & 0x48000000UL) |
        ((header->key1Control & 0x08001fffUL) +
         ((header->key1Control & 0x003f0000UL) >> 16));
    if (!normalChip)
        keyFlags |= 0x10000000UL;
    for (i = 0; i < 8; i++)
        command[i] = 4;
    command[7] = 0x3c;
    command[6] = 0;
    command[5] = 0x40;
    command[4] = 4;
    command[3] = 0;
    command[2] = 0;
    command[1] = 4;
    if (!TransferHotplugCommand(command,
        (header->control & 0x48000000UL) | 0xa0000000UL, 0, 0))
        return 0;

    MakeEncryptedCommand(command, 0x40, 0, &counter);
    if (normalChip) {
        if (!TransferHotplugCommand(command, keyFlags, 0, 0))
            return 0;
        WaitSecureDelay(*(const u16 *)(bytes + 0x6e));
    }
    if (!TransferHotplugCommand(command, keyFlags, 0, 0))
        return 0;

    CARD_ROM = 0;
    seedIndex = bytes[0x13] & 7;
    seedWord = seedIndex < 4 ? 0xb15a4de8UL : 0xd5998f17UL;
    CARD_SEED0 = ((seedWord >> ((seedIndex & 3) * 8)) & 0xff) |
                 (4UL << 15) | (4UL << 27) | 0x6000;
    CARD_SEED1 = 0x879b9b05;
    CARD_SEED0_HI = 0;
    CARD_SEED1_HI = 0x5c;
    CARD_ROM = 0x2000e000;
    keyFlags |= CARD_SEC_ENABLE;

    MakeEncryptedCommand(command, 0x10, 0, &counter);
    if (normalChip) {
        if (!TransferHotplugCommand(command, keyFlags, 0, 0))
            return 0;
        WaitSecureDelay(*(const u16 *)(bytes + 0x6e));
    }
    if (!TransferHotplugCommand(command, keyFlags | 0x07000000UL, &id, 1))
        return 0;

    secureFlags = 0xa0006000UL | (header->key1Control & 0x083f1fffUL);
    if (!normalChip)
        secureFlags |= 0x10000000UL;
    for (i = 4; i < 8; i++) {
        MakeEncryptedCommand(command, 0x20, i, &counter);
        if (normalChip) {
            if (!TransferHotplugCommand(command, secureFlags, 0, 0))
                return 0;
            WaitSecureDelay(*(const u16 *)(bytes + 0x6e));
            for (count = 0; count < 8; count++)
                if (!TransferHotplugCommand(command, secureFlags | 0x01000000UL,
                    HOTPLUG_SECURE + (i - 4) * 0x400 + count * 0x80, 0x80))
                    return 0;
        } else if (!TransferHotplugCommand(command, secureFlags | 0x04000000UL,
            HOTPLUG_SECURE + (i - 4) * 0x400, 0x400)) {
            return 0;
        }
    }

    MakeEncryptedCommand(command, 0xa0, 0, &counter);
    if (normalChip) {
        if (!TransferHotplugCommand(command, keyFlags, 0, 0))
            return 0;
        WaitSecureDelay(*(const u16 *)(bytes + 0x6e));
    }
    if (!TransferHotplugCommand(command, keyFlags, 0, 0))
        return 0;

    /* Confirm that B8 now answers in main-data mode before loading memory. */
    for (i = 0; i < 8; i++)
        command[i] = 0;
    command[7] = 0xb8;
    if (!TransferHotplugCommand(command, normalFlags | 0xa7000000UL, &id, 1) || id != chipId)
        return 0;

    CryptKeyBlock(HOTPLUG_SECURE, 0);
    if (!InitCardKeycode(gameCode, 3))
        return 0;
    for (i = 0; i < 0x800 / 8; i++)
        CryptKeyBlock(HOTPLUG_SECURE + i * 2, 0);
    if (HOTPLUG_SECURE[0] != 0x72636e65 || HOTPLUG_SECURE[1] != 0x6a624f79)
        return 0;
    HOTPLUG_SECURE[0] = HOTPLUG_SECURE[1] = 0xe7ffdeff;

    offset = header->arm9Offset - 0x4000;
    count = 0x4000 - offset;
    if (count > header->arm9.length)
        count = header->arm9.length;
    for (i = 0; i < count / 4; i++)
        ((u32 *)header->arm9.start)[i] = HOTPLUG_SECURE[(offset / 4) + i];
    return 1;
}

void ResetHotplugTransferState(int inserted)
{
    struct CardBootState *boot = (struct CardBootState *)SCRATCH;
    if (inserted) {
        boot->skipRead = 0;
        boot->state = 0;
    }
    IRQ_FLAGS &= ~CARD_IRQ;
    HotplugTransferFault = 0;
    pagesSinceCheck = 0;
    checkCardPending = 0;
    HotplugTransferActive = 1;
}

int HotplugTransferFailed(void)
{
    return HotplugTransferFault;
}

void FinishHotplugTransfer(void)
{
    HotplugTransferActive = 0;
}

void AbortHotplugTransfer(void)
{
    DisableTransferIrq(CARD_IRQ);
    HotplugTransferActive = 0;
    checkCardPending = 0;
    CARD_ROM = 0;
    Arm7StopDma(3);
    IRQ_FLAGS &= ~CARD_IRQ;
    REG_IF = CARD_IRQ;
}

/* Run the ID check between pages, outside the interrupt handler. */
static void ResumeHotplugPages(void)
{
    u8 idCommand[8];
    struct CardTransfer *t = TRANSFER;
    u32 id;
    int i;

    for (i = 0; i < 8; i++)
        idCommand[i] = 0;
    idCommand[7] = 0xb8;

    checkCardPending = 0;
    FinishCardTransfer();
    if (HotplugTransferFault ||
        !TransferHotplugCommand(idCommand, CARD_HEADER->control | 0xa7000000, &id, 1) ||
        id != SCRATCH->info.cardId) {
        HotplugTransferFault = 1;
        return;
    }
    EnableTransferIrq();
    t->cmd.read(t->offset, Block, t->blockSize, &t->cmd);
}
#endif

/* Keep the last page clear of the running loader. / 避开正在执行的引导代码。 */
int StartCardTransfer(void)
{
    struct CardBootState *boot = (struct CardBootState *)SCRATCH;
    struct CardHeader *header = CARD_HEADER;
    volatile short *state = &boot->state;
#ifdef EXTEND_HOTPLUG
    if (HotplugTransferActive && checkCardPending) {
        ResumeHotplugPages();
        return *state;
    }
#endif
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
#ifdef EXTEND_HOTPLUG
    if (HotplugTransferActive && t->remaining < size) {
        int i;
        for (i = 0; i < t->remaining; i++)
            t->dst[i] = ((const u8 *)Block)[i];
        t->remaining = 0;
        IRQ_FLAGS |= CARD_IRQ;
        return;
    }
#endif
    t->remaining -= size;
    t->offset += size;
    Arm7SwiCpuFastSet(Block, t->dst, sizeof(Block) / 4);
    t->dst += size;
#ifdef EXTEND_HOTPLUG
    if (HotplugTransferActive && t->remaining > 0 && ++pagesSinceCheck >= 128) {
        pagesSinceCheck = 0;
        checkCardPending = 1;
        return;
    }
#endif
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
#ifdef EXTEND_HOTPLUG
    unsigned timeout = 0x800000;
    while (CARD_ROM & 0x80000000) {
        if (HotplugTransferActive && !--timeout) {
            CARD_ROM = 0;
            HotplugTransferFault = 1;
            break;
        }
    }
#else
    while (CARD_ROM & 0x80000000) {}
#endif
    if (dma <= 3)
        Arm7StopDma(dma);
}

static void StartCardDma(void *dst, int size, struct CardCommand *cmd)
{
    WriteCardCommand(cmd);
#ifdef EXTEND_HOTPLUG
    if (HotplugTransferFault)
        return;
#endif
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
