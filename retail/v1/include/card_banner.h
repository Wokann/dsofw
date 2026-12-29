#ifndef CARD_BANNER_H
#define CARD_BANNER_H

#include "types.h"

enum { BANNER_LANGUAGES = 6 };

struct BannerContent {
    u8 tiles[512];
    u16 palette[16];
    u16 titles[BANNER_LANGUAGES][128];
};

struct CardBanner {
    u8 version, reserved1;

    u16 crc, chineseCrc;
    u8 reserved[26];

    struct BannerContent content;
};

int CopyCardBanner(struct CardBanner *dst);

#endif
