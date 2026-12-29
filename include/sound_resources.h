#ifndef SOUND_RESOURCES_H
#define SOUND_RESOURCES_H

void InitSoundReservations(void);
void FreeSoundAlarm(int index);
int ReserveSoundAlarm(void);
void FreeSoundCaptures(unsigned long mask);
int ReserveSoundCaptures(unsigned long mask);
void FreeSoundChannels(unsigned long mask);
int ReserveSoundChannels(unsigned long mask);

#endif
