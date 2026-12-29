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
        { AXIS(27, 0, 0), AXIS(13, 0, 0), 0 },
    } },
    .primary = { "JNCL", 0, COUNT(primary), {
        { AXIS(49, 0, 0), AXIS(15, 0, 0), 0 },
    } },
    .spanish = { "JNCL", 0, COUNT(spanish), {
        { AXIS(8, 0, 0), AXIS(13, 0, 0), 0 },
    } },
    .english = { "JNCL", 0, COUNT(english), {
        { AXIS(24, 0, 0), AXIS(13, 0, 0), 0 },
    } },
};
