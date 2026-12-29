#include "sound_instrument.h"

void PlayTrackNote(struct SoundTrack *track, struct SoundPlayer *player, int key, int velocity, int ticks)
{
    struct SoundChannel *channel = 0;

    /* Convert sequence ticks to channel updates, rounding up.
     * 根据当前速度把序列时长换成通道更新次数，向上取整。 */
    int length = ticks;
    int tempo = player->tempo * player->tempoRatio;
    length *= 240;
    tempo >>= 8;
    length = (length + (tempo - 1)) / tempo;

    /* A tied note reuses the current channel if it is still playing.
     * 连音时优先沿用仍在发声的通道。 */
    if (track->tie) {
        channel = track->channels;
        if (channel) {
            channel->key = key;
            channel->velocity = velocity;
        }
    }
    if (!channel) {
        struct Instrument instrument;
        u32 mask;

        if (!ReadInstrument(player->bank, track->program, key, &instrument))
            return;
        switch (instrument.type) {
        case INST_PCM:
        case INST_DIRECT:
            mask = 0xffff;
            break;
        case INST_PULSE:
            mask = 0x3f00;
            break;
        case INST_NOISE:
            mask = 0xc000;
            break;
        default:
            return;
        }
        mask &= track->channelMask;
        channel = AllocateSoundChannel(mask, player->priority + track->priority,
                                       track->channelMaskSet, OnTrackChannelEvent, track);
        if (!channel)
            return;
        if (!PlayInstrument(channel, key, velocity, track->tie ? 0 : length,
                            player->bank, &instrument)) {
            channel->priority = 0;
            ClearChannelCallback(channel);
            return;
        }
        channel->next = track->channels;
        track->channels = channel;
    }

    if (track->attack != 0xff)
        SetChannelAttack(channel, track->attack);
    if (track->decay != 0xff)
        SetChannelDecay(channel, track->decay);
    if (track->sustain != 0xff)
        SetChannelSustain(channel, track->sustain);
    if (track->release != 0xff)
        SetChannelRelease(channel, track->release);

    channel->sweepPitch = track->sweepPitch;
    if (track->portamento)
        channel->sweepPitch += (short)((track->portamentoKey - key) * 64);
    if (!track->portamentoTime) {
        channel->sweepLength = length;
    } else {
        int time = track->portamentoTime * track->portamentoTime;
        int pitch = channel->sweepPitch;
        channel->sweepLength = (time * (pitch < 0 ? -pitch : pitch)) >> 11;
    }
    channel->sweepCounter = 0;
}
