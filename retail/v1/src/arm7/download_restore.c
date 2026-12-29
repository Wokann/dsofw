#include "boot_channel.h"
#include "download_file.h"

void CopyDownloadWords(const void *src, void *dst, u32 bytes);
void PlaceDownloadedProgram(const struct FileDescription *file);

void CopyDownloadSegments(const struct FileDescription *file, u32 pass)
{
    int i;

    /* A segment already at its destination needs no copy.
     * 已直接接收到目标地址的段无需再次复制。 */
    if (file) {
        for (i = 0; i < 3; i++) {
            const struct DownloadSegment *seg = &file->segment[i];

            if (seg->copyPass == pass && seg->bufferAddress != seg->loadAddress)
                CopyDownloadWords((const void *)seg->bufferAddress, (void *)seg->loadAddress, seg->size);
        }
    }
}

void RestoreDownloadedProgram(void)
{
    if (BOOT_PARAMETERS->mode == BOOT_PARAMETER_DOWNLOAD)
        PlaceDownloadedProgram(DOWNLOAD_REPLY);
}

void PxiChannel1Callback(u32 tag, u32 data, int error)
{
    (void)error;
    if (tag == 1 && data == 1 && PxiChannel1UserCallbackSlot)
        PxiChannel1UserCallbackSlot();
}
