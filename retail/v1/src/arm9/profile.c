#include "nitro/mi.h"
#include "user_settings.h"

/* Keep one terminator after a full profile string. / 为满长昵称和留言各留一个结束符。 */
u16 ProfileNameText[10 + 1] __attribute__((aligned(4)));
u16 ProfileMessageText[26 + 1] __attribute__((aligned(4)));

const u16 *CopyUserName(void)
{
    struct ProfileName *name = &USER_SETTINGS->profile.name;

    MIi_CpuCopy16(name->text, ProfileNameText, name->length * sizeof(u16));
    ProfileNameText[name->length] = 0;
    return ProfileNameText;
}

const u16 *CopyUserMessage(void)
{
    struct ProfileMessage *msg = &USER_SETTINGS->profile.message;

    MIi_CpuCopy16(msg->text, ProfileMessageText, msg->length * sizeof(u16));
    ProfileMessageText[msg->length] = 0;
    return ProfileMessageText;
}

int GetUserTheme(void)
{
    int theme = USER_SETTINGS->profile.theme;

    /* The firmware still checks the four-bit index. / 原程序仍会检查 4 位主题编号。 */
    if (theme >= 16)
        theme = 1;
    return theme;
}
