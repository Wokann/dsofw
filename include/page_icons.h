#ifndef PAGE_ICONS_H
#define PAGE_ICONS_H

struct IconSet {
    int cells[4];
};

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    extern unsigned short ChatBackdrop;
#endif

extern struct IconSet PageIcons, AlternatePageIcons;

#endif
