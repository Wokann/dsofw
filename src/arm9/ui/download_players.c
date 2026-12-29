#include "nitro/mi.h"
#include "graphics_resources.h"
#include "cell_layouts.h"
#include "download_list.h"
#include "graphics_load.h"
#include "messages.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "utf16.h"

enum { HIDDEN, OPENING, OPEN, CLOSING };

struct PlayerPanel {
    int state;
    short frame, duration;
    const struct DownloadHost *host;
    struct MessageBox names[15];
    int players;
};

static struct PlayerPanel Panel;
int GetPanelMode(void);
void SetPanelMode(int mode);
static int PlayerScroll(void);
static int PlayerRows(void);
static void SetPlayerName(int index, const struct ScanPlayer *player);
int GetPlayerPanelHeight(void);

#if FW_REGION == KOR
int GetPlayerPanelState(void)
{
    return Panel.state;
}
#endif

void InitPlayerPanel(void)
{
    int i;
    MI_CpuFill8(&Panel, 0, sizeof(Panel));
    for (i = 0; i < 15; i++)
        InitLayoutText(ResetMainTextContext(), &Panel.names[i], &TextLayouts.status, 3);
    Panel.state = HIDDEN;
    Panel.duration = 30;
}

int GetPlayerPanelHeight(void)
{
    return PlayerScroll() < 0 ? 0 : PlayerScroll();
}

void OpenPlayerPanel(const struct DownloadHost *host)
{
    int i, slot;
    Panel.host = host;
    Panel.state = OPENING;
    /* Bit 0 is the host. Compact the active guests into consecutive slots.
     * 位 0 对应主机，参加者按掩码顺序排入连续的显示格。 */
    for (i = 0, slot = 0; i < 15; i++) {
        if (host->playerMask & (2 << i)) {
            SetPlayerName(slot, &host->members[i]);
            slot++;
        }
    }
    Panel.players = host->players;
    Panel.frame = 0;
    Panel.duration = 15 + PlayerRows() * 3;
}

void ClosePlayerPanel(void)
{
    Panel.state = CLOSING;
}

struct PlayerColumnPositions {
    int x[3];
};

static struct PlayerColumnPositions PlayerColumns = { { 0, 84, 169 } };

void DrawPlayerPanel(void)
{
    int i;
    PlayerRows();
    switch (Panel.state) {
    case HIDDEN:
        return;
    case OPENING:
        if (Panel.frame < Panel.duration)
            Panel.frame++;
        if (GetPanelMode() != 17)
            SetPanelMode(17);
        if (Panel.frame == Panel.duration)
            Panel.state = OPEN;
        break;
    case OPEN:
        break;
    case CLOSING:
        if (Panel.frame > 0) {
            Panel.frame--;
            if (Panel.frame == 15)
                SetPanelMode(15);
        }
        if (Panel.frame == 0)
            Panel.state = HIDDEN;
        break;
    }
    for (i = 0; i < Panel.players - 1; i++) {
        struct PlayerColumnPositions columns = PlayerColumns;
        DrawMessageSprites(&Panel.names[i], columns.x[i % 3], i / 3 * 12 + (12 - GetPlayerPanelHeight()), 0, 0);
    }
    DrawCell(GetMainSpriteList(), &MenuCells, &CellLayouts.status,
             17, 0, 12 - GetPlayerPanelHeight());
}

static void SetPlayerName(int index, const struct ScanPlayer *player)
{
    u16 text[11];
    if (index < 15) {
        Utf16StrNCpy(text, player->name, player->length);
        text[player->length] = 0;
        DrawMessageTextWithColor(&Panel.names[index], text, index + 1);
        int color = GetTextEntry(&TextLayouts.status, 3)->style.color;
        LoadMainObjPalette(Palette6 + player->color * 32 + color * 2, 0x1c0 + (index + 1) * 2, 2);
    }
}

static int PlayerRows(void)
{
    int rows = (Panel.players + 1) / 3;
    if (!rows)
        rows = 1;
    return rows;
}

static int PlayerScroll(void)
{
    /* The names scroll in after the first 15 frames. / 第 15 帧后开始滚动玩家名。 */
    int frame = Panel.frame - 15;
    return frame * (12 * PlayerRows()) / (Panel.duration - 15);
}
