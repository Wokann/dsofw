#include "hardware/interrupt.h"
#include "pxi_fifo.h"
#include "spi.h"
#include "arm7_irq.h"
#include "arm7_keys.h"
#ifdef EXTEND_HOTPLUG
#include "boot_transfer.h"
#endif

enum { PMIC_CONTROL, PMIC_BATTERY, PMIC_AMPLIFIER, PMIC_GAIN };
enum { SPI_READ = 0x80, SPI_1MHZ = 2 };
enum {
    SOUND = 1, MUTE = 2, LOWER_LIGHT = 4, UPPER_LIGHT = 8,
    LED_BLINK = 0x10, LED_RATE = 0x20, POWER_OFF = 0x40
};

struct PmicWork {
    u16 words[16];
    int operation;
    u32 value, reg;
};

struct PmicWork Pmic;
int PmicReady;
u16 WakeSources __attribute__((aligned(4)));
u16 WakeKeys __attribute__((aligned(4)));
extern int CurrentLedMode;

void SetLedPattern(int pattern);
void PowerDownSound(void);
void Arm7HaltUntilReset(void);
void SetPmicControlBits(u8 mask);
void ClearPmicControlBits(u8 mask);
void SetPmicLed(int mode);

enum { PM_SYNC = 0x60, PM_SLEEP, PM_WAKE, PM_UTILITY, PM_WRITE, PM_READ, PM_LED, PM_PATTERN };

#define KEY_CONTROL (*(volatile u16 *)0x04000132)
#define RCNT (*(volatile u16 *)0x04000134)

u8 ReadPmicRegister(u16 reg);
void WritePmicRegister(u16 reg, u8 value);
void PowerUpSound(void);
void SendPmicPacket(u32 flags, u32 index, u32 value);
void SwiStop(void);

static inline u16 SetMasterIrq(u16 value)
{
    u16 old = REG_IME;
    REG_IME = value;
    return old;
}

void EnterArm7Sleep(void)
{
    u16 ime = SetMasterIrq(0);
    u32 mask = Arm7DisableIrq();
    u32 irqs = Arm7DisableIrqMask(0x01ffffff);
    u8 control = ReadPmicRegister(PMIC_CONTROL);
    /* Only the RTC wake path saves RCNT. V1 always writes r5 on wake.
     * 只有 RTC 唤醒路径保存 RCNT，唤醒后 V1 总会把 r5 写回。 */
#ifdef EXTEND_HOTPLUG
    u16 rcnt = RCNT;
#else
    u16 rcnt;
#endif

    SetLedPattern(2);
    SetPmicLed(2);
    SetPmicLed(2);
    PowerDownSound();
    ClearPmicControlBits(SOUND);

    if (WakeSources & 1) {
        KEY_CONTROL = WakeKeys | 0x4000;
        Arm7EnableIrqMask(1 << 12);
    }
    if (WakeSources & 4)
        Arm7EnableIrqMask(1 << 22);
    if (WakeSources & 2) {
#ifndef EXTEND_HOTPLUG
        rcnt = RCNT;
#endif
        Arm7SetRcntMode(RCNT_GPIO);
    #if (FW_REGION == INTL && FW_INTL_VERSION == 5) || defined(USG)
        Arm7UpdateRcnt(0x40, 0);
    #elif (FW_REGION == INTL && FW_INTL_VERSION <= 4) || (FW_REGION == IQUE && defined(NTR))
        Arm7UpdateRcnt(0x40, 0x40);
    #endif
        Arm7UpdateRcnt(0x100, 0x100);
        Arm7EnableIrqMask(1 << 7);
    }
#ifndef EXTEND_HOTPLUG
    if (WakeSources & 8)
        Arm7EnableIrqMask(1 << 20);
#endif
    if (WakeSources & 16)
        Arm7EnableIrqMask(1 << 13);

#ifdef EXTEND_HOTPLUG
    if (WakeSources & 8) {
        /* Sample IF before IRQ dispatch acknowledges it. Keep the LCD off
         * for a card-only wake and leave lid/RTC requests pending.
         * 先锁存卡槽事件。仅卡槽唤醒时保持熄屏，不吞掉开盖或闹钟。 */
        REG_IF = 1 << 20;
        REG_IE |= 1 << 20;
    } else
#endif
        Arm7RestoreIrq(mask);
    SetMasterIrq(1);
    SwiStop();
#ifdef EXTEND_HOTPLUG
    if (WakeSources & 8) {
        REG_IE &= ~(1 << 20);
        if (REG_IF & (1 << 20)) {
            REG_IF = 1 << 20;
            Arm7OrSharedEventFlags(BOOT_SLOT1_FAILED);
            if ((KEY_XY & 0x80) && !(REG_IE & REG_IF))
                SwiStop();
        }
        Arm7RestoreIrq(mask);
    }
#endif
    WritePmicRegister(PMIC_CONTROL, control);
    RCNT = rcnt;
    SetPmicControlBits(SOUND);
    PowerUpSound();
    Pmic.operation = 0;
    SendPmicPacket(PM_WAKE, 0, 0);
    Arm7DisableIrq();
    Arm7EnableIrqMask(irqs);
    Arm7RestoreIrq(mask);
    SetMasterIrq(ime);
}

