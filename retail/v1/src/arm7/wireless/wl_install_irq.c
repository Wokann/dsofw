#include "wl_service_calls.h"
#include "wl_device.h"
#include "wl_registers.h"

void SetWlIrqHandler(u32 mask, void (*handler)(void));
void HandleWlIrq(void);
int TestWlDmaBuffer(u16 *buffer, u32 bytes);

void InstallWlIrq(void)
{
    SetWlIrqHandler(WL_QUEUE_IRQ, HandleWlIrq);
    EnableWlIrqs(WL_QUEUE_IRQ);
}

int TestWlDmaBuffer(u16 *buffer, u32 bytes);
