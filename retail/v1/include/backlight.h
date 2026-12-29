#ifndef BACKLIGHT_H
#define BACKLIGHT_H

int SetBacklight(int screen, int enabled);
#ifdef USG
    int WritePowerRegister(unsigned long reg, unsigned short value);
    void RestoreBacklight(void);
    #if FW_REGION == KOR
        #include "boot_shared.h"
        int IsLiteConsole(void);
        #define HAS_LIGHT_LEVELS (BOOT_SHARED->backlightLevels && IsLiteConsole())
    #endif
#endif

#endif
