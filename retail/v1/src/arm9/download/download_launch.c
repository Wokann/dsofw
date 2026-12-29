#include "nitro/mi.h"
#include "boot_channel.h"
#include "boot_info.h"
#include "download_file.h"

void LaunchDownload(void)
{
    struct BootParameters *params = BOOT_PARAMETERS;

#if FW_REGION == INTL && FW_INTL_VERSION < 4
    const struct FileDescription *file = DOWNLOAD_REPLY;

    /* Publish both entry points before notifying ARM7 over PXI.
     * 先写入双 CPU 入口，再通过 PXI 通知 ARM7。 */
    CARD_HEADER->arm7Entry = file->arm7Entry;
    CARD_HEADER->arm9Entry = file->arm9Entry;
#endif

#if FW_REGION == INTL || FW_REGION == IQUE
    SCRATCH->info.hasSerialDebugger = 0;
#elif FW_REGION == KOR
    BOOT_INFO->hasSerialDebugger = 0;
#endif
    params->mode = BOOT_PARAMETER_DOWNLOAD;
    MI_CpuCopy8(DOWNLOAD_INFO, params->scan, sizeof(params->scan));
    SendPxiWord(1, 1, 0);
}

void InitDownloadPxi(int arg)
{
    InitPxi();
}
