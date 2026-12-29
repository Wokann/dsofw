#include "nitro/mi.h"
#include "hardware/interrupt.h"
#include "types.h"
#include "graphics_resources.h"
#include "lid.h"
#include "dialog.h"
#include "messages.h"
#include "download_list.h"
#include "radio.h"
#include "download_events.h"
#include "ui_controls.h"
#include "ui_flags.h"
#include "text_layouts.h"
#include "cell_layouts.h"
#include "graphics_load.h"
#include "user_settings.h"
#include "dtcm.h"

struct DownloadUi Downloads;

void SetMasterBrightness(volatile u16 *reg, int brightness);
void ShowDownloadHost(const struct DownloadHost *host);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void StopDownloadSession(void);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void ResetDownloadConnection(void);
#endif
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void ApplyMenuPanels(void);
void DrawCardLogo(int x, int y, int palette);
const u16 *CopyUserName(void);
void Arm9SetIrqHandlers(u32 mask, void (*callback)(void));
u32 Arm9EnableIrqs(u32 mask);
unsigned SetVBlankIrq(int enabled);
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);
void InitDownloadPxi(int arg);
void ResetPanelMessages(void);
void SetPanelMode(int arg);
void UpdateSystemFrame(void);
void UpdateMenuPanels(void);
void UpdateDownloadSpinner(void);
void UpdateUiSound(void);
void *ZeroBytes(void *dst, unsigned size);

void BeforeDownloadSleep(void)
{
    SetMasterBrightness((volatile u16 *)0x0400006c, 0);
    SetMasterBrightness((volatile u16 *)0x0400106c, 0);

    if (Downloads.resumePrompt) {
        Downloads.frames = 0;
        Downloads.state = CHANGE_STATE;
        Downloads.nextState = RESUME;
        ResetDialogPanel();
        ClearDownloadList(&Downloads.selection);
    } else if (Downloads.searchActive && !Downloads.showLogo && !Downloads.finished && !Downloads.cancelDisabled) {
        ClearDownloadEvents();
        Downloads.finished = 0;
        Downloads.showLogo = 0;
        Downloads.ready = 0;
        Downloads.connecting = 0;
        Downloads.searchActive = 0;
        Downloads.frames = 0;
        Downloads.state = CHANGE_STATE;
        Downloads.nextState = RESUME;
        ResetDialogPanel();
        ClearDownloadList(&Downloads.selection);
        StopSoundHandle(&Downloads.sound);
        ShowDownloadHost(0);
        if (!Downloads.status) {
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            u32 mask;
            while (Downloads.busy)
                ;
            mask = Arm9DisableIrqReturnPriorMask();
            Downloads.resetting = 1;
            StopDownloadSession();
            Arm9RestoreIrqMask(mask);
            while (Downloads.resetting)
                ;
            Downloads.status = 1;
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            while (Downloads.busy)
                ;
            ResetDownloadConnection();
        #endif
        }
    }
}

void AfterDownloadSleep(void)
{
}

void DownloadVBlank(void)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    GetDtcm()->irqFlags |= 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct Dtcm *dtcm = GetDtcm();
    dtcm->irqFlags = dtcm->irqFlags | 1;
#endif
    UploadDownloadIcons(&Downloads.selection);
    if (!Downloads.showLogo)
        ApplyMenuPanels();
    UploadSpriteLists();
}

void DrawDownloadScreen(void)
{
    struct DownloadSpinner *spin = &Downloads.spinner;
    if (spin->visible) {
        DrawMessageSprites(&spin->boxes[0], 0, 0, 0, 0);
        DrawMessageSprites(&spin->boxes[1], 0, 0, 0, 0);
        spin->visible = 0;
    }
    DrawDialogChoices();
    DrawDialogPanel();
    DrawDownloadList(&Downloads.selection);
    if (Downloads.showLogo) {
        DrawCardLogo(75, 85, -1);
        DrawCellPalette(GetMainSpriteList(), &DownloadCells, &CellLayouts.card, 11, 61, 78, 15);
    }
}

void InitDownloadPlayer(struct DownloadPlayer *player)
{
    const struct ProfileName *name = &USER_SETTINGS->profile.name;

    MIi_CpuCopy16(CopyUserName(), player->name, sizeof(player->name));
    player->length = name->length;
    player->playerId = 0;
    player->color = USER_SETTINGS->profile.theme;
}

#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define SUB_BG1 (*(volatile u16 *)0x0400100a)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)

