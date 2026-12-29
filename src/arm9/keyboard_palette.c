#include "graphics_resources.h"
#include "graphics_load.h"
#include "user_settings.h"

/* All keyboard layouts use sub BG palette bank 10.
 * 各键盘布局共用副引擎背景调色板第 10 组。 */
void LoadKeyboardPalette(void)
{
    unsigned long bankSize = sizeof(KeyboardThemePalettes[0]);
    LoadSubBgPalette(KeyboardThemePalettes[GetUserTheme()], 10 * bankSize, bankSize);
}
