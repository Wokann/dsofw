#include "bignum.h"
#include "download_digest.h"

static int ValidatePkcs1V15SignaturePadding(u8 *dst, u32 *size, const u8 *src, u32 length, u32 limit)
{
    const u8 *end;
    int i;

    if (length >= limit)
        return 0;
    if (length < 10)
        return 0;
    end = src + length;
    if (*src != 1)
        return 0;
    src++;
    for (i = 0; i < 8; i++) {
        if (*src++ != 0xff)
            return 0;
    }
    while (src != end) {
        if (*src != 0xff)
            break;
        src++;
    }
    if (src == end)
        return 0;
    if (*src++ != 0)
        return 0;
    *size = end - src;
    while (src != end)
        *dst++ = *src++;
    return 1;
}

static int ParseDerTagAndLength(const u8 **data, u32 *size, u8 tag, u32 *length)
{
    const u8 *p = *data;
    u8 count;
    u32 remaining = *size;
    u32 value = 0;

    if (*p++ != tag)
        return 0;
    if (remaining < 1)
        return 0;
    remaining--;

    if ((*p & 0x80) != 0) {
        count = *p & 0x7f;
        if (remaining < count + 1)
            return 0;
        remaining -= count;
        if (length) {
            /* The firmware advances once before this loop.
             * 原固件仅在进入循环前移动一次指针。 */
            p++;
            do {
                value = (value << 7) + (*p & 0x7f);
            } while (--count);
        } else {
            p += count;
        }
    } else {
        value = *p;
        p++;
        if (remaining < 1)
            return 0;
        remaining--;
    }
    *data = p;
    *size = remaining;
    if (length)
        *length = value;
    return 1;
}

static int ParseDerDigestInfo(const u8 *p, u32 size, const u8 **oid, u32 *oidSize,
                              const u8 **digest, u32 *digestSize)
{
    u32 length;

    if (!ParseDerTagAndLength(&p, &size, 0x30, 0))
        return 0;
    if (!ParseDerTagAndLength(&p, &size, 0x30, 0))
        return 0;
    if (!ParseDerTagAndLength(&p, &size, 6, &length))
        return 0;
    if (oid)
        *oid = p;
    if (oidSize)
        *oidSize = length;
    p += length;
    if (size < length)
        return 0;
    size -= length;
    if (!ParseDerTagAndLength(&p, &size, 5, &length))
        return 0;
    p += length;
    if (size < length)
        return 0;
    size -= length;
    if (!ParseDerTagAndLength(&p, &size, 4, &length))
        return 0;
    if (digest)
        *digest = p;
    if (digestSize)
        *digestSize = length;
    return 1;
}

int Rsa1024PublicOperation(u8 *out, const u8 *signature, const u8 *key)
{
    u32 size;
    const u8 *digest = 0;
    u32 length = 0;
    u32 exponent = 65537;
    BIGNUM input, result, e, modulus;
    u8 block[256], payload[256];
    BN_CTX *ctx;
    int bytes;
    int ok = 0;

    if (out && signature && key) {
        InitSignatureHeap();
        FillSignatureBytes(block, 0, sizeof(block));
        FillSignatureBytes(payload, 0, sizeof(payload));
        ctx = BN_CTX_new();
        BN_init(&input);
        BN_init(&result);
        BN_init(&e);
        BN_init(&modulus);
        BN_bin2bn(signature, 128, &input);
        /* 65537 has the same three bytes in either byte order.
         * 指数 65537 的三个有效字节在两种字节序下相同。 */
        BN_bin2bn((const u8 *)&exponent, 3, &e);
        BN_bin2bn(key, 128, &modulus);
        BN_mod_exp(&result, &input, &e, &modulus, ctx);
        bytes = BN_bn2bin(&result, block);
        BN_free(&input);
        BN_free(&result);
        BN_free(&e);
        BN_free(&modulus);
        if (ctx)
            BN_CTX_free(ctx);

        if (!ValidatePkcs1V15SignaturePadding(payload, &size, block, bytes, 128))
            return 0;
        if (!ParseDerDigestInfo(payload, size, 0, 0, &digest, &length))
            return 0;
        if (length != DIGEST_SIZE)
            return 0;
        CopySignatureBytes(out, digest, DIGEST_SIZE);
        ok = 1;
    }
    return ok;
}

