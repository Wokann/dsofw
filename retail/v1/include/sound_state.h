#ifndef SOUND_STATE_H
#define SOUND_STATE_H

#include "timer_alarm.h"
#include "sound_shared.h"

struct SoundModulation {
    unsigned char type, speed, depth, range;
    u16 delay;
};

struct WaveParams {
    unsigned char format, loop;
    u16 sampleRate, timer, loopStart;
    u32 length;
};

struct ChannelModulation {
    struct SoundModulation params;
    u16 counter, phase;
};

struct SoundChannel;
struct SoundBank;
typedef void (*SoundChannelCallback)(struct SoundChannel *, int, void *);

enum EnvelopePhase {
    ENVELOPE_ATTACK, ENVELOPE_DECAY, ENVELOPE_SUSTAIN, ENVELOPE_RELEASE
};

enum ChannelEvent {
    CHANNEL_TAKEN, CHANNEL_RELEASED, CHANNEL_FINISHED
};

struct SoundChannel {
    unsigned char id, type, envelope;
    unsigned char active : 1;
    unsigned char starting : 1;
    unsigned char sync;
    unsigned char rootKey;
    u16 reserved;
    unsigned char key, velocity;
    signed char pan, panOffset;
    short volumeOffset, pitchOffset;
    int envelopeLevel, sweepCounter, sweepLength;
    unsigned char attack, sustain;
    u16 decay, release;
    unsigned char priority, panValue;
    u16 volume, timerValue;
    struct ChannelModulation modulation;
    short sweepPitch;
    int length;
    struct WaveParams wave;
    union {
        const void *samples;
        unsigned duty;
    } source;
    SoundChannelCallback callback;
    void *callbackArg;
    struct SoundChannel *next;
};

enum { PLAYER_TRACK_SLOTS = 16, SOUND_TRACK_COUNT = 32, NO_TRACK_ID = 0xff };

struct SoundPlayer {
    unsigned char active, paused, id;
    unsigned char reserved;
    unsigned char priority, volume;
    short volumeOffset;
    /* Shared track IDs, 0xff for a free slot. / 共享音轨编号，0xff 表示空槽。 */
    unsigned char tracks[PLAYER_TRACK_SLOTS];
    u16 tempo, tempoRatio, tempoCounter;
    const struct SoundBank *bank;
};

struct SoundTrack {
    unsigned char allocated : 1;
    unsigned char noteWait : 1;
    unsigned char muted : 1;
    unsigned char tie : 1;
    unsigned char waitForChannels : 1;
    unsigned char portamento : 1;
    unsigned char condition : 1;
    unsigned char channelMaskSet : 1;
    unsigned char reserved;
    u16 program;
    unsigned char volume, expression;
    signed char pitchBend;
    unsigned char bendRange;
    signed char pan, panOffset;
    short volumeOffset, pitchOffset;
    unsigned char attack, decay, sustain, release;
    unsigned char priority;
    signed char transpose;
    unsigned char portamentoKey, portamentoTime;
    short sweepPitch;
    struct SoundModulation modulation;
    u16 channelMask;
    int wait;
    const unsigned char *sequence, *cursor;
    const unsigned char *stack[3];
    unsigned char loopCount[3], depth;
    struct SoundChannel *channels;
};

struct SoundAlarm {
    unsigned char active;
    unsigned char generation;
    u64 delay, period;
    struct TimerAlarm timer;
};

struct SoundState {
    struct SoundChannel channels[16];
    struct SoundPlayer players[SOUND_PLAYER_COUNT];
    struct SoundTrack tracks[SOUND_TRACK_COUNT];
    struct SoundAlarm alarms[8];
};

extern struct SoundState SoundState;
extern struct SoundStatus *Arm7SoundShared;

#endif