void RunPowerUtility(u32 command)
{
    switch (command) {
    case 1:
        SetLedPattern(1);
        SetPmicLed(1);
        break;
    case 2:
        SetLedPattern(3);
        SetPmicLed(3);
        break;
    case 3:
        SetLedPattern(2);
        SetPmicLed(2);
        break;
    case 4: SetPmicControlBits(LOWER_LIGHT); break;
    case 5: ClearPmicControlBits(LOWER_LIGHT); break;
    case 6: SetPmicControlBits(UPPER_LIGHT); break;
    case 7: ClearPmicControlBits(UPPER_LIGHT); break;
    case 8: SetPmicControlBits(LOWER_LIGHT | UPPER_LIGHT); break;
    case 9: ClearPmicControlBits(LOWER_LIGHT | UPPER_LIGHT); break;
    case 10: SetPmicControlBits(SOUND); break;
    case 11: ClearPmicControlBits(SOUND); break;
    case 12: SetPmicControlBits(MUTE); break;
    case 13: ClearPmicControlBits(MUTE); break;
    case 15: ClearPmicControlBits(POWER_OFF); break;
    case 14:
        PowerDownSound();
        ClearPmicControlBits(SOUND);
        SetPmicControlBits(POWER_OFF);
        break;
    }
}

void SetPmicLed(int mode)
{
    switch (mode) {
    case 1:
        ClearPmicControlBits(LED_BLINK);
        break;
    case 3:
        SetPmicControlBits(LED_BLINK | LED_RATE);
        break;
    case 2:
        ClearPmicControlBits(LED_RATE);
        SetPmicControlBits(LED_BLINK);
        break;
    default:
        Arm7HaltUntilReset();
        break;
    }
    CurrentLedMode = mode;
}

void SetPmicSpiHold(int hold)
{
    SPI_CONTROL = SPI_ENABLE | SPI_1MHZ | (hold * SPI_HOLD);
}

static inline void WriteSpi(u8 value)
{
    SPI_DATA = value & 0xff;
}

void WritePmicRegister(u16 reg, u8 value)
{
    WaitSpi();
    SetPmicSpiHold(1);
    WriteSpi(reg);
    WaitSpi();
    SetPmicSpiHold(0);
    WriteSpi(value);
}

u8 ReadPmicRegister(u16 reg)
{
    /* Keep chip select active across the address and data bytes. / 地址和数据传输期间保持片选。 */
    WaitSpi();
    SetPmicSpiHold(1);
    WriteSpi(reg | SPI_READ);
    WaitSpi();
    SetPmicSpiHold(0);
    WriteSpi(0);
    WaitSpi();
    return ReadSpiByte();
}

void SetPmicControlBits(u8 mask)
{
    u8 control = ReadPmicRegister(PMIC_CONTROL);
    control |= mask;
    WritePmicRegister(PMIC_CONTROL, control);
}

