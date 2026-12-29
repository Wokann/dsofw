#include "bignum.h"

BN_MONT_CTX *BN_MONT_CTX_new(void)
{
    BN_MONT_CTX *ctx = AllocSignatureBlock(sizeof(*ctx));

    if (!ctx)
        return 0;
    BN_MONT_CTX_init(ctx);
    ctx->flags = BN_FLG_MALLOCED;
    return ctx;
}

void BN_MONT_CTX_init(BN_MONT_CTX *ctx)
{
    ctx->use_word = 0;
    ctx->modulusWords = 0;
    BN_init(&ctx->RR);
    BN_init(&ctx->N);
    BN_init(&ctx->Ni);
    ctx->flags = 0;
}

void BN_MONT_CTX_free(BN_MONT_CTX *ctx)
{
    BN_free(&ctx->RR);
    BN_free(&ctx->N);
    BN_free(&ctx->Ni);
    if (ctx->flags & BN_FLG_MALLOCED)
        FreeSignatureBlock(ctx);
}

void BN_RECP_CTX_init(BN_RECP_CTX *ctx)
{
    BN_init(&ctx->N);
    BN_init(&ctx->Nr);
    ctx->num_bits = 0;
    ctx->flags = 0;
}

void BN_RECP_CTX_free(BN_RECP_CTX *ctx)
{
    BN_free(&ctx->N);
    BN_free(&ctx->Nr);
    if (ctx->flags & BN_FLG_MALLOCED)
        FreeSignatureBlock(ctx);
}

int BN_RECP_CTX_set(BN_RECP_CTX *ctx, const BIGNUM *n, BN_CTX *work)
{
    BN_copy(&ctx->N, n);
    BN_set_word(&ctx->Nr, 0);
    ctx->num_bits = BN_num_bits(n);
    ctx->shift = 0;
    return 1;
}
