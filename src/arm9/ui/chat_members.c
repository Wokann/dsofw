#include "nitro/mi.h"
#include "types.h"
#include "text_chars.h"
#include "chat_members.h"
#include "font.h"
#include "cell_layouts.h"
#include "messages.h"
#include "text_layouts.h"
#include "ui_controls.h"

enum { MAX_MEMBERS = 16, NAME_SPAN = 224, NAME_MARGIN = 16 };

int MemberCount;
struct MemberLabel MemberLabels[MAX_MEMBERS];

#define MEMBER_CELL &ChatCells, &CellLayouts.menuIcons

void LayoutMemberLabels(void);
void FitMemberNames(void);
void PlaceMemberNames(int x);

static inline int MemberPalette(unsigned color)
{
    return (color >> 1) + 8;
}

static inline void ClearLabels(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, MemberLabels, sizeof(MemberLabels));
}

void InitMemberLabels(void)
{
    int i;
    ClearLabels();
    MemberCount = 0;
    for (i = 0; i < MAX_MEMBERS; i++)
        InitLayoutText(ResetSubTextContext(), &MemberLabels[i].box, &TextLayouts.networkNames, 1);
}

void RefreshMemberLabels(void)
{
    int i;
    MemberCount = 0;
    for (i = 0; i < MAX_MEMBERS; i++) {
        const struct ChatProfile *profile = GetPeerProfile(GetChatPeer(i));
        if (profile) {
            Utf16StrNCpy(MemberLabels[MemberCount].name, profile->name, 10);
            Utf16StrNCpy(MemberLabels[MemberCount].message, profile->message, 26);
            MemberLabels[MemberCount].color = profile->color;
            MemberCount++;
        }
    }
    LayoutMemberLabels();
}

void DrawMemberLabels(void)
{
    int i;
    for (i = 0; i < MemberCount; i++) {
        int cell, width, tiles, shortEnd, j;
        u16 color;
        struct MemberLabel *label = &MemberLabels[i];
        if (label->box.width)
            DrawMessageSprites(&label->box, label->x - 1, 0, 0, 0);
        /* Two colors per palette bank, selected by the low bit.
         * 每组调色板对应两种颜色，最低位决定使用哪一个图块。 */
        color = label->color;
        cell = color % 2 ? 24 : 23;
        DrawCellPalette(GetSubSpriteList(), MEMBER_CELL, cell, label->x, 0, MemberPalette(color));
        width = label->box.width;
        tiles = ((width + 2) & ~7) / 8;
        shortEnd = ((width + 7) & ~7) - tiles * 8 < 4 ? 1 : 0;
        for (j = 0; j < tiles + 1; j++)
            DrawCellPalette(GetSubSpriteList(), MEMBER_CELL, 21, label->x + j * 8, 0, 0);
        DrawCellPalette(GetSubSpriteList(), MEMBER_CELL, 22, label->x + j * 8 - (shortEnd * 8) / 2, 0, 0);
    }
}

struct MemberLabel *FindMemberAtX(int x)
{
    int i = 0;
    int count = MemberCount;
    for (; i < count; i++) {
        struct MemberLabel *label = &MemberLabels[i];
        int left = label->x + 21;
        int right = left + label->box.width + NAME_MARGIN;
        if (left < x && x < right)
            return label;
    }
    return 0;
}

void LayoutMemberLabels(void)
{
    int available = NAME_SPAN - 14 * MemberCount;
    int i;
    int width = 0;
    for (i = 0; i < MemberCount; i++)
        width += MeasureTextWidth(GetSmallFont(), MemberLabels[i].name, 1) + 2;
    /* Right-align full names when they fit, otherwise share the strip equally.
     * 空间足够时整排昵称靠右，放不下时均分宽度并用省略号截短。 */
    if (width <= available)
        PlaceMemberNames(available - width);
    else
        FitMemberNames();
}

void PlaceMemberNames(int x)
{
    int i;
    for (i = 0; i < MemberCount; i++) {
        DrawLayoutText(&MemberLabels[i].box, &TextLayouts.networkNames,
                       MemberLabels[i].color % 2 ? 2 : 1);
        DrawMessageText(&MemberLabels[i].box, MemberLabels[i].name);
        MemberLabels[i].box.palette = MemberPalette(MemberLabels[i].color);
        MemberLabels[i].x = x;
        x += MemberLabels[i].box.width + NAME_MARGIN;
    }
}

void FitMemberNames(void)
{
    u16 text[11];
    int step, available, i;
    text[10] = 0;
    step = NAME_SPAN / MemberCount;
    available = step - NAME_MARGIN;

    for (i = 0; i < MemberCount; i++) {
        Utf16StrNCpy(text, MemberLabels[i].name, 10);
        while (text[0]) {
            if (MeasureTextWidth(GetSmallFont(), text, 1) < available)
                break;
            *(text + Utf16StrLen(text) - 1) = 0;
            if (Utf16StrLen(text))
                *(text + Utf16StrLen(text) - 1) = TEXT_ELLIPSIS;
        }
        DrawLayoutText(&MemberLabels[i].box, &TextLayouts.networkNames,
                       MemberLabels[i].color % 2 ? 2 : 1);
        DrawMessageText(&MemberLabels[i].box, text);
        MemberLabels[i].box.palette = MemberPalette(MemberLabels[i].color);
        MemberLabels[i].x = step * i;
    }
}
