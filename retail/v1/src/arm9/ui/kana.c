#include "text_chars.h"
#include "keyboard.h"

u16 NextKanaForm(u16 ch)
{
    int form, column, step;
    const u16 *match;
    const u16 *row;

    /* Blank cells use the full-width space. / 空位用全角空格表示。 */
    if (ch == TEXT_FULLWIDTH_SPACE)
        return ch;

    for (form = 0; form < 4; form++) {
        match = Utf16StrChr(KanaForms[form], ch);
        if (match) {
            column = match - KanaForms[form];
            break;
        }
    }

    if (form < 4) {
        for (step = 1; step < 4; step++) {
            row = KanaForms[(form + step) % 4];
            if (row[column] != TEXT_FULLWIDTH_SPACE)
                return row[column];
        }
    } else {
        return ch;
    }
    return ch;
}
