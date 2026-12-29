#include "wl_service_calls.h"
#include "wl_device.h"
#include "wl_registers.h"

#define WL_RAM ((volatile u16 *)0x04804000)
#define WL_RAM_BYTES 0x2000
#define WL_RAM_END (WL_RAM + WL_RAM_BYTES / 2)
#define WL_RX_BEGIN WL_REGISTER(0x050)
#define WL_RX_END WL_REGISTER(0x052)
#define WL_RX_GAP WL_REGISTER(0x062)

void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes);
void ReadWlRxData(u16 *dst, const volatile u16 *src, u32 bytes);
void SetWlIrqHandler(u32 mask, void (*handler)(void));
int TestWlDmaBuffer(u16 *buffer, u32 bytes);

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void UninstallWlIrq(void)
{
    DisableWlIrqs(WL_QUEUE_IRQ);
    SetWlIrqHandler(WL_QUEUE_IRQ, 0);
}
#endif

static inline void CheckRegisterPattern(u32 *errors, u16 *value)
{
    u32 i;

    for (i = 0, *value = 0x1234; i < 5; i++) {
        if (WL_REGISTER(WlTestRegisters[i].offset) != (*value & WlTestRegisters[i].mask) && (*errors)++ > 32)
            return;
        *value += 0x1234;
    }
    for (i = 0; i < 5; i++) {
        WL_REGISTER(WlTestRegisters[i].offset) = 0;
        if (WL_REGISTER(WlTestRegisters[i].offset) && (*errors)++ > 32)
            return;
    }
}

void TestWlRegisters(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 errors = 0;
    u16 value;
    u32 i;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    u16 value;
    u32 i;
    u32 errors = 0;
#endif

    for (i = 0, value = 0x1234; i < 5; i++) {
        WL_REGISTER(WlTestRegisters[i].offset) = WlTestRegisters[i].mask & value;
        value += 0x1234;
    }
    CheckRegisterPattern(&errors, &value);
    if (errors)
        WL_DEVICE->settings.initErrors |= 1;
}

void TestWlRam(void)
{
    u32 errors = 0;
    u32 i;
    u16 value;
    volatile u16 *p;

    p = WL_RAM;
    value = 0xffff;
    for (i = 0; i < WL_RAM_BYTES; i += 2)
        *p++ = value--;
    p = WL_RAM;
    value = 0xffff;
    for (i = 0; i < WL_RAM_BYTES; i += 2, p++, value--) {
        if (*p != value && errors++ > 32)
            break;
    }
    if (errors)
        WL_DEVICE->settings.initErrors |= 2;
}

void TestWlDma(void)
{
    struct DriverMessage *msg = AllocWlMessage(&WL_DEVICE->buffers.events, 0x106);

    if (!msg)
        return;
    if (TestWlDmaBuffer(msg->data, 0xf6)) {
        FreeWlMessage(&WL_DEVICE->buffers.events, msg);
        return;
    }
    FreeWlMessage(&WL_DEVICE->buffers.events, msg);
}

static inline u32 CheckWlDmaBuffer(u16 *buffer, u32 bytes)
{
    volatile u16 *p, *addr;
    u32 errors = 0;
    u32 i, size;
    u16 *dst;
    u16 value;

    if (bytes >= WL_RAM_BYTES)
        bytes = WL_RAM_BYTES;
    WL_RX_BEGIN = 0x4000;
    WL_RX_END = 0x6000;
    WL_RX_GAP = 0x5000;
    /* TX repeats the buffer. RX verifies one continuous sequence.
     * 写入时各块使用同一份样本，读回时跨块连续校验。 */
    dst = buffer;
    value = 0;
    for (i = 0; i < bytes; i += 2)
        *dst++ = value--;
    size = bytes;
    for (addr = WL_RAM; addr < WL_RAM_END; addr = (volatile u16 *)((u32)addr + size)) {
        if ((u32)addr + bytes > (u32)WL_RAM_END)
            size = (u32)WL_RAM_END - (u32)addr;
        WriteWlTxData(addr, buffer, size);
        p = addr;
        value = 0;
        for (i = 0; i < size; i += 2, p++, value--) {
            if (value != *p && errors++ > 32)
                return errors;
        }
    }
    p = WL_RAM;
    value = 0;
    for (i = 0; i < WL_RAM_BYTES; i += 2)
        *p++ = value--;
    size = bytes;
    value = 0;
    for (addr = WL_RAM; addr < WL_RAM_END; addr = (volatile u16 *)((u32)addr + size)) {
        if ((u32)addr + bytes > (u32)WL_RAM_END)
            size = (u32)WL_RAM_END - (u32)addr;
        ReadWlRxData(buffer, addr, size);
        u32 j;
        dst = buffer;
        for (j = 0; j < size; j += 2, value--, dst++) {
            if (*dst != value && errors++ > 32)
                return errors;
        }
    }
    return errors;
}

int TestWlDmaBuffer(u16 *buffer, u32 bytes)
{
    u32 errors = CheckWlDmaBuffer(buffer, bytes);
    if (errors)
        WL_DEVICE->settings.initErrors |= 4;
    return errors;
}

void TestWlBaseband(void)
{
    u32 errors = 0;
    u32 i, index;
    const u16 *skip;
    u16 value;

    if (WL_DEVICE->radio.params.type == 5)
        skip = WlBasebandSkipRf5;
    else
        skip = WlBasebandSkipDefault;
    value = 255;
    for (i = 0; i < 105; i++, value--)
        WriteWlBaseband(i, value);
    value = 255;
    for (i = 0, index = 0; i < 105; i++, value--) {
        if (i == skip[index]) {
            index++;
            continue;
        }
        u16 actual = ReadWlBaseband(i);
        if (actual != value && errors++ > 32)
            break;
    }
    if (errors)
        WL_DEVICE->settings.initErrors |= 8;
}
