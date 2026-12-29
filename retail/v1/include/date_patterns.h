#ifndef DATE_PATTERNS_H
#define DATE_PATTERNS_H

struct DatePatterns {
    unsigned short monthDay[6];
    unsigned short dayMonthDots[8];
    unsigned short dayMonth[6];
    unsigned short yearMonthDay[12];
    unsigned short monthDayYear[12];
    unsigned short dayMonthYearDots[12];
    unsigned short dayMonthYear[12];
};

extern struct DatePatterns DatePatterns;

#endif
