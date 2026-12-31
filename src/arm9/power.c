#include "hardware/interrupt.h"
#include "backlight.h"
#include "thread.h"
#ifdef EXTEND_HOTPLUG
#include "boot_launch.h"
#include "menu_cards.h"
#endif

#define REG_POWER (*(volatile u16 *)0x04000304)
#define VBLANK_COUNT (*(volatile u32 *)0x027ffc3c)

enum { POWER_TAG = 8, POWER_OK = 0, POWER_BUSY = 1, POWER_ERROR = 2, POWER_INVALID = 0xffff };
enum { WAKE_CARD = 8, WAKE_CARTRIDGE = 16, IRQ_CARD = 1 << 20, IRQ_FIFO = 1 << 18 };
enum { PM_SYNC = 0x60, PM_SLEEP, PM_WAKE, PM_UTILITY, PM_WRITE, PM_READ = 0x65, PM_PATTERN = 0x67 };
enum { PACKET_START = 1 << 25, PACKET_END = 1 << 24, SECOND_WORD = 1 << 16 };

enum {
    LED_ON = 1, LED_PATTERN_3, LED_PATTERN_2,
    LIGHT_BOTTOM_ON, LIGHT_BOTTOM_OFF, LIGHT_TOP_ON, LIGHT_TOP_OFF,
    LIGHT_BOTH_ON, LIGHT_BOTH_OFF, POWER_OFF = 14
};

typedef void (*PowerCallback)(int result, void *arg);

struct PowerRequest {
    volatile int busy;
    PowerCallback callback;
    void *arg;
    int *pattern;
};

struct RegisterRead {
    u16 ready;
    u16 *value;
};

u16 PowerInitialized;
u32 LcdOffFrame;
volatile int SleepReady;
volatile int WakeReceived;
struct PowerRequest Power;
struct Mutex PowerMutex;
struct RegisterRead RegisterReads[4];

void InitPxi(void);
void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
int IsPxiCallbackReady(u32 tag, u32 cpu);
int SendPxiWord(u32 tag, u32 data, int error);
u32 Arm9SetIrqMask(u32 bits);
u32 Arm9DisableIrqs(u32 bits);
void Arm9WaitForInterrupt(void);
void Arm9BusyWaitByLoop4(u32 cycles);
int IsSlot2Present(void);

static void ReceivePowerReply(u32 tag, u32 data, int error);
static int SetLcdPower(int on, int led, int force, int wait);
static void SendPowerWord(u32 data);
static int SetBacklightAsync(int screen, int enabled, PowerCallback callback, void *arg);
static int SetLedAsync(int led, PowerCallback callback, void *arg);
static int ReadPowerRegisterAsync(u32 reg, u16 *value, PowerCallback callback, void *arg);
static int RequestPowerOffAsync(PowerCallback callback, void *arg);

static int BeginPowerRequest(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (Power.busy) {
        Arm9RestoreIrqMask(mask);
        return 0;
    }
    Power.busy = 1;
    Arm9RestoreIrqMask(mask);
    return 1;
}

static void WaitPowerReply(void)
{
    struct PowerRequest *request = &Power;
    while (request->busy) {}
}

static void StorePowerResult(int result, void *arg)
{
    *(int *)arg = result;
}

static void CompletePowerRequest(int result)
{
    PowerCallback callback = Power.callback;
    void *arg = Power.arg;

    if (Power.busy)
        Power.busy = 0;
    if (callback) {
        Power.callback = 0;
        callback(result, arg);
    }
}

void InitPowerManagement(void)
{
    int i;

    if (PowerInitialized)
        return;
    PowerInitialized = 1;
    Power.busy = 0;
    Power.callback = 0;
    InitPxi();
    while (!IsPxiCallbackReady(POWER_TAG, 1)) {}
    Arm9SetPxiReceiveCallback(POWER_TAG, ReceivePowerReply);
    for (i = 0; i < 4; i++)
        RegisterReads[i].ready = 0;
    InitMutex(&PowerMutex);
    LcdOffFrame = VBLANK_COUNT;
}

