#ifndef RADIO_BOOT_H
#define RADIO_BOOT_H

#include "wl_registers.h"

#define POWER_CONTROL (*(volatile u16 *)0x04000304)
#define WIFI_WAIT (*(volatile u16 *)0x04000206)
enum {
    RADIO_TIMEOUT = 0x2000
};

int InitRadioPower(void);
int CheckRadioConfig(void);
void PowerUpRadio(void);
void PowerDownRadio(u16 type);
void ReadRadioFlash(u32 offset, u32 size, void *dst);
void WriteBootRf(u32 value);
int WriteBootBaseband(u32 reg, u32 value);
u16 ReadBootBaseband(u32 reg);

#endif
