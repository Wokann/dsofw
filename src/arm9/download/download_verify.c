#include "download_digest.h"

extern const u8 DownloadPublicKey[];

#if FW_REGION == INTL
int ReadDownloadDigest(u8 *out, const struct FileDescription *file)
#elif FW_REGION == IQUE || FW_REGION == KOR
int ReadDownloadDigest(u8 *out, const struct FileDescription *file, int kind)
#endif
{
    const struct DownloadSignature *proof = &file->proof;

#if FW_REGION == INTL
    return Rsa1024PublicOperation(out, proof->signature, DownloadPublicKey);
#elif FW_REGION == IQUE || FW_REGION == KOR
    return Rsa1024PublicOperation(out, proof->signature, DownloadPublicKey + kind * 128);
#endif
}

#if FW_REGION == INTL
int CheckDownloadDigest(const u8 *expected, const struct FileDescription *file)
#elif FW_REGION == IQUE || FW_REGION == KOR
int CheckDownloadDigest(const u8 *expected, const struct FileDescription *file, int kind)
#endif
{
#ifdef EXTEND_RSAPATCH
    return 1;
#else
    u8 actual[DIGEST_SIZE];
    int result;

    result = ComputeDownloadDigest(actual, (const void *)file->segment[0].bufferAddress,
                                   (const void *)file->segment[1].bufferAddress, file->segment[1].size,
                                   (const void *)file->segment[2].bufferAddress, file->segment[2].size,
                            #if FW_REGION == INTL
                                   file->proof.digestWord);
                            #elif FW_REGION == IQUE || FW_REGION == KOR
                                   file->proof.digestWord, kind);
                            #endif
    if (result)
        result = DownloadDigestsEqual(expected, actual);
    return result;
#endif
}
