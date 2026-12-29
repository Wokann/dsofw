#include "keyboard.h"

/* Matching columns are alternate forms of the same kana. / 同一列对应同一假名的不同形式。 */
struct KanaTable KanaText = {
    UNITS16("　　　　　がぎぐげござじずぜぞだぢづでどばびぶべぼ　　　　　　ヴ　　ガギグゲゴザジズゼゾダヂヅデドバビブベボ　　　　{NUL}{NUL}"),
    UNITS16("　　　　　　　　　　　　　　　　　　　　ぱぴぷぺぽ　　　　　　　　　　　　　　　　　　　　　　　　パピプペポ　　　　{NUL}{NUL}"),
    UNITS16("ぁぃぅぇぉ　　　　　　　　　　　　っ　　　　　　　ゃゅょゎァィゥェォヵ　　ヶ　　　　　　　　ッ　　　　　　　ャュョヮ{NUL}{NUL}"),
    UNITS16("あいうえおかきくけこさしすせそたちつてとはひふへほやゆよわアイウエオカキクケコサシスセソタチツテトハヒフヘホヤユヨワ{NUL}{NUL}"),
};
