int IsGregorianLeapYear(unsigned long year)
{
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        return 1;
    return 0;
}

struct MonthLengths {
    unsigned short days[12];
};

static struct MonthLengths CommonYear = { { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 } };

unsigned short GetMonthLength(unsigned long year, unsigned long month, int forceLeapDay)
{
    struct MonthLengths lengths = CommonYear;

    if (forceLeapDay == 1 || IsGregorianLeapYear(year))
        lengths.days[1] = 29;
    return lengths.days[month - 1];
}
