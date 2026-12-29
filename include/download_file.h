#ifndef DOWNLOAD_FILE_H
#define DOWNLOAD_FILE_H

#include "types.h"

/* ARM9 publishes the descriptor here before ARM7 relocates the downloaded segments.
 * ARM9 在此写入下载描述，ARM7 据此将各段复制到最终地址。 */
#define DOWNLOAD_INFO ((void *)0x023fe800)
#define DOWNLOAD_REPLY ((struct FileDescription *)0x023fe840)

struct DownloadSegment {
    u32 bufferAddress;
    u32 loadAddress, size;
    u32 copyPass : 1;
    u32 otherFlags : 31;
};

struct DownloadSignature {
    u32 reserved;
    unsigned char signature[128];
    int digestWord;
};

struct FileDescription {
    u32 arm9Entry, arm7Entry, unknown;
    struct DownloadSegment segment[3];
    struct DownloadSignature proof;
    unsigned char reservedC4[0x20];
};

#endif
