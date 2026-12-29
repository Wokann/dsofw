#ifndef BACKLIGHT_H
#define BACKLIGHT_H

int SetBacklight(int screen, int enabled);
#ifdef USG
    int WritePowerRegister(unsigned long reg, unsigned short value);
    void RestoreBacklight(void);
#endif

#endif
