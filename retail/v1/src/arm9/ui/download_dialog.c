#include "nitro/mi.h"
#include "types.h"
#include "color.h"
#include "sprite.h"
#if FW_REGION == INTL && FW_INTL_VERSION == 6
    #include "download_transfer.h"
    #include "game_patch.h"
#endif
#include "ui_sound.h"
#include "download_list.h"
#include "download_events.h"
#include "download_digest.h"
#include "dialog.h"
#include "ui_flags.h"

void SetMasterBrightness(volatile u16 *reg, int brightness);
int RequestPowerOff(void);
void ShowDownloadHost(const struct DownloadHost *host);
int SelectDownloadHost(int slot);
int AcceptDownloadReply(void);

#define MAIN_DISPLAY (*(volatile u32 *)0x04000000)
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define HEADER_LOGO ((const u16 *)0x027ffec0)
#define LAYER_MASK (31u << 8)
#define OBJ_LAYER (1u << 12)

static const u16 DownloadWhite[2] = { RGB(31, 31, 31), 0 };
void LoadCardLogo(void);
void LoadMainBgPalette(const void *src, u32 offset, u32 size);
void LoadSubBgPalette(const void *src, u32 offset, u32 size);
void DisableMainDisplay(void);
int MatchesBiosLogo(const u16 *logo);
void LaunchDownload(void);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void StopStereoEffect(void);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    void StopChatBufferProcessor(void);
#endif
void SetAlphaBlend(volatile u32 *control, unsigned first, unsigned second, unsigned eva, unsigned evb);

int InitDownloadWorkspace(void *work, const struct DownloadPlayer *player,
                          u32 low, u32 high, u16 sequence, u32 dma);
void SetDownloadCallback(void (*callback)(int, void *));
int StartDownloadSession(void);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    void StopDownloadSession(void);
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    int StopDownloadSession(void);
    int IsDownloadSessionInactive(void);
    void SetDownloadSelectionFlag(int selected);
    int FirstChoiceReady(void);
    #if FW_REGION == KOR
        int GetPanelStep(void);
        int GetPlayerPanelState(void);
    #endif
    int FinalizeDownloadLaunch(void);
#endif

u16 DownloadSequence;
unsigned char DownloadDigest[DIGEST_SIZE] __attribute__((aligned(4)));
struct FileDescription DownloadReply;
unsigned char DownloadWorkspace[0x6000] __attribute__((aligned(4)));

void DownloadCallback(int event, void *data)
{
    switch (event) {
    case 12:
        PushDownloadEvent(6);
        Downloads.resetting = 0;
        break;
    case 19:
        PushDownloadEvent(10);
        break;
    }
    if (Downloads.resetting)
        return;

    switch (event) {
    case 1:
        PushDownloadEvent(0);
        Downloads.busy = 0;
        break;
    case 2:
        PushDownloadEvent(1);
        break;
    case 3:
        PushDownloadEvent(2);
        break;
    case 7:
        PushDownloadEvent(3);
        MIi_CpuCopy16(data, &DownloadReply, sizeof(DownloadReply));
        break;
    case 6:
        PushDownloadEvent(4);
        break;
    case 9:
        PushDownloadEvent(8);
        break;
    case 10:
        Downloads.cancelDisabled = 1;
        break;
    case 11:
        PushDownloadEvent(9);
    #if FW_REGION == INTL && FW_INTL_VERSION == 6
        PATCH_FLAGS = 1;
        PATCH_KEY = GetDownloadScan()->hosts[DownloadTransfer->slot].scan.game.groupId;
    #endif
        break;
    case 4:
        PushDownloadEvent(7);
        break;
    case 14:
        PushDownloadEvent(5);
        break;
    }
}

void ResetDownloadConnection(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    Downloads.resetting = 1;
    StopDownloadSession();
    Arm9RestoreIrqMask(mask);

    while (Downloads.resetting)
        ;
    Downloads.status = 1;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    if (!IsDownloadSessionInactive()) {
        Downloads.resetting = 1;
        if (!StopDownloadSession()) {
            Arm9RestoreIrqMask(mask);
            while (Downloads.resetting)
                ;
            Downloads.status = 1;
            return;
        }
    }
    Downloads.resetting = 0;
    Arm9RestoreIrqMask(mask);
#endif
}

