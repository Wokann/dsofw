#include "download_digest.h"
#include "sha1.h"

int ComputeDownloadDigest(u8 *out, const void *header, const void *arm9, u32 arm9Size,
                    #if FW_REGION == INTL
                          const void *arm7, u32 arm7Size, int digestWord)
                    #elif FW_REGION == IQUE || FW_REGION == KOR
                          const void *arm7, u32 arm7Size, int digestWord, int kind)
                    #endif
{
    struct Sha1Context ctx;
    u32 bundle[16];

#if FW_REGION == IQUE || FW_REGION == KOR
    u8 *cursor = (u8 *)bundle;
    u32 bytes;
    if (kind != VERIFY_FIRMWARE)
#endif
    {
        if (!out)
            return 0;
        if (!header)
            return 0;
        if (!arm9 || !arm9Size)
            return 0;
        if (!arm7 || !arm7Size)
            return 0;

        /* One digest each for the header, ARM9 and ARM7, followed by a little-endian word.
         * 依次存放卡带头、ARM9、ARM7 的摘要，最后写入一个小端序字。 */
        Sha1Init(&ctx);
        Sha1Update(&ctx, header, 0x160);

#if FW_REGION == INTL
        Sha1Final((u8 *)bundle, &ctx);
    }
    Sha1Init(&ctx);
    Sha1Update(&ctx, arm9, arm9Size);
    Sha1Final((u8 *)bundle + DIGEST_SIZE, &ctx);
#elif FW_REGION == IQUE || FW_REGION == KOR
        Sha1Final(cursor, &ctx);
        cursor += DIGEST_SIZE;
        bytes = sizeof(bundle);
    }
    else {
        bytes = 2 * DIGEST_SIZE;
    }
    Sha1Init(&ctx);
    Sha1Update(&ctx, arm9, arm9Size);
    Sha1Final(cursor, &ctx);
#endif

    Sha1Init(&ctx);
    Sha1Update(&ctx, arm7, arm7Size);
#if FW_REGION == INTL
    Sha1Final((u8 *)bundle + 2 * DIGEST_SIZE, &ctx);
#elif FW_REGION == IQUE || FW_REGION == KOR
    cursor += DIGEST_SIZE;
    Sha1Final(cursor, &ctx);
#endif
    ((u8 *)bundle)[60] = digestWord;
    ((u8 *)bundle)[61] = digestWord >> 8;
    ((u8 *)bundle)[62] = digestWord >> 16;
    ((u8 *)bundle)[63] = digestWord >> 24;
    Sha1Init(&ctx);
#if FW_REGION == INTL
    Sha1Update(&ctx, bundle, sizeof(bundle));
#elif FW_REGION == IQUE || FW_REGION == KOR
    Sha1Update(&ctx, bundle, bytes);
#endif
    Sha1Final(out, &ctx);
    return 1;
}

int DownloadDigestsEqual(const u8 *left, const u8 *right)
{
    int i;
    int equal = 1;

    if (!left)
        return 0;
    if (!right)
        return 0;
    for (i = 0; i < DIGEST_SIZE; i++) {
        if (*left++ != *right++) {
            equal = 0;
            break;
        }
    }
    return equal;
}
