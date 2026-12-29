#include "download_file.h"

void CopyDownloadSegments(const struct FileDescription *file, u32 pass);

void PlaceDownloadedProgram(const struct FileDescription *file)
{
    CopyDownloadSegments(file, 0);
    CopyDownloadSegments(file, 1);
}
