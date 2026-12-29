#include "download_digest.h"

extern const u8 DownloadPublicKey[];

int ReadDownloadDigest(u8 *out, const struct FileDescription *file)
{
    const struct DownloadSignature *proof = &file->proof;

    return Rsa1024PublicOperation(out, proof->signature, DownloadPublicKey);
}

int CheckDownloadDigest(const u8 *expected, const struct FileDescription *file)
{
    u8 actual[DIGEST_SIZE];
    int result;

    result = ComputeDownloadDigest(actual, (const void *)file->segment[0].bufferAddress,
                                   (const void *)file->segment[1].bufferAddress, file->segment[1].size,
                                   (const void *)file->segment[2].bufferAddress, file->segment[2].size,
                                   file->proof.digestWord);
    if (result)
        result = DownloadDigestsEqual(expected, actual);
    return result;
}
