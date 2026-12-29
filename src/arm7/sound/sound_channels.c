#include "types.h"
#include "sound_driver.h"

#define CHANNEL_BYTE(i, offset) (*(volatile u8 *)(0x04000400 + (offset) + (i) * 16))
#define CHANNEL_HALF(i, offset) (*(volatile u16 *)(0x04000400 + (offset) + (i) * 16))
#define CHANNEL_CONTROL(i) CONTROL_AT((i) * 16)
#define CHANNEL_TIMER(i) TIMER_AT((i) * 16)
#define CHANNEL_PAN(i) CHANNEL_BYTE(i, 2)

#define CONTROL_AT(offset) (*(volatile u32 *)(0x04000400 + (offset)))
#define SOURCE_AT(offset)  (*(volatile u32 *)(0x04000404 + (offset)))
#define TIMER_AT(offset)   (*(volatile u16 *)(0x04000408 + (offset)))
#define LOOP_AT(offset)    (*(volatile u16 *)(0x0400040a + (offset)))
#define LENGTH_AT(offset)  (*(volatile u32 *)(0x0400040c + (offset)))
#define PAN_CHANNELS 0xfff5
#define FORMAT_PSG 0x60000000

#define SOUND_VOLUME (*(volatile u8 *)0x04000500)
#define SOUND_OUTPUT (*(volatile u8 *)0x04000501)
#define POWER_CONTROL (*(volatile u16 *)0x04000304)

void DisableSoundOutput(void);
void SetPmicControlBits(unsigned char mask);
void ClearPmicControlBits(unsigned char mask);
void SwiSoundBiasIncrease(unsigned delay);
void SwiSoundBiasDecrease(unsigned delay);
void Arm7WaitCycles(unsigned cycles);

u8 ChannelVolumes[16];
int PanAttenuation;
int AdjustChannelVolume(int volume, int pan);

void ConfigurePcmChannel(unsigned channel, const void *source, unsigned format,
                         unsigned repeat, unsigned loopStart, unsigned length,
                         int volume, unsigned shift, unsigned timer, unsigned pan)
{
    unsigned offset = channel * 16;

    ChannelVolumes[channel] = volume;
    if (PanAttenuation > 0 && ((1 << channel) & PAN_CHANNELS))
        volume = AdjustChannelVolume(volume, pan);
    CONTROL_AT(offset) = volume | ((shift << 8) | ((pan << 16)
                               | ((format << 29) | (repeat << 27))));
    TIMER_AT(offset) = 0x10000 - timer;
    LOOP_AT(offset) = loopStart;
    LENGTH_AT(offset) = length;
    SOURCE_AT(offset) = (u32)source;
}

void ConfigurePulseChannel(unsigned channel, unsigned duty, int volume,
                           unsigned shift, unsigned timer, unsigned pan)
{
    unsigned offset = channel * 16;

    ChannelVolumes[channel] = volume;
    if (PanAttenuation > 0 && ((1 << channel) & PAN_CHANNELS))
        volume = AdjustChannelVolume(volume, pan);
    CONTROL_AT(offset) = volume | ((shift << 8) | (((duty << 24) | FORMAT_PSG) | (pan << 16)));
    TIMER_AT(offset) = 0x10000 - timer;
}

void ConfigureNoiseChannel(unsigned channel, int volume, unsigned shift,
                           unsigned timer, unsigned pan)
{
    unsigned offset = channel * 16;

    ChannelVolumes[channel] = volume;
    if (PanAttenuation > 0 && ((1 << channel) & PAN_CHANNELS))
        volume = AdjustChannelVolume(volume, pan);
    CONTROL_AT(offset) = volume | (((pan << 16) | FORMAT_PSG) | (shift << 8));
    TIMER_AT(offset) = 0x10000 - timer;
}

void StopSoundChannel(unsigned channel, unsigned flags)
{
    volatile u32 *reg = &CHANNEL_CONTROL(channel);
    u32 control = *reg & 0x7fffffff;

    if (flags & 1)
        control |= 0x8000;
    *reg = control;
}

void SetChannelVolume(unsigned channel, int volume, unsigned shift)
{
    ChannelVolumes[channel] = volume;
    if (PanAttenuation > 0 && ((1 << channel) & PAN_CHANNELS)) {
        int pan = CHANNEL_PAN(channel);
        volume = AdjustChannelVolume(volume, pan);
    }
    CHANNEL_HALF(channel, 0) = (shift << 8) | volume;
}

void SetChannelTimer(unsigned channel, unsigned timer)
{
    CHANNEL_TIMER(channel) = 0x10000 - timer;
}

void SetChannelPan(unsigned channel, int pan)
{
    CHANNEL_PAN(channel) = pan;
    if (PanAttenuation > 0 && ((1 << channel) & PAN_CHANNELS))
        CHANNEL_BYTE(channel, 0) = AdjustChannelVolume(ChannelVolumes[channel], pan);
}

int IsChannelPlaying(unsigned channel)
{
    return (CHANNEL_BYTE(channel, 3) & 0x80) != 0;
}

void SetPanAttenuation(int level)
{
    int channel;

    PanAttenuation = level;
    for (channel = 0; channel < 16; channel++) {
        if ((1 << channel) & PAN_CHANNELS) {
            int pan = CHANNEL_PAN(channel);
            CHANNEL_BYTE(channel, 0) = AdjustChannelVolume(ChannelVolumes[channel], pan);
        }
    }
}

int AdjustChannelVolume(int volume, int pan)
{
    if (pan < 24) {
        volume = volume * (((0x7fff - PanAttenuation) << 6)
                           + PanAttenuation * (pan + 40)) >> 21;
    } else if (pan > 104) {
        volume = volume * (((PanAttenuation + 0x7fff) << 6)
                           + -PanAttenuation * (pan - 40)) >> 21;
    }
    return volume;
}

void EnableSoundOutput(void)
{
    SOUND_OUTPUT |= 0x80;
}

void DisableSoundOutput(void)
{
    SOUND_OUTPUT &= ~0x80;
}

void PowerDownSound(void)
{
    DisableSoundOutput();
    SwiSoundBiasDecrease(0x80);
    Arm7WaitCycles(0x40000);
    ClearPmicControlBits(1);
    POWER_CONTROL &= ~1;
}

void PowerUpSound(void)
{
    POWER_CONTROL |= 1;
    SetPmicControlBits(1);
    SwiSoundBiasIncrease(0x100);
    Arm7WaitCycles(0x7ab80);
    EnableSoundOutput();
}

void SetMasterVolume(unsigned volume)
{
    SOUND_VOLUME = volume;
}

void SetSoundOutput(unsigned left, unsigned right, unsigned channel1, unsigned channel3)
{
    unsigned enabled = (SOUND_OUTPUT & 0x80) != 0;

    SOUND_OUTPUT = left | ((right << 2) | ((channel1 << 4) | ((enabled << 7) | (channel3 << 5))));
}