static void ReceivePowerReply(u32 tag, u32 data, int error)
{
    u16 command;
    u16 result;

    if (error) {
        CompletePowerRequest(POWER_ERROR);
        return;
    }
    command = (data & 0x7f00) >> 8;
    result = data & 0xff;
    /* ARM7 returns register n as command 0x70 + n. / 回包命令的低两位对应寄存器编号。 */
    if (command >= 0x70 && command <= 0x73) {
        u16 value = result & 0xff;
        int reg = command - 0x70;
        if (RegisterReads[reg].value)
            *RegisterReads[reg].value = value;
        RegisterReads[reg].ready = 1;
        result = POWER_OK;
    } else if (command == PM_SYNC) {
        SleepReady = 1;
    } else if (command == PM_WAKE) {
        WakeReceived = 1;
    } else if (command == PM_PATTERN) {
        if (Power.pattern)
            *Power.pattern = result;
        result = POWER_OK;
    }
    CompletePowerRequest(result);
}

static int RequestSleep(u16 triggers, u16 keys)
{
    if (!BeginPowerRequest())
        return POWER_BUSY;
    /* Synchronize before disabling the LCD. / 等待 ARM7 确认后再关 LCD。 */
    SleepReady = 0;
    SendPowerWord(PACKET_START | PACKET_END | (PM_SYNC << 8));
    while (!SleepReady) {}
    SleepReady = 0;
    WakeReceived = 0;
    SetLcdPower(0, 2, 0, 0);
    SendPowerWord(PACKET_START | (PM_SLEEP << 8) | (triggers & 0xff));
    SendPowerWord(PACKET_END | SECOND_WORD | (keys & 0xffff));
    return POWER_OK;
}

static int SendPowerUtility(u32 command, PowerCallback callback, void *arg)
{
    if (!BeginPowerRequest())
        return POWER_BUSY;
    Power.callback = callback;
    Power.arg = arg;
    SendPowerWord(PACKET_START | (PM_UTILITY << 8) | ((command >> 16) & 0xff));
    SendPowerWord(PACKET_END | SECOND_WORD | (command & 0xffff));
    return POWER_OK;
}

static int ReadPowerRegisterAsync(u32 reg, u16 *value, PowerCallback callback, void *arg)
{
    if (!BeginPowerRequest())
        return POWER_BUSY;
    Power.callback = callback;
    Power.arg = arg;
    RegisterReads[reg].ready = 0;
    RegisterReads[reg].value = value;
    SendPowerWord(PACKET_START | PACKET_END | (PM_READ << 8) | (reg & 0xff));
    return POWER_OK;
}

static int ReadPowerRegister(u32 reg, u16 *value)
{
    int result;
    int status = ReadPowerRegisterAsync(reg, value, StorePowerResult, &result);

    if (status)
        return status;
    WaitPowerReply();
    return result;
}

#if defined(USG) || defined(EXTEND_BACKLIGHT5)
static int WritePowerRegisterAsync(u32 reg, u32 value, PowerCallback callback, void *arg)
{
    if (!BeginPowerRequest())
        return POWER_BUSY;
    Power.callback = callback;
    Power.arg = arg;
    SendPowerWord(PACKET_START | (PM_WRITE << 8) | (reg & 0xff));
    SendPowerWord(PACKET_END | SECOND_WORD | (value & 0xffff));
    return POWER_OK;
}

int WritePowerRegister(u32 reg, u16 value)
{
    int result;
    int status = WritePowerRegisterAsync(reg, value, StorePowerResult, &result);

    if (status)
        return status;
    WaitPowerReply();
    return result;
}
#endif

static int SetLedAsync(int led, PowerCallback callback, void *arg)
{
    int command;

    switch (led) {
    case 1: command = LED_ON; break;
    case 3: command = LED_PATTERN_3; break;
    case 2: command = LED_PATTERN_2; break;
    default: command = 0; break;
    }
    if (command)
        return SendPowerUtility(command, callback, arg);
    return POWER_INVALID;
}

static int SetLed(int led)
{
    int result;
    int status = SetLedAsync(led, StorePowerResult, &result);

    if (status)
        return status;
    WaitPowerReply();
    return result;
}

