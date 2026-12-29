#include "wl_device.h"

void CopyInitialWlGameInfo(const u16 *src, void *dst, u32 size);

int InitWlGameInfo(u16 size, const u16 *info)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GAME_LINK (WL_DEVICE->link)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct WlLink *link = &WL_DEVICE->link;
#define GAME_LINK (*link)
#endif
    if (size > 128)
        return 4;
    /* The halfword copier rounds size + 1 up to an even count.
     * 底层按半字复制，实际字节数为 size + 1 向上取偶。 */
    CopyInitialWlGameInfo(info, GAME_LINK.gameInfo, size + 1);
    GAME_LINK.gameInfoSize = size;
    return 0;
#undef GAME_LINK
}
