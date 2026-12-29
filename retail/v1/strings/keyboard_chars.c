#include "keyboard.h"

const struct KeyboardCharacters KeyboardChars = {
    {
        UNITS16("{BOM}1234567890-=QWERTYUIOPASDFGHJKLZXCVBNM,./;`[]"),
        UNITS16("{BOM}1234567890-=qwertyuiopasdfghjklzxcvbnm,./;`[]"),
        UNITS16("{BOM}!@#$%^&*()_+QWERTYUIOPASDFGHJKLZXCVBNM<>?:~{}"),
    },
    /* Latin */
    UNITS16("{BOM}àáâäèéêëìíîïòóôöœùúûüçñßÀÁÂÄÈÉÊËÌÍÎÏÒÓÔÖŒÙÚÛÜÇÑ¡¿€¢£   "),
    /* Hiragana */
    UNITS16("{BOM}あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよ！？らりるれろわをん、。ー"),
    /* Katakana */
    UNITS16("{BOM}アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨ！？ラリルレロワヲン、。ー"),
    /* Numeric */
    UNITS16("{BOM}1234567890={U+E008}{U+E009}{U+E00A}{U+E00B}{U+E00C}{U+E00D}{U+E00E}{U+E00F}{U+E012}{U+E013}{ALARM}{A}{B}{X}{Y}{L}{R}{D_PAD}{U+E015}{U+E016}{U+E017}{U+E018}{U+E010}{U+E011}+-☆○◇□△▽◎{RIGHT}{LEFT}{UP}{DOWN}★●◆■▲▼{U+E028}"),
    /* Symbols */
    UNITS16("{BOM}!?&″'～:;@~_+-*/×÷=→←↑↓「」“”()<>{}•%※〒#♭♪±$¢£\\^°｜／＼∞∴…™©®"),
};
