#include "nitro/mi.h"
#include "profile_input.h"
#include "ui_sound.h"
#include "keyboard.h"
#include "user_settings.h"

struct ProfileInput {
    u16 text[26];
    int length, capacity;
    int isMessage;
};

static struct ProfileInput ProfileInput;

static u16 LastProfileCharacter(struct ProfileInput *input);
static void MakeSmallKana(struct ProfileInput *input);
static void MakeSemiVoicedKana(struct ProfileInput *input);
static void MakeVoicedKana(struct ProfileInput *input);
static void DeleteCharacter(struct ProfileInput *input);
static void AppendCharacter(u16 ch, struct ProfileInput *input);
static void InitProfileInput(struct ProfileInput *input, const u16 *text, int length, int capacity);

void BeginNameInput(void)
{
    const struct UserProfile *profile = &USER_SETTINGS->profile;
    InitProfileInput(&ProfileInput, profile->name.text, profile->name.length, 10);
    ProfileInput.isMessage = 0;
}

void BeginMessageInput(void)
{
    const struct UserProfile *profile = &USER_SETTINGS->profile;
    InitProfileInput(&ProfileInput, profile->message.text, profile->message.length, 26);
    ProfileInput.isMessage = 1;
}

void ApplyProfileKey(void)
{
    u16 ch = GetKeyboardCharacter();
    if (ch != 0) {
        switch (ch) {
        case 8:
            DeleteCharacter(&ProfileInput);
            break;
        case 7:
            MakeVoicedKana(&ProfileInput);
            break;
        case 9:
            MakeSemiVoicedKana(&ProfileInput);
            break;
        case 11:
            MakeSmallKana(&ProfileInput);
            break;
        case 10:
            break;
        default:
            AppendCharacter(ch, &ProfileInput);
            break;
        }
    }
}

u16 *GetProfileInputText(void)
{
    return ProfileInput.text;
}

int GetProfileInputLength(void)
{
    return ProfileInput.length;
}

int HasProfileText(void)
{
    int i;
    for (i = 0; i < ProfileInput.length; i++) {
        u16 ch = ProfileInput.text[i];
        if (ch != ' ' && ch != 0x3000)
            return 1;
    }
    return 0;
}

void BackspaceProfile(void)
{
    DeleteCharacter(&ProfileInput);
}

int IsProfileCursorAt(int index)
{
    /* At capacity the cursor stays on the last slot. / 满格时光标停在最后一格。 */
    return index == ProfileInput.length ||
           (ProfileInput.length == ProfileInput.capacity && index == ProfileInput.capacity - 1);
}

void CycleProfileKana(void)
{
    if (GetChatKeyboardPage() == 1 && GetProfileInputLength() > 0) {
        u16 last = LastProfileCharacter(&ProfileInput);
        DeleteCharacter(&ProfileInput);
        AppendCharacter(NextKanaForm(last), &ProfileInput);
    }
}

static void InitProfileInput(struct ProfileInput *input, const u16 *text, int length, int capacity)
{
    MIi_CpuCopy16(text, input->text, length * sizeof(u16));
    input->length = length;
    input->capacity = capacity;
}

static void AppendCharacter(u16 ch, struct ProfileInput *input)
{
    /* At the limit, a new character replaces the last one.
     * 输入已满时，新字符替换最后一个字符。 */
    if (input->length == input->capacity)
        DeleteCharacter(input);
    input->text[input->length] = ch;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    input->length++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    input->length = (unsigned)input->length + 1;
#endif
}

static void DeleteCharacter(struct ProfileInput *input)
{
    if (input->length > 0)
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        input->length--;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        input->length = (unsigned)input->length - 1;
    #endif
    else
        PlayUiSound(SFX_INVALID);
}

static void MakeVoicedKana(struct ProfileInput *input)
{
    u16 last = LastProfileCharacter(input);
    if (last != 0) {
        u16 ch = ToggleVoicedKana(last);
        if (ch != last) {
            DeleteCharacter(input);
            AppendCharacter(ch, input);
        }
    }
}

static void MakeSemiVoicedKana(struct ProfileInput *input)
{
    u16 last = LastProfileCharacter(input);
    if (last != 0) {
        u16 ch = ToggleSemiVoicedKana(last);
        if (ch != last) {
            DeleteCharacter(input);
            AppendCharacter(ch, input);
        }
    }
}

static void MakeSmallKana(struct ProfileInput *input)
{
    u16 last = LastProfileCharacter(input);
    if (last != 0) {
        u16 ch = ToggleSmallKana(last);
        if (ch != last) {
            DeleteCharacter(input);
            AppendCharacter(ch, input);
        }
    }
}

static u16 LastProfileCharacter(struct ProfileInput *input)
{
    if (input->length > 0)
        return input->text[input->length - 1];
    return 0;
}
