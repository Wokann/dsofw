#include "text_chars.h"
#include "system_language.h"
#include "date_patterns.h"
#include "rtc.h"
#include "utf16.h"

void ReadCurrentDate(struct Date *date);
void ReadCurrentTime(struct Time *time);

void CopyMonthDayFormat(u16 *dst);
void CopyDateFormat(u16 *dst);
void FillDateFields(u16 *dst, int year, int month, int day);

void FormatCurrentTime(u16 *dst)
{
    struct Time time;

    ReadCurrentTime(&time);
    dst = WriteTwoDigits(dst, time.hour);
    *dst++ = TEXT_COLON;
    WriteTwoDigits(dst, time.minute);
}

void FormatCurrentDate(u16 *dst)
{
    struct Date date;

    ReadCurrentDate(&date);
    CopyDateFormat(dst);
    FillDateFields(dst, date.year, date.month, date.day);
}

void FormatCurrentMonthDay(u16 *dst)
{
    struct Date date;

    ReadCurrentDate(&date);
    CopyMonthDayFormat(dst);
    FillDateFields(dst, 0, date.month, date.day);
}

void FormatBirthday(u16 *dst)
{
    struct Birthday *birthday = &USER_SETTINGS->profile.birthday;

    CopyMonthDayFormat(dst);
    FillDateFields(dst, 0, birthday->month, birthday->day);
}

void FillDateFields(u16 *dst, int year, int month, int day)
{
    u16 dd[4], mm[4], yy[4];
    u16 *field;

    WriteTwoDigits(yy, year);
    WriteTwoDigits(mm, month);
    WriteTwoDigits(dd, day);

    field = Utf16StrChr(dst, TEXT_YEAR);
    if (field)
        Utf16StrNCpy(field, yy, 2);
    field = Utf16StrChr(dst, TEXT_MONTH);
    if (field)
        Utf16StrNCpy(field, mm, 2);
    field = Utf16StrChr(dst, TEXT_DAY);
    if (field)
        Utf16StrNCpy(field, dd, 2);
}

void CopyDateFormat(u16 *dst)
{
    switch (SYSTEM_LANGUAGE) {
    case JAPANESE:
#if FW_REGION == IQUE || FW_REGION == KOR
    #ifdef EXTEND_8_LANGUAGES
    case CHINESE:
    #endif
    case REGION_LANGUAGE:
#endif
    default:
        Utf16StrCpy(dst, DatePatterns.yearMonthDay);
        break;
    case ENGLISH:
        Utf16StrCpy(dst, DatePatterns.monthDayYear);
        break;
    case GERMAN:
        Utf16StrCpy(dst, DatePatterns.dayMonthYearDots);
        break;
    case FRENCH:
#if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    case ITALIAN:
#endif
    case SPANISH:
        Utf16StrCpy(dst, DatePatterns.dayMonthYear);
        break;
    }
}

void CopyMonthDayFormat(u16 *dst)
{
    switch (SYSTEM_LANGUAGE) {
    case JAPANESE:
#if FW_REGION == IQUE || FW_REGION == KOR
    #ifdef EXTEND_8_LANGUAGES
    case CHINESE:
    #endif
    case REGION_LANGUAGE:
#endif
    case ENGLISH:
    default:
        Utf16StrCpy(dst, DatePatterns.monthDay);
        break;
    case GERMAN:
        Utf16StrCpy(dst, DatePatterns.dayMonthDots);
        break;
    case FRENCH:
#if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
    case ITALIAN:
#endif
    case SPANISH:
        Utf16StrCpy(dst, DatePatterns.dayMonth);
        break;
    }
}
