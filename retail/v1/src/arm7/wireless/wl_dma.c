#include "wl_service_calls.h"
#include "wl_device.h"

struct WlDma {
    const volatile void *src;
    volatile void *dst;
    u32 control;
};

#define WL_DMA ((volatile struct WlDma *)0x040000b0)
#define TX_WRITE_ADDR (*(volatile u16 *)0x04808068)
#define RX_READ_ADDR (*(volatile u16 *)0x04808058)
#define TX_WRITE_DATA ((volatile void *)0x04808070)
#define RX_READ_DATA ((volatile void *)0x04808060)

void WriteWlHalfwords(volatile u16 *dst, const u16 *src, u32 count);

void ReadWlRxData(u16 *dst, const volatile u16 *src, u32 bytes)
{
    u32 count = (bytes + 1) >> 1;
    volatile struct WlDma *dma = &WL_DMA[WL_DEVICE->dmaChannel];
    u32 n;
    u32 done = 0;

    while (done < count) {
        u32 mask;
        n = count - done;

        if (n > WL_DEVICE->dmaLimit)
            n = WL_DEVICE->dmaLimit;
        mask = DisableWlIrqs(WL_QUEUE_IRQ);
        RX_READ_ADDR = (u16)(u32)src;
        dma->src = RX_READ_DATA;
        dma->dst = dst;
        dma->control = n | 0x81000000;
        EnableWlIrqs(mask);
        dst += n;
        src += n;
        if ((u32)src >= 0x04805f60)
            src = (const volatile u16 *)((u32)src - WL_DEVICE->link.rxRingBytes);
        done += n;
    }
}

void WriteWlHalfwords(volatile u16 *dst, const u16 *src, u32 count)
{
    volatile struct WlDma *dma = &WL_DMA[WL_DEVICE->dmaChannel];
    u32 mask = DisableWlIrqs(WL_QUEUE_IRQ);
    u32 n;
    u32 done = 0;

    while (done < count) {
        n = count - done;

        if (n > WL_DEVICE->dmaLimit)
            n = WL_DEVICE->dmaLimit;
        TX_WRITE_ADDR = (u16)(u32)dst;
        dma->src = src;
        dma->dst = TX_WRITE_DATA;
        dma->control = n | 0x80400000;
        src += n;
        dst += n;
        done += n;
    }
    EnableWlIrqs(mask);
}

void WriteWlTxData(volatile u16 *dst, const u16 *src, u32 bytes)
{
    WriteWlHalfwords(dst, src, (bytes + 1) >> 1);
}

void WriteWlFrame(volatile u16 *dst, const u16 *header, const u16 *payload, u32 bytes)
{
    WriteWlHalfwords(dst, header, 18);
    if (bytes)
        WriteWlHalfwords(dst + 18, payload, (bytes + 1) >> 1);
}

void WriteWlFrameWithGap(volatile u16 *dst, const u16 *header, const u16 *payload, u32 bytes)
{
    WriteWlHalfwords(dst, header, 18);
    if (bytes)
        WriteWlHalfwords(dst + 20, payload, (bytes + 1) >> 1);
}
