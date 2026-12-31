#ifndef CARD_BANNER_H
#define CARD_BANNER_H

#include "types.h"

#if FW_REGION == INTL
    enum { BANNER_LANGUAGES = 6 };
#elif FW_REGION == IQUE
    enum { BANNER_LANGUAGES = 7 };
#elif FW_REGION == KOR
    enum { BANNER_LANGUAGES = 8 };
#endif

struct BannerContent {
    u8 tiles[512];
    u16 palette[16];
    u16 titles[BANNER_LANGUAGES][128];
};

struct CardBanner {
    u8 version, reserved1;

#if FW_REGION == INTL || FW_REGION == IQUE
    u16 crc, chineseCrc;
    u8 reserved[26];
#elif FW_REGION == KOR
    u16 crc[3];
    u8 reserved[24];
#endif

    struct BannerContent content;
};

#ifdef EXTEND_PASSME
int ValidateMenuBanner(struct CardBanner *banner);
int ReadSlot2Banner(struct CardBanner *banner);
#endif
int CopyCardBanner(struct CardBanner *dst);

#endif
