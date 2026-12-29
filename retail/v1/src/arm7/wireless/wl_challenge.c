#include "wl_fragment.h"
#include "wl_registers.h"

void SeedWlRandom(u16 seed);
u16 NextWlRandom(void);
u8 ReadWlByte(const u8 *address);

void WriteWlChallenge(unsigned peer, struct WlTxFrame *frame)
{
    u16 seed = WL_RANDOM + (WL_RANDOM << 8);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u16 *dst;
    unsigned length;
    unsigned i;

    if (!seed)
        seed = 1;
    SeedWlRandom(seed);
    WL_DEVICE->settings.peers[peer].challengeSeed = seed;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned length;
    unsigned i;
    u16 *dst;

    if (!seed)
        seed = 1;
    SeedWlRandom(seed);
    SetWlPeerChallenge(peer, seed);
#endif

    dst = frame->body.auth.challenge;
    length = ReadWlByte(&frame->body.auth.length);
    for (i = 0; i < length; i += 2)
        *dst++ = NextWlRandom();
}

int CheckWlChallenge(const struct WlRxFrame *frame)
{
    unsigned length;
    unsigned i;
    const u16 *src;

    /* Replay the peer's sequence, comparing only the low byte of an odd tail.
     * 按节点记录重现序列，长度为奇数时最后只比较低字节。 */
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    SeedWlRandom(WL_DEVICE->settings.peers[frame->peer].challengeSeed);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SeedWlRandom(GetWlPeerChallenge(frame->peer));
#endif
    src = (const u16 *)(frame->rx.data + sizeof(struct WlAuthBody));
    length = ReadWlByte(frame->rx.data + sizeof(struct WlAuthBody) - 1);
    for (i = 0; i < length / 2; i++) {
        if (*src++ != NextWlRandom())
            return 0;
    }
    if ((length & 1) && (*src & 255) != (NextWlRandom() & 255))
        return 0;
    return 1;
}