const u8 DownloadPublicKey[] = {
#if FW_REGION == IQUE || FW_REGION == KOR
    /* Firmware key precedes the Download Play key. / 固件公钥排在下载游戏公钥之前。 */
    0x9B, 0xCE, 0x78, 0xBF, 0xE7, 0x2B, 0x2F, 0x0F, 0x1D, 0xEB, 0xB9, 0x5C, 0x13, 0x8E, 0xFC, 0x33,
    0x57, 0xB0, 0xCB, 0x9A, 0x4B, 0xF4, 0xA5, 0xC9, 0x2F, 0x22, 0xA4, 0xE4, 0x5B, 0x33, 0x08, 0x57,
    0x93, 0x31, 0x6F, 0x8B, 0x92, 0x5E, 0x69, 0x37, 0x4C, 0xE8, 0x01, 0x03, 0x0B, 0xB5, 0x99, 0x7D,
    0xFF, 0x34, 0xD7, 0x06, 0xFC, 0xC9, 0x4D, 0xF6, 0xCF, 0x10, 0xC7, 0x01, 0xEA, 0x89, 0x50, 0xB9,
    0xF9, 0xE9, 0x0A, 0x5F, 0xBD, 0x67, 0xEE, 0x53, 0xC2, 0xC0, 0xFB, 0xC6, 0x61, 0xED, 0x2B, 0xC2,
    0xEA, 0x89, 0xA5, 0x33, 0x12, 0xAB, 0x68, 0x1A, 0x39, 0xD1, 0x73, 0x15, 0x63, 0xBA, 0xEA, 0xC2,
    0x0D, 0x6E, 0x2D, 0xA4, 0x14, 0x20, 0x73, 0x47, 0x34, 0xB9, 0x7B, 0x8F, 0xE4, 0x31, 0xA0, 0x4A,
    0xCD, 0x6C, 0xCE, 0xC5, 0x22, 0xBC, 0x33, 0x6B, 0xBC, 0xF8, 0xC6, 0x60, 0xE5, 0x12, 0x25, 0xFB,
#endif
    0x9E, 0xC1, 0xCC, 0xC0, 0x4A, 0x6B, 0xD0, 0xA0, 0x6D, 0x62, 0xED, 0x5F, 0x15, 0x67, 0x87, 0x12,
    0xE6, 0xF4, 0x77, 0x1F, 0xD8, 0x5C, 0x81, 0xCE, 0x0C, 0xD0, 0x22, 0x31, 0xF5, 0x89, 0x08, 0xF5,
    0xBE, 0x04, 0xCB, 0xC1, 0x4F, 0x63, 0xD9, 0x5A, 0x98, 0xFF, 0xEB, 0x36, 0x0F, 0x9C, 0x5D, 0xAD,
    0x15, 0xB9, 0x99, 0xFB, 0xC6, 0x86, 0x2C, 0x0A, 0x0C, 0xFC, 0xE6, 0x86, 0x03, 0x60, 0xD4, 0x87,
    0x28, 0xD5, 0x66, 0x42, 0x9C, 0xF7, 0x04, 0x14, 0x4E, 0x6F, 0x73, 0x20, 0xC3, 0x3E, 0x3F, 0xF5,
    0x82, 0x2E, 0x78, 0x18, 0xD6, 0xCD, 0xD5, 0xC2, 0xDC, 0xAA, 0x1D, 0x34, 0x91, 0xEC, 0x99, 0xC9,
    0xF7, 0xBF, 0xBF, 0xA0, 0x0E, 0x1E, 0xF0, 0x25, 0xF8, 0x66, 0x17, 0x54, 0x34, 0x28, 0x2D, 0x28,
    0xA3, 0xAE, 0xF0, 0xA9, 0xFA, 0x3A, 0x70, 0x56, 0xD2, 0x34, 0xA9, 0xC5, 0x9E, 0x5D, 0xF5, 0xE1,
};
