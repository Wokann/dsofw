#pragma thumb off

enum { PRIVATE_ARM7 = 8 };

void *WirelessHeapGetHigh(int id);
void *WirelessHeapGetLow(int id);
void *WirelessHeapInitArena(int id, void *low, void *high, int count);
void WirelessHeapSetLow(int id, void *low);
void *WirelessHeapReadHigh(int id);
void *WirelessHeapReadLow(int id);
int WirelessHeapCreate(int id, void *low, void *high);
void WirelessHeapHalt(void);
int WirelessHeapSelect(int id, int index);

int InitWirelessHeap(void)
{
    void *hi = WirelessHeapGetHigh(PRIVATE_ARM7);
    void *lo = WirelessHeapGetLow(PRIVATE_ARM7);
    int heap;

    /* Skip the heap descriptors before assigning the free span. / 可分配区域从堆描述表之后开始。 */
    lo = WirelessHeapInitArena(PRIVATE_ARM7, lo, hi, 1);
    WirelessHeapSetLow(PRIVATE_ARM7, lo);
    hi = WirelessHeapReadHigh(PRIVATE_ARM7);
    lo = WirelessHeapReadLow(PRIVATE_ARM7);
    heap = WirelessHeapCreate(PRIVATE_ARM7, lo, hi);
    if (heap < 0)
        WirelessHeapHalt();
    WirelessHeapSelect(PRIVATE_ARM7, heap);
    return heap;
}
