#include "types.h"
#include "sound_resources.h"

static u32 ReservedChannels;
static u32 ReservedCaptures;
static u32 ReservedAlarms;

void QueueLockChannels(u32 channels, u32 flags);
void QueueUnlockChannels(u32 channels, u32 flags);

void InitSoundReservations(void)
{
    ReservedChannels = 0;
    ReservedCaptures = 0;
    ReservedAlarms = 0;
}

int ReserveSoundChannels(u32 mask)
{
    if (!mask)
        return 1;
    if (mask & ReservedChannels)
        return 0;
    QueueLockChannels(mask, 0);
    ReservedChannels |= mask;
    return 1;
}

void FreeSoundChannels(u32 mask)
{
    if (mask) {
        QueueUnlockChannels(mask, 0);
        ReservedChannels &= ~mask;
    }
}

int ReserveSoundCaptures(u32 mask)
{
    if (mask & ReservedCaptures)
        return 0;
    ReservedCaptures |= mask;
    return 1;
}

void FreeSoundCaptures(u32 mask)
{
    ReservedCaptures &= ~mask;
}

int ReserveSoundAlarm(void)
{
    u32 bit = 1;
    int index;

    for (index = 0; index < 8; index++, bit <<= 1) {
        if (!(ReservedAlarms & bit)) {
            ReservedAlarms |= bit;
            return index;
        }
    }
    return -1;
}

void FreeSoundAlarm(int index)
{
    ReservedAlarms &= ~(1UL << index);
}