static int SetBacklightAsync(int screen, int enabled, PowerCallback callback, void *arg)
{
    int command = 0;

    if (screen == 0) {
        if (enabled == 1)
            command = LIGHT_TOP_ON;
        if (enabled == 0)
            command = LIGHT_TOP_OFF;
    } else if (screen == 1) {
        if (enabled == 1)
            command = LIGHT_BOTTOM_ON;
        if (enabled == 0)
            command = LIGHT_BOTTOM_OFF;
    } else if (screen == 2) {
        if (enabled == 1)
            command = LIGHT_BOTH_ON;
        if (enabled == 0)
            command = LIGHT_BOTH_OFF;
    }
    if (command)
        return SendPowerUtility(command, callback, arg);
    return POWER_INVALID;
}

int SetBacklight(int screen, int enabled)
{
    int result;
    int status = SetBacklightAsync(screen, enabled, StorePowerResult, &result);

    if (status)
        return status;
    WaitPowerReply();
    return result;
}

static int RequestPowerOffAsync(PowerCallback callback, void *arg)
{
    return SendPowerUtility(POWER_OFF, callback, arg);
}

int RequestPowerOff(void)
{
    int result;
    int status = RequestPowerOffAsync(StorePowerResult, &result);

    if (status)
        return status;
    WaitPowerReply();
    return result;
}

int ReadBatteryStatus(int *status)
{
    u16 value;
    int result = ReadPowerRegister(1, &value);

    if (!result && status)
#if FW_REGION == INTL && FW_INTL_VERSION < 4
        *status = value;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 4) || FW_REGION == IQUE || FW_REGION == KOR
        *status = value & 1;
#endif
    return result;
}

static void SendPowerWord(u32 data)
{
    while (SendPxiWord(POWER_TAG, data, 0) != 0) {}
}

static inline u16 SetMasterIrq(u16 enable)
{
    u16 previous = REG_IME;

    REG_IME = enable;
    return previous;
}

void EnterSleep(u32 triggers, u32 keyMode, u32 keys)
{
    int powerOff = 0;
    u16 ime = SetMasterIrq(0);
    u32 mask, irqs;
#ifdef EXTEND_HOTPLUG
    u16 wake;
#endif

    mask = Arm9DisableIrqReturnPriorMask();
    irqs = Arm9DisableIrqs(0x3fffff);
    Arm9SetIrqMask(IRQ_FIFO);
    Arm9RestoreIrqMask(mask);
    SetMasterIrq(1);

    if ((triggers & WAKE_CARTRIDGE) && !IsSlot2Present())
        triggers &= ~WAKE_CARTRIDGE;
#ifdef EXTEND_HOTPLUG
    /* Menu-only wake must not request the retail power-off action. */
    wake = triggers;
    if (MenuCardsActive && (BOOT_FLAGS & BOOT_SLOT1_READY))
        wake |= WAKE_CARD;
    while (RequestSleep(wake, keyMode | keys)) {}
#else
    while (RequestSleep(triggers, keyMode | keys)) {}
#endif
    Arm9WaitForInterrupt();
    Arm9BusyWaitByLoop4(0x332340);
    if ((triggers & WAKE_CARD) && (REG_IF & IRQ_CARD))
        powerOff = 1;
    if (!powerOff)
        SetLcdPower(1, 1, 1, 0);

    Arm9DisableIrqReturnPriorMask();
    Arm9SetIrqMask(irqs);
    Arm9RestoreIrqMask(mask);
    SetMasterIrq(ime);
    if (powerOff)
        RequestPowerOff();
}

static int SetLcdPower(int on, int led, int force, int wait)
{
    switch (on) {
    case 1:
        /* Allow eight frames before powering the LCD back on. / 再次开启 LCD 前需间隔八帧。 */
        if (!force && VBLANK_COUNT - LcdOffFrame <= 7)
            return 0;
        if (wait)
            SetLed(led);
        else
            SetLedAsync(led, 0, 0);
        REG_POWER |= 1;
        break;
    case 0:
        REG_POWER &= ~1;
        LcdOffFrame = VBLANK_COUNT;
        if (wait)
            SetLed(led);
        else
            SetLedAsync(led, 0, 0);
        break;
    }
    return 1;
}
