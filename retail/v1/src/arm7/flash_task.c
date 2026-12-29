#include "spi.h"

enum {
    WRITE_ENABLE = 0x20, WRITE_DISABLE, READ_STATUS, READ_DATA,
    WRITE_PAGE = 0x25, ERASE_PAGE = 0x27
};
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    enum { ERASE_CHIP = 0x2b, READ_ID, SEND_FF };
#endif

enum { WRITE_IN_PROGRESS = 1, WRITE_ENABLED = 2 };

/* The status byte occupies the low half of a 16-bit slot.
 * 状态字节位于半字的低八位，只检查最低两位。 */
union FlashStatus {
    u8 low;
    u16 word;
};

static int FlashReady(void);
static int FlashWritable(void);

extern u16 FlashWords[16];

void ReceiveFlashWord(u32 word)
{
    int i;
    /* V1 queues three words even when a command leaves some slots unset.
     * V1 固定传三个参数槽。执行端只读取当前命令赋值的字段。 */
    u32 address, buffer, size;
    u16 command;

    if (word & START_WORD) {
        for (i = 0; i < 16; i++)
            FlashWords[i] = 0;
    }
    FlashWords[(word & 0xf0000) >> 16] = word;
    if (!(word & END_WORD))
        return;
    command = (FlashWords[0] & 0xff00) >> 8;

    switch (command) {
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    case READ_ID:
#endif
    case READ_STATUS:
        buffer = ((FlashWords[0] & 0xffUL) << 24) | (FlashWords[1] << 8) |
                 ((FlashWords[2] & 0xff00UL) >> 8);
        if (buffer < 0x02000000 || buffer >= 0x02400000) {
            ReplySpi(command, BAD_ARGUMENT);
            return;
        }
        break;
    case READ_DATA:
        buffer = ((u32)FlashWords[4] << 16) | FlashWords[5];
        if (buffer < 0x02000000 || buffer >= 0x02400000) {
            ReplySpi(command, BAD_ARGUMENT);
            return;
        }
        address = ((FlashWords[0] & 0xffUL) << 16) | FlashWords[1];
        size = ((u32)FlashWords[2] << 16) | FlashWords[3];
        break;
    case WRITE_PAGE:
        buffer = ((u32)FlashWords[3] << 16) | FlashWords[4];
        if (buffer < 0x02000000 || buffer >= 0x02400000) {
            ReplySpi(command, BAD_ARGUMENT);
            return;
        }
        address = ((FlashWords[0] & 0xffUL) << 16) | FlashWords[1];
        size = FlashWords[2];
        break;
    case ERASE_PAGE:
        address = ((FlashWords[0] & 0xffUL) << 16) | FlashWords[1];
        break;
    }

    if (!QueueSpiTask(FLASH_DEVICE, command, 3, address, size, buffer))
        ReplySpi(command, BUSY);
}

void ExecuteFlashTask(struct SpiTask *task)
{
    u32 mask = Arm7DisableIrq();

    if (!SpiAvailable(FLASH_DEVICE)) {
        Arm7RestoreIrq(mask);
        ReplySpi(task->command, BUSY);
        return;
    }
    ClaimSpi(FLASH_DEVICE);
    Arm7RestoreIrq(mask);

    switch (task->command) {
    case WRITE_ENABLE:
        EnableFlashWrite();
        break;
    case WRITE_DISABLE:
        DisableFlashWrite();
        break;
    case READ_STATUS:
        ReadFlashStatus((u8 *)task->args[2]);
        break;
    case READ_DATA:
        if (!FlashReady()) {
            ReplySpi(task->command, BAD_STATE);
            ReleaseSpi(FLASH_DEVICE);
            return;
        }
        Arm7ReadFlash(task->args[0], task->args[1], (u8 *)task->args[2]);
        break;
    case WRITE_PAGE:
        if (!FlashWritable()) {
            ReplySpi(task->command, BAD_STATE);
            ReleaseSpi(FLASH_DEVICE);
            return;
        }
        WriteFlashPage(task->args[0], task->args[1], (const u8 *)task->args[2]);
        break;
    case ERASE_PAGE:
        if (!FlashWritable()) {
            ReplySpi(task->command, BAD_STATE);
            ReleaseSpi(FLASH_DEVICE);
            return;
        }
        EraseFlashPage(task->args[0]);
        break;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    case ERASE_CHIP:
        if (!FlashWritable()) {
            ReplySpi(task->command, BAD_STATE);
            ReleaseSpi(FLASH_DEVICE);
            return;
        }
        EraseFlashChip();
        break;
    case READ_ID:
        ReadFlashId((u8 *)task->args[2]);
        break;
    case SEND_FF:
        SendFlashFF();
        break;
#endif
    default:
        ReleaseSpi(FLASH_DEVICE);
        ReplySpi(task->command, UNKNOWN_COMMAND);
        return;
    }
    ReplySpi(task->command, 0);
    ReleaseSpi(FLASH_DEVICE);
}

static int FlashReady(void)
{
    union FlashStatus status;

    ReadFlashStatus(&status.low);
    if (status.word & WRITE_IN_PROGRESS)
        return 0;
    return 1;
}

static int FlashWritable(void)
{
    union FlashStatus status;

    ReadFlashStatus(&status.low);
    if (status.word & WRITE_IN_PROGRESS)
        return 0;
    if (!(status.word & WRITE_ENABLED))
        return 0;
    return 1;
}
