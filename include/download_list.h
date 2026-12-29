#ifndef DOWNLOAD_LIST_H
#define DOWNLOAD_LIST_H

#include "ui_sound.h"
#include "message_box.h"
#include "input.h"
#include "radio_scan.h"

enum { HOSTS = 16, VISIBLE_ROWS = 3, ROW_BUFFERS = 4 };
enum { BROWSE, SCROLL, REMOVE };

struct DownloadHost {
    unsigned short palette[16];
    unsigned char tiles[512];
    unsigned char profileHeader[2];
    unsigned short name[10];
    unsigned char capacity, unknown237;
    unsigned short title[48];
    unsigned short description[96];
    unsigned char players, unknown359;
    unsigned short playerMask, changedMask;
    struct ScanPlayer members[15];
    unsigned char unknown4A8[2];
    unsigned char type, infoVersion, playerVersion;
    unsigned char fileId, unknown4AE[2];
    unsigned long group;
    unsigned char unknown4B4[4];
    struct ScanDescriptor scan;
    unsigned long fragments, expectedFragments;
    unsigned short receivedMask;
    short lifetime;
    unsigned short signal;
    unsigned char sequence, repeats;
};

struct DownloadScan {
    /* Masks for occupied slots, visible rows, complete data and focused scans.
     * 依次记录占用、可显示、数据齐全及定向扫描的槽位。 */
    unsigned short occupied, mask, complete, focused;
    short timeout, misses;
    unsigned short step;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    unsigned short reserved;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    unsigned char selected, reserved;
#endif
    struct DownloadHost hosts[HOSTS];
};

typedef void (*ScanNotification)(int event, struct DownloadHost *host, int slot);

const struct DownloadScan *GetDownloadScan(void);
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define GetLiveDownloadScan GetDownloadScan
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    const struct DownloadScan *GetLiveDownloadScan(void);
    int GetDownloadState(void);
#endif
int UpdateDownloadScan(ScanNotification notify, unsigned short signal);
void ExpireDownloadHosts(ScanNotification notify, int event);
void RemoveDownloadHost(int slot);

/* Three rows are visible. The fourth buffers an incoming row while scrolling.
 * 屏幕显示三行，滚动时用第四份缓存准备即将移入的行。 */
struct DownloadRow {
    unsigned long tileOffset, palette;
    int used, upload;
    unsigned char tiles[512];
    unsigned short colors[16];
    struct MessageBox text[3];
};

struct DownloadEntry {
    struct DownloadEntry *next, *prev;
    struct DownloadRow *row;
    const struct DownloadHost *host;
    int targetY, startY, y;
    int slot, index, active, removing;
};

struct DownloadChain {
    struct DownloadEntry *first, *last;
};

struct DownloadList {
    struct DownloadEntry entries[HOSTS];
    struct DownloadChain chain;
    int count;
    struct ButtonBounds *hitbox;
    int selected, top, frames;
    struct TouchButtons controls;
    int arrows[2];
    int cursor;
    int mode;
    struct DownloadRow rows[ROW_BUFFERS];
};

enum {
    FADE_IN = 0, SEARCH = 1, WAIT_FOR_SEARCH = 2, SCANNING = 3, LIST = 4, CONFIRM = 5,
    CONNECT = 6, WAIT_FOR_REPLY = 7, WAIT_FOR_DATA = 8, BEGIN = 9,
    DOWNLOADING = 10, SHOW_LOGO = 11, CHECK_LOGO = 12,
    START = 13, RETURN_TO_LIST = 14, FULL = 15, ERROR = 16, QUIT = 17,
    FADE_OUT = 18, RESUME = 19, SHUTDOWN = 20, CHANGE_STATE = 21
};

struct DownloadPlayer {
    unsigned char color : 4;
    unsigned char playerId : 4;
    unsigned char length;
    unsigned short name[10];
    unsigned short padding;
};

struct DownloadSpinner {
    int frames, glyph, visible;
    struct MessageBox boxes[2];
};

struct DownloadUi {
    const struct DownloadScan *list;
    struct DownloadPlayer request;
    struct DownloadList selection;
    struct DownloadSpinner spinner;
    int state, nextState, frames;
    int signalFrames, finished, showLogo, ready;
    int connecting, searchActive, cancelDisabled;
    int resumePrompt;
    volatile int resetting;
    int status;
    volatile int busy;
    struct SoundHandle sound;
};

extern struct DownloadUi Downloads;

void UpdateDownloadCursor(struct DownloadList *list);
void DrawDownloadList(struct DownloadList *list);
void UploadDownloadIcons(struct DownloadList *list);
void InitDownloadList(struct DownloadList *list);
void ClearDownloadList(struct DownloadList *list);
void FadeDownloadList(struct DownloadList *list);
int GetDownloadSelection(struct DownloadList *list);
int ChooseDownload(struct DownloadList *list);
void UpdateDownloadEntries(struct DownloadList *list, struct DownloadUi *ui);

void FadeInDownloadUi(struct DownloadUi *ui);
void StartDownloadSearch(struct DownloadUi *ui);
void WaitForDownloadSearch(struct DownloadUi *ui);
void ScanDownloadList(struct DownloadUi *ui);
void UpdateDownloadList(struct DownloadUi *ui);
void ConfirmDownload(struct DownloadUi *ui);
void ConnectToDownload(struct DownloadUi *ui);
void WaitForDownloadReply(struct DownloadUi *ui);
void WaitForDownloadData(struct DownloadUi *ui);
void BeginDownloadProgress(struct DownloadUi *ui);
void UpdateDownloadProgress(struct DownloadUi *ui);
void ShowDownloadLogo(struct DownloadUi *ui);
void WaitForDownloadLogo(struct DownloadUi *ui);
void FinishDownloadUi(struct DownloadUi *ui);
void ReturnToDownloadList(struct DownloadUi *ui);
void ConfirmListShutdown(struct DownloadUi *ui);
void FadeDownloadScreens(struct DownloadUi *ui);
void ConfirmDownloadResume(struct DownloadUi *ui);
void ConfirmDownloadShutdown(struct DownloadUi *ui);
void ApplyDownloadState(struct DownloadUi *ui);

#endif