void CancelDownload(void)
{
    PlayUiSound(SFX_CANCEL);
    ResetDownloadConnection();
}

int UpdateLogoBrightness(struct DownloadUi *ui)
{
    int done = 0;
    int brightness;

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (++ui->frames <= 15) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ui->frames = ui->frames + 1L;
    if (ui->frames <= 15) {
#endif
        brightness = 16 - ui->frames * 16 / 30;
        SetMasterBrightness((volatile u16 *)0x0400006c, brightness);
        SetMasterBrightness((volatile u16 *)0x0400106c, brightness);
    } else if (ui->frames <= 75) {
        SetMasterBrightness((volatile u16 *)0x0400006c, 0);
        SetMasterBrightness((volatile u16 *)0x0400106c, 0);
    } else if (ui->frames <= 90) {
        brightness = (ui->frames - 75) * 16 / 30;
        SetMasterBrightness((volatile u16 *)0x0400006c, brightness);
        SetMasterBrightness((volatile u16 *)0x0400106c, brightness);
    } else {
        done = 1;
    }
    return done;
}

void FadeInDownloadUi(struct DownloadUi *ui)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (++ui->frames <= 15) {
        int alpha = ui->frames * 16 / 15;
        *(volatile u16 *)0x04001052 = alpha | ((16 - alpha) << 8);
    } else {
        StopStereoEffect();
        SUB_DISPLAY = (SUB_DISPLAY & ~LAYER_MASK) | 0x1100;
        SetAlphaBlend((volatile u32 *)0x04001050, 0, 1, 16, 0);
        ui->frames = 0;
        ui->state = SEARCH;
    }
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ui->frames = ui->frames + 1L;
    if (ui->frames <= 15) {
        int alpha = ui->frames * 16 / 15;
        *(volatile u16 *)0x04001052 = alpha | ((16 - alpha) << 8);
    } else {
        StopChatBufferProcessor();
        SUB_DISPLAY = (SUB_DISPLAY & ~LAYER_MASK) | 0x1100;
        SetAlphaBlend((volatile u32 *)0x04001050, 0, 1, 16, 0);
        ui->frames = 0;
        ui->state = SEARCH;
    }
#endif
}

void StartDownloadSearch(struct DownloadUi *ui)
{
    ClearDownloadEvents();
    ClearDownloadList(&ui->selection);
    DownloadSequence++;
    InitDownloadWorkspace(DownloadWorkspace, &ui->request, 0, 0, DownloadSequence, 2);
    SetDownloadCallback(DownloadCallback);
    if (!StartDownloadSession()) {
        u32 mask = Arm9DisableIrqReturnPriorMask();
        ui->ready = 1;
        ui->searchActive = 1;
        ui->busy = 1;
        ui->resumePrompt = 0;
        ui->connecting = 0;
        Downloads.status = 0;
        ui->frames = 0;
        ui->state = WAIT_FOR_SEARCH;
        Arm9RestoreIrqMask(mask);
    }
}

void WaitForDownloadSearch(struct DownloadUi *ui)
{
    switch (PeekDownloadEvent()) {
    case 0:
        PlaySoundHandle(SFX_DOWNLOAD_SEARCH, &ui->sound);
        PopDownloadEvent();
        ui->nextState = SCANNING;
        ui->state = CHANGE_STATE;
        break;
    case -1:
        break;
    default:
        PopDownloadEvent();
        break;
    }
}

void ScanDownloadList(struct DownloadUi *ui)
{
    UpdateDownloadEntries(&ui->selection, ui);
    if (!DialogActive()) {
        SetUiFlag0();
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        if (ui->list->mask) {
            CloseDialog();
            ui->nextState = LIST;
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_SELECT);
            CloseDialog();
            ui->nextState = QUIT;
        }
    }
}

