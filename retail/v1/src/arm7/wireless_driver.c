#include "wl_device.h"
#include "radio_boot.h"

void ClearWlDevice(u32 value, void *dst, u32 bytes);
int AllocateWlLockId(void);
unsigned DivideWlPeerBytes(unsigned bytes, unsigned stride);

void InitWlBuffers(const struct WlAllocator *allocator);
int LoadWlConfig(void);
void CopyWlConfig(unsigned offset, unsigned size, u8 *dst);
void InitWlAlarms(void);
void LoadWlRadioParams(void);
void TestWlRegisters(void);
void PowerUpWlRadio(void);
void InitWlRf(void);
void TestWlRam(void);
void TestWlDma(void);
void TestWlBaseband(void);
void InitWlBaseband(void);
void WlTaskThread(void *arg);
void InstallWlIrq(void);

u16 InitRadioDriver(struct RadioDriverConfig *config)
{
    u32 report;
    struct WlDevice *device = config->work;

    WL_DEVICE = device;
    {
        volatile u32 zero = 0;
        ClearWlDevice(zero, device, sizeof(*WL_DEVICE));
    }
    WL_DEVICE->spiLock = AllocateWlLockId();
    WL_DEVICE->dmaChannel = config->dmaChannel;
    /* DMA counts halfwords. A zero count disables the limit.
     * DMA 按半字计数，换算后为零时不设上限。 */
    WL_DEVICE->dmaLimit = config->dmaLimit >> 1;
    if (!WL_DEVICE->dmaLimit)
        WL_DEVICE->dmaLimit = ~0u;

    InitWlBuffers(&config->allocator);
    LoadWlConfig();
    POWER_CONTROL |= 2;
    WIFI_WAIT = 0x30;
    WL_DEVICE->field618 = 3;
    CopyWlConfig(0x3c, 2, (u8 *)&WL_DEVICE->flashChannels);
    CopyWlConfig(0x3e, 2, (u8 *)&WL_DEVICE->rxOptions);
    WL_DEVICE->requestQueue = config->requests;
    WL_DEVICE->replyQueue = config->replies;
    InitWlLink(config->records, DivideWlPeerBytes(config->recordBytes, sizeof(struct WlPeer)));
    InitWlScheduler();
    ResetWlPending();
    InitWlManagement();
    InitWlPeerTable();
    InitWlAlarms();

    /* A bad flash configuration skips the radio tests but still starts the thread.
     * 闪存配置无效时跳过射频自检，仍会启动驱动线程。 */
    if (CheckWlConfig(&report)) {
        WL_DEVICE->settings.initErrors |= 0x80;
    } else {
        LoadWlRadioParams();
        TestWlRegisters();
        PowerUpWlRadio();
        InitWlRegisters();
        InitWlRf();
        TestWlRam();
        TestWlDma();
        TestWlBaseband();
        InitWlBaseband();
        InitWlDefaults();
        PowerDownWlRadio();
    }

    RadioCreateThread(&WL_DEVICE->scheduler.thread, WlTaskThread, 0,
                      config->stackTop, config->stackSize, config->priority);
    RadioWakeThread(&WL_DEVICE->scheduler.thread);
    InstallWlIrq();
    return WL_DEVICE->settings.initErrors;
}

