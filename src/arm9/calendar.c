int IsLeapYear(unsigned long year);

int DaysInMonth(unsigned long year, unsigned long month)
{
    int days = 31;

    if (month == 2) {
        if (IsLeapYear(year))
            days -= 2;
        else
            days -= 3;
    } else if (month == 4 || month == 6 || month == 9 || month == 11) {
        days -= 1;
    }
    return days;
}

/* Year 0 is 2000. The firmware treats year 100 (2100) as a common year.
 * 年份从 2000 年起算，固件对 2100 年单独按平年处理。 */
int IsLeapYear(unsigned long year)
{
    if ((year & 3) != 0 || year == 100)
        return 0;
    return 1;
}