void ClearPmicControlBits(u8 mask)
{
    u8 control = ReadPmicRegister(PMIC_CONTROL);
    control &= ~mask;
    WritePmicRegister(PMIC_CONTROL, control);
}

void SendPmicWord(u32 data)
{
    while (Arm7SendPxiWord(8, data, 0) != 0) {}
}

void SendPmicPacket(u32 flags, u32 index, u32 value)
{
    /* V1 masks before shifting, so only the low word survives. / V1 先掩码再移位，实际只保留低 16 位。 */
    SendPmicWord(((flags & 0x03c00000) << 22) | ((index & 0x003f0000) << 16) | (value & 0xffff));
}

void InitPmic(void)
{
    int i;

    PmicReady = 1;
    Pmic.operation = 0;
    for (i = 0; i < 16; i++)
        Pmic.words[i] = 0;
}

int GetLedPattern(void);

void ReceivePowerWord(u32 data)
{
    u16 command;
    u32 first;
    int i;

    /* The last word queues the assembled command. / 收齐最后一字后才将命令入队。 */
    if (data & START_WORD) {
        for (i = 0; i < 16; i++)
            Pmic.words[i] = 0;
    }
    Pmic.words[(data & 0x000f0000) >> 16] = data;
    if (!(data & END_WORD))
        return;
    first = Pmic.words[0];
    command = (first & 0xff00) >> 8;
    switch (command) {
    case PM_SYNC:
        ReplySpi(PM_SYNC, 0);
        break;
    case PM_SLEEP:
        if (!QueueSpiTask(POWER_DEVICE, command, 2, first & 0xff, Pmic.words[1] & 0xffff))
            ReplySpi(command, BUSY);
        break;
    case PM_WRITE:
        if (!QueueSpiTask(POWER_DEVICE, command, 2, first & 0xff, Pmic.words[1] & 0xffff))
            ReplySpi(command, BUSY);
        break;
    case PM_READ:
        if (!QueueSpiTask(POWER_DEVICE, command, 1, first & 0xffff))
            ReplySpi(command, BUSY);
        break;
    case PM_UTILITY:
        if (!QueueSpiTask(POWER_DEVICE, command, 1, ((first & 0xff) << 16) | (Pmic.words[1] & 0xffff)))
            ReplySpi(command, BUSY);
        break;
    case PM_LED:
        SetLedPattern(first & 0xff);
        ReplySpi(PM_LED, 0);
        break;
    case PM_PATTERN:
        ReplySpi(PM_PATTERN, GetLedPattern());
        break;
    default:
        ReplySpi(command, UNKNOWN_COMMAND);
        break;
    }
}

void ExecutePowerTask(struct SpiTask *task)
{
    u32 mask = Arm7DisableIrq();

    if (!SpiAvailable(POWER_DEVICE)) {
        Arm7RestoreIrq(mask);
        ReplySpi(task->command, BUSY);
        return;
    }
    ClaimSpi(POWER_DEVICE);
    Arm7RestoreIrq(mask);

    switch (task->command) {
    case PM_SLEEP:
        Pmic.operation = 1;
        WakeSources = task->args[0];
        WakeKeys = task->args[1];
        EnterArm7Sleep();
        break;
    case PM_WRITE:
        Pmic.operation = 4;
        Pmic.reg = task->args[0];
        Pmic.value = task->args[1];
        WritePmicRegister(Pmic.reg, Pmic.value);
        ReplySpi(PM_WRITE, 0);
        break;
    case PM_READ: {
        u16 reg;
        u8 value;

        Pmic.operation = 3;
        Pmic.reg = task->args[0];
        reg = Pmic.reg;
        value = ReadPmicRegister(reg);
        ReplySpi(0x70 + reg, value);
        break;
    }
    case PM_UTILITY:
        Pmic.operation = 2;
        Pmic.value = task->args[0];
        RunPowerUtility(Pmic.value);
        ReplySpi(PM_UTILITY, 0);
        break;
    case PM_LED:
        SetPmicLed(task->args[0]);
        break;
    default:
        ReplySpi(task->command, UNKNOWN_COMMAND);
        break;
    }
    ReleaseSpi(POWER_DEVICE);
}