void UpdateDownloadList(struct DownloadUi *ui)
{
    UpdateDownloadEntries(&ui->selection, ui);

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (ChooseDownload(&ui->selection)) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    SetDownloadSelectionFlag(0);
    #if FW_REGION == INTL || FW_REGION == IQUE
    if (FirstChoiceReady() && ChooseDownload(&ui->selection)) {
    #elif FW_REGION == KOR
    if (FirstChoiceReady() && ChooseDownload(&ui->selection) &&
        !GetPanelStep() && !GetPlayerPanelState()) {
    #endif
        SetDownloadSelectionFlag(1);
#endif
        PlayUiSound(SFX_SELECT);
        SetDialogChoiceText(0x29, 1);
        SetDialogChoiceText(0x25, 0);
        ui->nextState = CONFIRM;
        ui->state = CHANGE_STATE;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    } else if (DialogChoiceSelected(1)) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    } else if (FirstChoiceReady() && DialogChoiceSelected(1)) {
#endif
        PlayUiSound(SFX_SELECT);
        ui->nextState = QUIT;
        ui->state = CHANGE_STATE;
    } else if (!ui->list->mask) {
        ui->nextState = SCANNING;
        ui->state = CHANGE_STATE;
    }
}

void ConfirmDownload(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_SELECT);
            CloseDialog();
            ui->nextState = CONNECT;
        } else if (DialogChoiceSelected(1)) {
            int selected = GetDownloadSelection(&ui->selection);
            if (!(ui->list->mask & (1 << selected)))
                FadeDownloadList(&ui->selection);
            PlayUiSound(SFX_CANCEL);
            PlaySoundHandle(SFX_DOWNLOAD_SEARCH, &ui->sound);
            SetDialogChoiceText(0x2a, 1);
            SetDialogChoiceText(0x23, 0);
            CloseDialog();
            ui->nextState = LIST;
        }
    }
}

void ConnectToDownload(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        switch (PeekDownloadEvent()) {
        case 2:
        case 4:
        case 7:
        case 10:
            ResetDownloadConnection();
            CloseDialog();
            ui->nextState = RETURN_TO_LIST;
            break;
        case 1:
            ui->nextState = WAIT_FOR_REPLY;
            ui->state = CHANGE_STATE;
            break;
        case 6:
            CloseDialog();
            ui->nextState = ERROR;
            break;
        case -1:
            if (DialogChoiceSelected(1))
                CancelDownload();
            break;
        default:
            PopDownloadEvent();
            break;
        }
    }
}

void WaitForDownloadReply(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        switch (PeekDownloadEvent()) {
        case 3:
            ui->nextState = WAIT_FOR_DATA;
            ui->state = CHANGE_STATE;
            break;
        case 2:
        case 4:
        case 7:
        case 10:
            ResetDownloadConnection();
            CloseDialog();
            ui->nextState = RETURN_TO_LIST;
            break;
        case 5:
            ResetDownloadConnection();
            CloseDialog();
            ui->nextState = FULL;
            break;
        case 6:
            CloseDialog();
            ui->nextState = ERROR;
            break;
        case -1:
            if (DialogChoiceSelected(1))
                CancelDownload();
            break;
        default:
            PopDownloadEvent();
            break;
        }
    }
}

void WaitForDownloadData(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        switch (PeekDownloadEvent()) {
        case 2:
        case 4:
        case 7:
        case 10:
            ResetDownloadConnection();
            CloseDialog();
            ui->nextState = RETURN_TO_LIST;
            break;
        case 8:
            ui->nextState = BEGIN;
            ui->state = CHANGE_STATE;
            break;
        case 6:
            CloseDialog();
            ui->nextState = ERROR;
            break;
        case -1:
            if (DialogChoiceSelected(1))
                CancelDownload();
            break;
        default:
            PopDownloadEvent();
            break;
        }
    }
}

void BeginDownloadProgress(struct DownloadUi *ui)
{
    ui->state = DOWNLOADING;
}

/* State 21 applies the pending state once the dialog closes.
 * 对话框关闭后，状态 21 才应用下一状态。 */
void UpdateDownloadProgress(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        switch (PeekDownloadEvent()) {
        case 9:
            CloseDialog();
            ui->nextState = SHOW_LOGO;
            break;
        case 6:
            CloseDialog();
            ui->nextState = ERROR;
            break;
        case -1:
            if (!ui->cancelDisabled && DialogChoiceSelected(1))
                CancelDownload();
            break;
        default:
            PopDownloadEvent();
            break;
        }
    }
}

/* Both displays fade to white before the logo appears.
 * 两屏渐白后显示标志。 */
