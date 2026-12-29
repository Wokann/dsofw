#include "nitro/mi.h"
#include "text_chars.h"
#include "system_language.h"
#include "graphics_resources.h"
#include "bg_control.h"
#include "cell_layouts.h"
#include "font.h"
#include "messages.h"
#include "rtc.h"
#include "text_layouts.h"
#include "ui_controls.h"
#include "user_settings.h"
#include "utf16.h"

struct Calendar {
    int day, month, year;
    u16 x, y;
};

struct CalendarRow {
    int value[7];
};

static struct Calendar Calendar;
static struct CalendarRow WeekdayMessages = { { 131, 128, 150, 151, 132, 110, 130 } };
static struct CalendarRow WeekdayColors = { { 13, 14, 14, 14, 14, 14, 12 } };

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    #define CALENDAR_YEAR(year) (year)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* RTC years count from 2000. / RTC 年份以 2000 年为起点。 */
#define CALENDAR_YEAR(year) ((year) + 2000)
#endif

extern u16 FormatYearMonth[], FormatMonthYearDots[], FormatMonthYear[];

void ReadCurrentDate(struct Date *date);
int GetWeekday(int year, int month, int day);
u16 GetMonthLength(u32 year, u32 month, int forceLeapDay);
void DrawTextEntry(struct TextSurface *surface, const struct TextEntry *entry, const u16 *text);
int GetPanelOffset(void);

static void UpdateCalendar(struct Calendar *calendar);
static void CopyCalendarRows(int sixWeeks);
static int NeedsSixWeeks(int year, int month, int weekStart);
static void DrawCalendar(struct Calendar *calendar);

void InitCalendar(void)
{
    DrawCalendar(&Calendar);
}

void RefreshCalendar(void)
{
    DrawCalendar(&Calendar);
}

void UpdateCalendarDisplay(void)
{
    UpdateCalendar(&Calendar);
}

static void DrawCalendar(struct Calendar *calendar)
{
    u16 year[4], month[4];
    struct TextSurface surface;
    struct Date date;
    struct CalendarRow weekdays = WeekdayMessages;
    struct CalendarRow colors = WeekdayColors;
    u16 text[16];
    const struct TextEntry *entry;
    struct CellAxis x, y;
    volatile u32 zero;
    unsigned i;
    int first;

    ReadCurrentDate(&date);
    calendar->year = date.year;
    calendar->month = date.month;
    calendar->day = date.day;
    void *tiles = GetMainBg1CharacterBase();
    zero = 0;
    MIi_CpuClearFast(zero, tiles, 0x6000);
    InitTextSurface(&surface, GetMainBg1CharacterBase(), 256, 192, 0, GetSystemFonts());
    WriteTwoDigits(year, date.year);
    WriteTwoDigits(month, date.month);
    switch (SYSTEM_LANGUAGE) {
    case JAPANESE:
#if FW_REGION == IQUE || FW_REGION == KOR
    #ifdef EXTEND_8_LANGUAGES
    case CHINESE:
    #endif
    case REGION_LANGUAGE:
#endif
    default:
        Utf16StrCpy(text, FormatYearMonth);
        break;
    case GERMAN:
        Utf16StrCpy(text, FormatMonthYearDots);
        break;
    case ENGLISH:
    case FRENCH:
#if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    case ITALIAN:
#endif
    case SPANISH:
        Utf16StrCpy(text, FormatMonthYear);
        break;
    }
    Utf16StrNCpy(Utf16StrChr(text, TEXT_YEAR), year, 2);
    Utf16StrNCpy(Utf16StrChr(text, TEXT_MONTH), month, 2);
    DrawTextEntry(&surface, GetTextEntry(&TextLayouts.calendar, 0), text);

    for (i = 0; i < 7; i++) {
        entry = GetTextEntry(&TextLayouts.calendar, i + 1);
        DrawMultilineText(GetSmallFont(), &surface, entry->x, entry->y, entry->dx,
                          entry->dy, GetMessage(weekdays.value[i]), entry->style.color);
    }

    entry = GetTextEntry(&TextLayouts.calendar, 1);
    y = entry->x;
    x = y;
    /* Sunday occupies the first column. / 周日排在第一列。 */
    int weekStart = 0;
    first = (GetWeekday(CALENDAR_YEAR(date.year), date.month, 1) + 7 - weekStart) % 7;
    calendar->x = (first + calendar->day - 1) % 7 * 16;
    calendar->y = (first + calendar->day - 1) / 7 * 16;
    for (i = 0; i < GetMonthLength(date.year, date.month, 0); i++) {
        int day = first + i;
        int column = day % 7;
        WriteDecimal(text, (u16)(i + 1));
        x.position = 136 + column * 16;
    #if FW_REGION == INTL
        y.position = 55 + (day / 7 + 1) * 16;
    #elif FW_REGION == IQUE || FW_REGION == KOR
        y.position = 56 + (day / 7 + 1) * 16;
    #endif
        DrawMultilineText(GetSmallFont(), &surface, x, y, 1, 0, text, colors.value[column]);
    }
    if (NeedsSixWeeks(date.year, date.month, 0))
        CopyCalendarRows(1);
    else
        CopyCalendarRows(0);
}

static int NeedsSixWeeks(int year, int month, int weekStart)
{
    int first = GetWeekday(CALENDAR_YEAR(year), month, 1);
    int days = GetMonthLength(year, month, 0);
    int offset = (first + 7 - weekStart) % 7;
    return offset + days > 35;
}

static void CopyCalendarRows(int sixWeeks)
{
    u16 (*map)[32] = (u16 (*)[32])ResolveMainBg2TilemapAddress();
    /* The two calendar frames share the same destination on BG2.
     * 五行和六行月历在 BG2 上共用同一块目标区域。 */
    int start = sixWeeks ? 15 : 17;
    int x, y;
    y = 0;
    do {
        x = 0;
        const u16 *src = BgMap3[start + y];
        u16 *dst = map[y + 17];
        do {
            dst[x + 15] = src[x + 15];
        } while (++x < 16);
    } while (++y < 4);
}

static void UpdateCalendar(struct Calendar *calendar)
{
    struct Date date;
    struct SpriteList *list;
    ReadCurrentDate(&date);
    if (date.day != calendar->day || date.month != calendar->month || date.year != calendar->year)
        DrawCalendar(calendar);
    list = GetMainSpriteList();
    int offset = GetPanelOffset();
    DrawCellPriority(list, &MenuCells, &CellLayouts.clock, 0,
                     calendar->x, calendar->y + offset, 1);
}
