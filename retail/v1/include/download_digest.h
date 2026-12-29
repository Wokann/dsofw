#ifndef DOWNLOAD_DIGEST_H
#define DOWNLOAD_DIGEST_H

#include "types.h"
#include "download_file.h"

enum { DIGEST_SIZE = 20 };

int DownloadDigestsEqual(const u8 *left, const u8 *right);
int Rsa1024PublicOperation(u8 *out, const u8 *signature, const u8 *key);
int ComputeDownloadDigest(u8 *out, const void *header, const void *arm9, u32 arm9Size,
                          const void *arm7, u32 arm7Size, int digestWord);

int ReadDownloadDigest(u8 *out, const struct FileDescription *file);
int CheckDownloadDigest(const u8 *expected, const struct FileDescription *file);

#endif
