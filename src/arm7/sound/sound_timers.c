#include "arm7_thread.h"
#include "sound_driver.h"

#define CAPTURE0 (*(volatile u8 *)0x04000508)
#define CAPTURE1 (*(volatile u8 *)0x04000509)
#define CAPTURE_PAIR (*(volatile u16 *)0x04000508)

void SetChannelTimers(unsigned channels, unsigned timer)
{
    int i;
    for (i = 0; i < 16 && channels; i++, channels >>= 1)
        if (channels & 1)
            SetChannelTimer(i, timer);
}

void SetChannelVolumes(unsigned channels, int volume, unsigned shift)
{
    int i;
    for (i = 0; i < 16 && channels; i++, channels >>= 1)
        if (channels & 1)
            SetChannelVolume(i, volume, shift);
}

void SetChannelPans(unsigned channels, int pan)
{
    int i;
    for (i = 0; i < 16 && channels; i++, channels >>= 1)
        if (channels & 1)
            SetChannelPan(i, pan);
}

void StartSoundTimers(unsigned channels, unsigned captures, unsigned alarms, unsigned flags)
{
    u32 mask = Arm7DisableIrq();
    int i;

    for (i = 0; i < 16 && channels; i++, channels >>= 1)
        if (channels & 1)
            CHANNEL_ENABLE(i) |= 0x80;

    /* Start both captures in a single write. / 同时启动两路采集时只写一次。 */
    if (captures & 1) {
        if (captures & 2)
            CAPTURE_PAIR |= 0x8080;
        else
            CAPTURE0 |= 0x80;
    } else if (captures & 2) {
        CAPTURE1 |= 0x80;
    }

    for (i = 0; i < 8 && alarms; i++, alarms >>= 1)
        if (alarms & 1)
            StartSoundAlarm(i);
    Arm7RestoreIrq(mask);
    UpdateSoundStatus();
}

void StopSoundTimers(unsigned channels, unsigned captures, unsigned alarms, unsigned flags)
{
    u32 mask = Arm7DisableIrq();
    int i;

    for (i = 0; i < 8 && alarms; i++, alarms >>= 1)
        if (alarms & 1)
            StopSoundAlarm(i);
    for (i = 0; i < 16 && channels; i++, channels >>= 1)
        if (channels & 1)
            StopSoundChannel(i, flags);
    if (captures & 1)
        CAPTURE0 = 0;
    if (captures & 2)
        CAPTURE1 = 0;
    Arm7RestoreIrq(mask);
    UpdateSoundStatus();
}