void ShowDownloadLogo(struct DownloadUi *ui)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (++ui->frames <= 30) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ui->frames = ui->frames + 1L;
    if (ui->frames <= 30) {
#endif
        int brightness = ui->frames * 16 / 30;
        SetMasterBrightness((volatile u16 *)0x0400006c, brightness);
        SetMasterBrightness((volatile u16 *)0x0400106c, brightness);
    } else {
        LoadCardLogo();
        MAIN_DISPLAY = (MAIN_DISPLAY & ~LAYER_MASK) | OBJ_LAYER;
        SUB_DISPLAY = SUB_DISPLAY & ~LAYER_MASK;
        LoadMainBgPalette(DownloadWhite, 0, sizeof(u16));
        LoadSubBgPalette(DownloadWhite, 0, sizeof(u16));
        InitSpriteList(GetMainSpriteList());
        LoadSpriteResource(GetMainSpriteList(), &DownloadCells);
        ui->showLogo = 1;
        ui->frames = 0;
        ui->state = CHECK_LOGO;
    }
}

void WaitForDownloadLogo(struct DownloadUi *ui)
{
    if (UpdateLogoBrightness(ui) && ui->ready && MatchesBiosLogo(HEADER_LOGO))
        ui->state = START;
}

void FinishDownloadUi(struct DownloadUi *ui)
{
    DisableMainDisplay();
    SUB_DISPLAY &= ~(1u << 16);
    LaunchDownload();
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3 && FW_INTL_VERSION <= 6) \
 || (FW_REGION == IQUE && FW_IQUE_VERSION == 1)
    FinalizeDownloadLaunch();
#endif
    ui->finished = 1;
}

void ReturnToDownloadList(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        if (ui->selection.mode != REMOVE) {
            ui->nextState = SEARCH;
            ui->state = CHANGE_STATE;
        } else {
            UpdateDownloadEntries(&ui->selection, ui);
        }
    }
}

void ConfirmListShutdown(struct DownloadUi *ui)
{
    if (!DialogActive()) {
    #if FW_REGION == INTL && FW_INTL_VERSION < 3
        ui->state = LIST;
    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
        if (ui->list->mask) {
            ui->nextState = LIST;
            ui->state = CHANGE_STATE;
        } else {
            ui->nextState = SCANNING;
            ui->state = CHANGE_STATE;
        }
    #endif
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_ACCEPT);
            ui->frames = 0;
            ui->state = FADE_OUT;
        } else if (DialogChoiceSelected(1)) {
            PlaySoundHandle(SFX_DOWNLOAD_SEARCH, &ui->sound);
            PlayUiSound(SFX_CANCEL);
            SetDialogChoiceText(0x2a, 1);
            SetDialogChoiceText(0x23, 0);
            if (!ui->list->mask)
                HideFirstChoice();
            CloseDialog();
        }
    }
}

void FadeDownloadScreens(struct DownloadUi *ui)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (++ui->frames <= 30) {
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ui->frames = ui->frames + 1L;
    if (ui->frames <= 30) {
#endif
        int brightness = -(ui->frames * 16) / 30;
        SetMasterBrightness((volatile u16 *)0x0400006c, brightness);
        SetMasterBrightness((volatile u16 *)0x0400106c, brightness);
    } else {
        RequestPowerOff();
    }
}

void ConfirmDownloadResume(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_SELECT);
            CloseDialog();
            ui->nextState = SEARCH;
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            CloseDialog();
            ui->nextState = SHUTDOWN;
        }
    }
}

void ConfirmDownloadShutdown(struct DownloadUi *ui)
{
    if (!DialogActive()) {
        ui->state = CHANGE_STATE;
    } else if (!DialogClosing()) {
        if (DialogChoiceSelected(0)) {
            PlayUiSound(SFX_ACCEPT);
            ui->frames = 0;
            ui->state = FADE_OUT;
        } else if (DialogChoiceSelected(1)) {
            PlayUiSound(SFX_CANCEL);
            CloseDialog();
            ui->nextState = RESUME;
        }
    }
}

static inline void ShowDownloadDisconnect(struct DownloadUi *ui)
{
    FadeDownloadList(&ui->selection);
    StopSoundHandle(&ui->sound);
    PlayUiSound(SFX_PANEL_CHANGE);
    ShowDownloadHost(0);
    PopDownloadEvent();
    HideFirstChoice();
    HideSecondChoice();
    ShowDialog(0x47, 0);
    ui->state = RETURN_TO_LIST;
}

