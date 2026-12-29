#include "cell_layouts.h"
#include "message_box.h"
#include "messages.h"
#include "system_frame.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "user_settings.h"

struct StatusBar {
    struct MessageBox time, date, name;
    int frame, visible;
};

static struct StatusBar Bar;
static int BatteryFrame, ColonFrame;
static int BatterySteady = 1;

void FormatCurrentTime(u16 *dst);
void FormatCurrentMonthDay(u16 *dst);
int ReadBatteryStatus(int *status);
void RefreshUserName(void);
static void InitStatusBar(void);
static void DrawStatusBar(void);

#define CLOCK_CELLS &MenuCells, &CellLayouts.clock

void SetupStatusBar(void)
{
    InitStatusBar();
}

void ShowStatusBar(void)
{
    Bar.visible = 1;
}

void RefreshUserName(void)
{
    DrawMessageText(&Bar.name, CopyUserName());
}

void UpdateStatusBar(void)
{
    DrawStatusBar();
}

static void InitStatusBar(void)
{
    InitMessageBox(ResetMainTextContext(), &Bar.name, &TextLayouts.calendar, 129);
    InitMessageBox(ResetMainTextContext(), &Bar.time, &TextLayouts.calendar, 108);
    InitMessageBox(ResetMainTextContext(), &Bar.date, &TextLayouts.calendar, 109);
    Bar.frame = 0;
    Bar.visible = 0;
    RefreshUserName();
}

static void DrawStatusBar(void)
{
    struct SpriteList *list;
    u16 text[10];
    int status;
    int y;

    if (!Bar.visible)
        return;
    if (Bar.frame < 10)
        Bar.frame++;
    y = (Bar.frame << 4) / 10 - 16;
    FormatCurrentTime(text);
    /* The clock separator blinks independently of the battery icon.
     * 时间分隔符和电池图标各自计时闪烁。 */
    if (++ColonFrame < 30)
        text[2] = 0x7f;
    else if (ColonFrame == 60)
        ColonFrame = 0;
    DrawMessageText(&Bar.time, text);
    FormatCurrentMonthDay(text);
    DrawMessageText(&Bar.date, text);

    list = GetMainSpriteList();
    DrawMessageSprites(&Bar.time, 0, y, 0, 1);
    DrawMessageSprites(&Bar.date, 0, y, 0, 1);
    DrawMessageSprites(&Bar.name, 0, y, 0, 1);
    DrawCell(list, CLOCK_CELLS, 6, 0, y);
    DrawCell(list, CLOCK_CELLS, 7, 0, y);
    DrawCell(list, CLOCK_CELLS, 8, 0, y);
    DrawCell(list, CLOCK_CELLS, 9, 0, y);
    DrawCell(list, CLOCK_CELLS, 10, 0, y);

    if (GetFrameState()->frame % 20 == 1) {
        if (ReadBatteryStatus(&status) == 0) {
            if (status == 0)
                BatterySteady = 1;
            else
                BatterySteady = 0;
        } else {
            BatterySteady = 1;
        }
    }
    if (++BatteryFrame == 60)
        BatteryFrame = 0;
    if (BatterySteady || BatteryFrame < 30)
        DrawCell(list, CLOCK_CELLS, BatterySteady ? 11 : 5, 0, y);
    DrawCell(list, CLOCK_CELLS, USER_SETTINGS->gbaOnTouchScreen ? 12 : 2, 0, y);
    DrawCell(list, CLOCK_CELLS, USER_SETTINGS->autoBoot ? 3 : 4, 0, y);
    DrawCellPalette(list, CLOCK_CELLS, 1, 0, y, 15);
}
