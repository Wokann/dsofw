#include "cell_layouts.h"

#define COUNT(name) (sizeof(HealthCells.name.entries) / sizeof(struct CellEntry))

const struct HealthCells HealthCells = {
    .french = { "JNCL", 0, COUNT(french), {
        { AXIS(29, 0, 0), AXIS(13, 0, 0), 0 },
    } },
    .german = { "JNCL", 0, COUNT(german), {
        { AXIS(13, 0, 0), AXIS(13, 0, 0), 0 },
    } },
    .italian = { "JNCL", 0, COUNT(italian), {
    #if FW_REGION == INTL || FW_REGION == IQUE || defined(EXTEND_8_LANGUAGES)
        { AXIS(27, 0, 0), AXIS(13, 0, 0), 0 },
    #elif FW_REGION == KOR
        { AXIS(22, 0, 0), AXIS(12, 0, 0), 0 },
    #endif
    } },
#ifdef EXTEND_8_LANGUAGES
    .chinese = { "JNCL", 0, COUNT(chinese), {
        { AXIS(58, 0, 0), AXIS(78, 0, 0), 0 },
    } },
    .korean = { "JNCL", 0, COUNT(korean), {
        { AXIS(22, 0, 0), AXIS(12, 0, 0), 0 },
    } },
#endif
    .primary = { "JNCL", 0, COUNT(primary), {
    #if FW_REGION == INTL || FW_REGION == KOR
        { AXIS(49, 0, 0), AXIS(15, 0, 0), 0 },
    #elif FW_REGION == IQUE
        { AXIS(58, 0, 0), AXIS(78, 0, 0), 0 },
    #endif
    } },
    .spanish = { "JNCL", 0, COUNT(spanish), {
        { AXIS(8, 0, 0), AXIS(13, 0, 0), 0 },
    } },
    .english = { "JNCL", 0, COUNT(english), {
        { AXIS(24, 0, 0), AXIS(13, 0, 0), 0 },
    } },
};
