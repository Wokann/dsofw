#include "download_transfer.h"

#if FW_REGION == INTL
    #define DOWNLOAD_LIMIT 0x022c0000
#elif FW_REGION == IQUE || FW_REGION == KOR
    #define DOWNLOAD_LIMIT 0x02280000
#endif

enum SegmentKind { ARM9_DATA, ARM7_DATA, HEADER_DATA };
const u32 DownloadSegments[3] = { HEADER_DATA, ARM9_DATA, ARM7_DATA };

static int IsDownloadDestination(int segment, u32 start, u32 size);
void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
void DrainWriteBuffer(void);
int QueueDownloadPacket(void *packet, int size, int mask);

int SendDownloadPacket(int size, u16 mask, void *packet)
{
    CleanAndInvalidateDataCacheRange(packet, (size + 31) & ~31);
    DrainWriteBuffer();
    return QueueDownloadPacket(packet, size, mask);
}

u16 ScanChecksum(const u16 *data, int bytes)
{
    u32 sum;
    int count = bytes >> 1;

    sum = 0;

    while (count > 0) {
        sum += *data++;
        count--;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += sum >> 16;
    return sum ^ 0xffff;
}

int BuildDownloadBlockTable(struct BlockTable *table, const struct FileDescription *file)
{
    u16 *first = table->first;
    u32 offset = 0;
    unsigned char i;

    if (!file)
        return 0;
    for (i = 0; i < 3; i++) {
        table->offset[i] = offset;
        offset += file->segment[i].size;
    }
    first[0] = 0;
    for (i = 0; i < 3; i++) {
        u16 end;
        const struct DownloadSegment *seg = &file->segment[i];
        u32 blockSize = DownloadTransfer->blockSize;
        u32 size = seg->size;

        end = first[i] + (u16)((size + blockSize - 1) / blockSize);
        if (!IsDownloadDestination(i, seg->loadAddress, size))
            return 0;
        if (i < 2)
            first[i + 1] = end;
        else
            table->count = end;
    }
    return 1;
}

int GetDownloadBlock(struct DownloadBlock *out, const struct BlockTable *table,
                     u16 block, const struct FileDescription *file)
{
    signed char i;
    u32 offset;
    const struct DownloadSegment *seg;

    if (block >= table->count)
        return 0;
    for (i = 2; i >= 0; i--) {
        if (block >= table->first[i])
            break;
    }
    if (i < 0)
        return 0;

    offset = block - table->first[i];
    offset *= DownloadTransfer->blockSize;
    seg = &file->segment[i];
    out->size = seg->size - offset;
    if (out->size > DownloadTransfer->blockSize)
        out->size = DownloadTransfer->blockSize;
    out->offset = table->offset[i] + offset;
    out->address = (void *)(offset + seg->bufferAddress);
    out->segment = i;
    return 1;
}

u16 GetDownloadBlockCount(const struct BlockTable *table)
{
    return table->count;
}

/* The ARM7 transfer buffer may differ from its final destination.
 * ARM7 的接收缓冲区与最终装载区域分开检查。 */
int IsDownloadBuffer(int segment, const void *address, u32 size)
{
    u32 start = (u32)address;
    switch (DownloadSegments[segment]) {
    case HEADER_DATA:
        if (start >= 0x027ffe00 && start + size <= 0x027fff60)
            return 1;
        break;
    case ARM9_DATA:
        if (start >= 0x02000000 && start + size <= DOWNLOAD_LIMIT)
            return 1;
        break;
    case ARM7_DATA:
        if (start >= 0x022c0000 && start + size <= 0x02300000)
            return 1;
    #if FW_REGION == INTL
        if (start >= 0x02000000 && start + size <= 0x02300000)
    #elif FW_REGION == IQUE || FW_REGION == KOR
        if (start >= 0x02000000 && start + size <= DOWNLOAD_LIMIT)
    #endif
            return 1;
        break;
    default:
        return 0;
    }
    return 0;
}

static int IsDownloadDestination(int segment, u32 start, u32 size)
{
    switch (DownloadSegments[segment]) {
    case ARM9_DATA:
    case HEADER_DATA:
        return IsDownloadBuffer(segment, (const void *)start, size);
    case ARM7_DATA:
        if (start >= 0x02000000 && start < 0x023fe800) {
            u32 end = start + size;
            if (start < 0x02300000 && end > 0x02300000)
                return 0;
        #if FW_REGION == INTL
            if (end <= 0x02300000)
        #elif FW_REGION == IQUE || FW_REGION == KOR
            if (end <= DOWNLOAD_LIMIT)
        #endif
                return 1;
            if (end < 0x023fe800 && size <= 0x40000)
                return 1;
            return 0;
        }
        if (start >= 0x037f8000 && start < 0x0380f000) {
            if (start + size <= 0x0380f000)
                return 1;
            return 0;
        }
        break;
    default:
        return 0;
    }
    return 0;
}