void ApplyDownloadState(struct DownloadUi *ui)
{
    switch (ui->nextState) {
    case SEARCH:
        ShowSecondChoice();
        SetDialogChoiceText(0x2a, 1);
        ui->state = SEARCH;
        break;
    case SCANNING:
        ShowDialog(0x4a, 1);
        HideFirstChoice();
        ShowSecondChoice();
        ui->state = SCANNING;
        break;
    case LIST:
        ShowDownloadHost(0);
        SetDialogChoiceText(0x23, 0);
        ShowFirstChoice();
        ui->state = LIST;
        break;
    case CONFIRM: {
        int slot = GetDownloadSelection(&ui->selection);
        StopSoundHandle(&ui->sound);
        ShowDownloadHost(&ui->list->hosts[slot]);
        ShowDialog(0x45, 1);
        ShowFirstChoice();
        ShowSecondChoice();
        ui->state = CONFIRM;
        break;
    }
    case CONNECT:
        PlaySoundHandle(SFX_DOWNLOAD_CONNECT, &ui->sound);
        SelectDownloadHost(GetDownloadSelection(&ui->selection));
        HideFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(0x27, 1);
        ShowDialog(0x3e, 1);
        ui->connecting = 1;
        ui->state = CONNECT;
        break;
    case WAIT_FOR_REPLY:
        PopDownloadEvent();
        ui->state = WAIT_FOR_REPLY;
        break;
    case WAIT_FOR_DATA:
    #if FW_REGION == INTL
        if (!ReadDownloadDigest(DownloadDigest, &DownloadReply))
    #elif FW_REGION == IQUE || FW_REGION == KOR
        if (!ReadDownloadDigest(DownloadDigest, &DownloadReply, VERIFY_DOWNLOAD))
    #endif
            ui->ready = 0;
        PopDownloadEvent();
        AcceptDownloadReply();
        ui->state = WAIT_FOR_DATA;
        break;
    case BEGIN:
    #if FW_REGION == INTL
        if (ui->ready && !CheckDownloadDigest(DownloadDigest, &DownloadReply))
    #elif FW_REGION == IQUE || FW_REGION == KOR
        if (ui->ready && !CheckDownloadDigest(DownloadDigest, &DownloadReply, VERIFY_DOWNLOAD))
    #endif
            ui->ready = 0;
        PopDownloadEvent();
        ui->state = BEGIN;
        break;
    case SHOW_LOGO:
        StopSoundHandle(&ui->sound);
        PlayUiSound(SFX_DOWNLOAD_LOGO);
        ui->frames = 0;
        ui->state = SHOW_LOGO;
        break;
    case ERROR:
        FadeDownloadList(&ui->selection);
        StopSoundHandle(&ui->sound);
        ShowDownloadHost(0);
        PopDownloadEvent();
        HideFirstChoice();
        HideSecondChoice();
        ShowDialog(0x3f, 0);
        ui->state = RETURN_TO_LIST;
        break;
    case RETURN_TO_LIST:
        ShowDownloadDisconnect(ui);
        break;
    case FULL:
        ShowDownloadDisconnect(ui);
        break;
    case QUIT:
        StopSoundHandle(&ui->sound);
        ShowDialog(0x48, 1);
        SetDialogChoiceText(0x25, 0);
        SetDialogChoiceText(0x27, 1);
        ShowFirstChoice();
        ShowSecondChoice();
        ui->state = QUIT;
        break;
    case RESUME:
        ShowDialog(0x46, 1);
        ShowFirstChoice();
        ShowSecondChoice();
        SetDialogChoiceText(0x25, 0);
        SetDialogChoiceText(0x29, 1);
        ui->resumePrompt = 1;
        ui->state = RESUME;
        break;
    case SHUTDOWN:
        ShowDialog(0x48, 1);
        SetDialogChoiceText(0x25, 0);
        SetDialogChoiceText(0x27, 1);
        ShowFirstChoice();
        ShowSecondChoice();
        ui->state = SHUTDOWN;
        break;
    }
    ui->nextState = -1;
}
