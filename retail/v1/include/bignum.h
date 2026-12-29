#ifndef BIGNUM_H
#define BIGNUM_H

#include "signature_heap.h"

enum { BN_FLG_MALLOCED = 1, BN_FLG_STATIC_DATA = 2, BN_FLG_FREE = 0x8000 };

typedef struct {
    u32 *d;
    int top;
    int dmax;
    int neg;
    int flags;
} BIGNUM;

/* The callback receives a step index, then -1 on exit. / 回调按步骤调用，退出时传入 -1。 */
typedef struct BN_PROGRESS {
    int (*notify)(struct BN_PROGRESS *, int, int);
} BN_PROGRESS;

enum { BN_CTX_NUM = 12 };

typedef struct {
    int tos;
    BIGNUM bn[BN_CTX_NUM + 1];
    int flags;
    BN_PROGRESS *progress;
} BN_CTX;

typedef struct {
    BIGNUM N, Nr;
    int num_bits, shift, flags;
} BN_RECP_CTX;

typedef struct {
    int use_word, reserved, modulusWords;
    BIGNUM RR, N, Ni;
    u32 n0;
    int flags;
} BN_MONT_CTX;

int BN_MONT_CTX_set(BN_MONT_CTX *mont, const BIGNUM *mod, BN_CTX *ctx);
BN_MONT_CTX *BN_MONT_CTX_new(void);
void BN_MONT_CTX_free(BN_MONT_CTX *ctx);
void BN_RECP_CTX_init(BN_RECP_CTX *ctx);
int BN_RECP_CTX_set(BN_RECP_CTX *ctx, const BIGNUM *n, BN_CTX *work);
void BN_RECP_CTX_free(BN_RECP_CTX *ctx);
int BN_is_bit_set(const BIGNUM *a, int n);
void BN_MONT_CTX_init(BN_MONT_CTX *ctx);
BN_CTX *BN_CTX_new(void);
void BN_CTX_free(BN_CTX *ctx);
BIGNUM *BN_bin2bn(const unsigned char *src, u32 len, BIGNUM *a);
int BN_bn2bin(const BIGNUM *a, unsigned char *out);
void BN_CTX_init(BN_CTX *ctx);
void BN_clear(BIGNUM *a);
int BN_ucmp(const BIGNUM *a, const BIGNUM *b);
BIGNUM *bn_expand2(BIGNUM *a, int words);
void BN_clear_free(BIGNUM *a);
int BN_num_bits_word(u32 word);
BIGNUM *BN_new(void);
void BN_free(BIGNUM *a);
void BN_init(BIGNUM *a);
void bn_fix_top(BIGNUM *a);
int BN_num_bits(const BIGNUM *a);
int BN_set_bit(BIGNUM *a, int n);
int BN_set_word(BIGNUM *a, u32 word);
BIGNUM *BN_copy(BIGNUM *dst, const BIGNUM *src);

void bn_expand_top(BIGNUM *a, int words);
u32 bn_div_words(u32 hi, u32 lo, u32 d);
void bn_reduce_montgomery(u32 *r, u32 *a, const u32 *n, int count, u32 n0);
int bn_exp_window(const BIGNUM *p, const unsigned char **out, int unused, BN_CTX *ctx);
u32 bn_sub_words(u32 *dst, const u32 *a, const u32 *b, int count);
void bn_sqr_words(u32 *r, const u32 *a, int count);
u32 bn_add_words(u32 *dst, const u32 *a, const u32 *b, int count);
int BN_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_uadd(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_usub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);

u32 bn_mul_words(u32 *r, const u32 *a, int count, u32 word);
u32 bn_mul_add_words(u32 *r, const u32 *a, int count, u32 word);
void bn_sqr_normal(u32 *r, const u32 *a, int count, u32 *scratch);
int BN_sqr(BIGNUM *r, const BIGNUM *a, BN_CTX *ctx);
void bn_mul_normal(u32 *r, const u32 *a, int na, const u32 *b, int nb);
int BN_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx);

int BN_sub_word(BIGNUM *a, u32 word);
int BN_add_word(BIGNUM *a, u32 word);
int BN_rshift(BIGNUM *r, const BIGNUM *a, int n);
int BN_lshift(BIGNUM *r, const BIGNUM *a, int n);
int BN_reciprocal(BIGNUM *r, const BIGNUM *m, int bits, BN_CTX *ctx);
int BN_div_recp(BIGNUM *q, BIGNUM *r, const BIGNUM *m, BN_RECP_CTX *recp, BN_CTX *ctx);
int BN_mod_mul_reciprocal(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, BN_RECP_CTX *recp, BN_CTX *ctx);
int BN_div(BIGNUM *quot, BIGNUM *rem, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx);
int BN_mod_exp_mont(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *mont);
int BN_mod_exp_recp(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx);
int BN_mod(BIGNUM *r, const BIGNUM *a, const BIGNUM *m, BN_CTX *ctx);
int BN_mod_exp(BIGNUM *r, const BIGNUM *a, const BIGNUM *p, const BIGNUM *m, BN_CTX *ctx);

enum { BN_BITS2 = 32, BN_BYTES = 4 };
#define bn_wexpand(a, words) ((words) <= (a)->dmax ? (a) : bn_expand2((a), (words)))

#endif
