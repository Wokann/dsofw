#ifndef BACKLIGHT_H
#define BACKLIGHT_H

int SetBacklight(int screen, int enabled);
#if defined(USG) || defined(EXTEND_BACKLIGHT5)
    int WritePowerRegister(unsigned long reg, unsigned short value);
    void RestoreBacklight(void);
#endif
#if FW_REGION == KOR || defined(EXTEND_BACKLIGHT5)
    #include "boot_shared.h"
#endif
#ifdef EXTEND_BACKLIGHT5
    enum BacklightMode { LIGHT_SWITCH, LIGHT_LITE, LIGHT_CPU20 };
#endif
#if FW_REGION == KOR
    /* Keep the original alarm UI on its published interface. */
    int IsLiteConsole(void);
    #define HAS_LIGHT_LEVELS (BOOT_SHARED->backlightLevels && IsLiteConsole())
#endif

#endif