void InitDownloadScreen(void)
{
    int color = USER_SETTINGS->profile.theme;
    void *context;
    struct DownloadSpinner *spin;

    Arm9SetIrqHandlers(1, DownloadVBlank);
    Arm9EnableIrqs(1);
    (void)REG_IME;
    REG_IME = 1;
    SetVBlankIrq(0);
    SUB_BG0 = (SUB_BG0 & 0x43) | 0x10;
    SUB_BG0 = (SUB_BG0 & ~3) | 2;
    *(volatile u32 *)0x04001010 = 0;
    SUB_BG1 = (SUB_BG1 & 0x43) | 0x4110;
    SUB_BG1 = (SUB_BG1 & ~3) | 3;
    *(volatile u32 *)0x04001014 = 17 | (25 << 16);
    SUB_DISPLAY = (SUB_DISPLAY & ~0x1f00) | 0x1300;
    SetAlphaBlend((volatile u32 *)0x04001050, 1, 2, 0, 16);
    LoadSubBg0Tiles(BgTiles0, 0, (u32)BgTiles1 - (u32)BgTiles0);
    LoadSubBgPalette(Palette0, 0, (u32)Palette1 - (u32)Palette0);
    LoadSubBg0Tilemap(BgMap0, 0, (u32)BgMap1 - (u32)BgMap0);
    LoadSubObjPalette(Palette4, 0, (u32)Palette5 - (u32)Palette4);
    LoadSubBgPalette(Palette6 + color * 32, 0x1e0, 32);
    LoadSubObjPalette(Palette6 + color * 32, 0x1e0, 32);
    InitSpriteList(GetSubSpriteList());
    LoadSpriteResource(GetSubSpriteList(), &MenuCells);
    InitDialogChoices(0x25, 0x2a, 4);
    SetUiFlag0();
    ResetDialogPanel();
    {
        volatile u32 zero = 0;
        MIi_CpuClearFast(zero, &Downloads, sizeof(Downloads));
    }
    context = ResetSubTextContext();
    spin = &Downloads.spinner;
    InitTextContext(context, GetCellTileSize(&MenuCells));
    InitDialogChoiceText(context);
    InitDialogText(context);
    InitLayoutText(context, &spin->boxes[0], &TextLayouts.wireless, 3);
    InitLayoutText(context, &spin->boxes[1], &TextLayouts.wireless, 4);
    InitSoundHandle(&Downloads.sound);
    InitDownloadPlayer(&Downloads.request);
    InitDownloadList(&Downloads.selection);
    InitDownloadPxi(0);
    ResetPanelMessages();
    SetPanelMode(15);
    InitInputState();
    SetKeyRepeatMask(0xc0);
    SetBeforeSleepCallback(BeforeDownloadSleep);
    SetAfterSleepCallback(AfterDownloadSleep);
    SetVBlankIrq(1);
}

void RunDownloadScreen(void)
{
    InitDownloadScreen();
    do {
        RefreshFirmwareUiRenderBuffers();
        UploadTextTiles(ResetMainTextContext());
        UploadTextTiles(ResetSubTextContext());
        UpdateSystemFrame();
        Downloads.list = GetDownloadScan();
        UpdateInputState();
        ResetSpriteLists();
        if (!Downloads.showLogo)
            UpdateMenuPanels();
        UpdateDialogChoices();
        UpdateDialogPanel();
        UpdateDownloadCursor(&Downloads.selection);

        switch (Downloads.state) {
        case FADE_IN: FadeInDownloadUi(&Downloads); break;
        case SEARCH: StartDownloadSearch(&Downloads); break;
        case WAIT_FOR_SEARCH: WaitForDownloadSearch(&Downloads); break;
        case SCANNING: ScanDownloadList(&Downloads); break;
        case LIST: UpdateDownloadList(&Downloads); break;
        case CONFIRM: ConfirmDownload(&Downloads); break;
        case CONNECT: ConnectToDownload(&Downloads); break;
        case WAIT_FOR_REPLY: WaitForDownloadReply(&Downloads); break;
        case WAIT_FOR_DATA: WaitForDownloadData(&Downloads); break;
        case BEGIN: BeginDownloadProgress(&Downloads); break;
        case RETURN_TO_LIST: ReturnToDownloadList(&Downloads); break;
        case DOWNLOADING: UpdateDownloadProgress(&Downloads); break;
        case SHOW_LOGO: ShowDownloadLogo(&Downloads); break;
        case CHECK_LOGO: WaitForDownloadLogo(&Downloads); break;
        case START: FinishDownloadUi(&Downloads); break;
        case QUIT: ConfirmListShutdown(&Downloads); break;
        case FADE_OUT: FadeDownloadScreens(&Downloads); break;
        case RESUME: ConfirmDownloadResume(&Downloads); break;
        case SHUTDOWN: ConfirmDownloadShutdown(&Downloads); break;
        case CHANGE_STATE: ApplyDownloadState(&Downloads); break;
        }
        if (GetDialogPhase() == 1) {
            if (Downloads.state == SCANNING || Downloads.state == CONNECT ||
                Downloads.state == WAIT_FOR_REPLY || Downloads.state == WAIT_FOR_DATA)
                UpdateDownloadSpinner();
        }
        DrawDownloadScreen();
        UpdateUiSound();
    } while (!Downloads.finished);
}

static inline int SelectedSignal(void)
{
    int slot = GetDownloadSelection(&Downloads.selection);
    if (slot >= 0)
        return Downloads.list->hosts[slot].signal;
    return 0;
}

int GetDownloadSignal(void)
{
    int signal;

    /* Use the scan result for the first 60 polls of a connection.
     * 连接后的前 60 次查询沿用扫描时的信号强度。 */
    if (Downloads.connecting) {
        if (Downloads.signalFrames >= 60) {
            signal = GetConnectionSignal();
        } else {
            signal = SelectedSignal();
            Downloads.signalFrames++;
        }
    } else {
        signal = SelectedSignal();
        Downloads.signalFrames = 0;
    }
    return signal;
}

void UpdateDownloadSpinner(void)
{
    struct DownloadSpinner *spin = &Downloads.spinner;
    u16 text[2];

    ZeroBytes(text, sizeof(text));
    spin->visible = 1;
    spin->frames++;
    if (!(spin->frames & 3)) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        spin->glyph++;
        spin->glyph %= 8;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        spin->glyph = *(volatile int *)&spin->glyph + 1;
        spin->glyph = *(volatile int *)&spin->glyph % 8;
    #endif
    }
    /* Eight glyphs, four frames each. / 每四帧切换一次，共八个字形。 */
    text[0] = 0xe020 + spin->glyph;
    DrawMessageText(&spin->boxes[0], text);
    DrawMessageText(&spin->boxes[1], text);
}
