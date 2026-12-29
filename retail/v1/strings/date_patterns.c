#include "date_patterns.h"

struct DatePatterns DatePatterns = {
    UTF16("MM/DD"),
    UTF16("DD.MM.{NUL}"),
    UTF16("DD/MM"),
    UTF16("20YY/MM/DD{NUL}"),
    UTF16("MM/DD/20YY{NUL}"),
    UTF16("DD.MM.20YY{NUL}"),
    UTF16("DD/MM/20YY{NUL}"),
};
