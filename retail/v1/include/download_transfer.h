#ifndef DOWNLOAD_TRANSFER_H
#define DOWNLOAD_TRANSFER_H

#include "timer.h"
#include "download_file.h"
#include "download_list.h"

typedef void (*DownloadNotification)(int event, void *data);

/* File offsets are in bytes. First-block indices count partial blocks too.
 * 文件偏移按字节累计，每段最后不足一块的部分单独计数。 */
struct BlockTable {
    u32 offset[3];
    u16 first[3];
    u16 count;
};

struct DownloadTransfer {
    unsigned char workspace[0x1300];
    struct ScanPlayer request;
    u16 initialized;
    int blockSize, fragmentSize, fragmentCount;
    unsigned char unknown1324[0x1340 - 0x1324];
    struct ScanDescriptor scan;
    struct FileDescription reply;
    DownloadNotification callback;
    int state;
    int slot;
    unsigned char fileId;
    unsigned char fragment;
    u16 acceptData;
    u16 receivedBlocks, blockCount;
    unsigned char received[0x3000 / 8];
    struct BlockTable blockTable;
    int lastBlock;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned char unknown1B10[16];
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned char finishRequested;
    unsigned char unknown1B11[15];
#endif
};

extern struct DownloadTransfer *DownloadTransfer;

struct DownloadBlock {
    void *address;
    u32 size, offset;
    unsigned char segment;
};

int BuildDownloadBlockTable(struct BlockTable *table, const struct FileDescription *file);
u16 GetDownloadBlockCount(const struct BlockTable *table);
int GetDownloadBlock(struct DownloadBlock *out, const struct BlockTable *table,
                     u16 block, const struct FileDescription *file);
int IsDownloadBuffer(int segment, const void *address, u32 size);
int SendDownloadPacket(int size, u16 mask, void *packet);

#endif
