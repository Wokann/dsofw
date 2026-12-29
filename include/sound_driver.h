#ifndef SOUND_DRIVER_H
#define SOUND_DRIVER_H

#include "sound_state.h"

#define CHANNEL_ENABLE(i) (*(volatile unsigned char *)(0x04000403 + (i) * 16))

extern const short SoundVolumeTable[128];
extern u32 WeakChannelLocks, StrongChannelLocks;

struct SoundChannel *AllocateSoundChannel(u32 channels, int priority, int ignoreWeakLocks,
                                          SoundChannelCallback callback, void *arg);
void OnTrackChannelEvent(struct SoundChannel *channel, int event, void *arg);
int StartPcmVoice(struct SoundChannel *channel, const struct WaveParams *wave,
                  const void *data, int length);
int StartPulseVoice(struct SoundChannel *channel, unsigned duty, int length);
int StartNoiseVoice(struct SoundChannel *channel, int length);
int GetModulation(struct ChannelModulation *mod);
void StepModulation(struct ChannelModulation *mod);
long long MultiplySoundValue(long long value, long long scale);
int UpdateSweepPitch(struct SoundChannel *channel, int tick);
int UpdateModulation(struct SoundChannel *channel, int tick);
int UpdateEnvelope(struct SoundChannel *channel, int tick);
void SetChannelAttack(struct SoundChannel *channel, int attack);
void SetChannelDecay(struct SoundChannel *channel, int decay);
void SetChannelSustain(struct SoundChannel *channel, int sustain);
void SetChannelRelease(struct SoundChannel *channel, unsigned char release);
void ClearChannelCallback(struct SoundChannel *channel);
int IsSoundChannelActive(struct SoundChannel *channel);
void ReleaseSoundChannel(struct SoundChannel *channel);
void InitSoundModulation(struct SoundModulation *modulation);
void UpdateChannelRegisters(void);
void UpdateSoundChannels(int tick);
void InitChannelState(void);

int IsCaptureActive(unsigned id);
int IsChannelPlaying(unsigned channel);
void StopSoundChannel(unsigned channel, unsigned flags);
void SetChannelTimer(unsigned channel, unsigned timer);
void SetChannelVolume(unsigned channel, int volume, unsigned shift);
void SetChannelPan(unsigned channel, int pan);
void StartSoundAlarm(int id);
void StopSoundAlarm(int id);
void InitSoundAlarms(void);
void UpdateSoundStatus(void);
void EnableSoundOutput(void);

void AdvanceSequence(struct SoundPlayer *player);
void ResetPlayer(struct SoundPlayer *player, const struct SoundBank *bank);
void InitTrack(struct SoundTrack *track);
int AllocateSoundTrack(void);
void SetTrackCursor(struct SoundTrack *track, const unsigned char *sequence, u32 offset);
void CacheSequenceData(const unsigned char *address);
unsigned char ReadSequenceByte(struct SoundTrack *track);
u16 ReadSequenceHalfword(struct SoundTrack *track);

u16 NextSoundRandom(void);
u32 ReadSequenceOffset(struct SoundTrack *track);
int ReadSequenceArgument(struct SoundTrack *track, struct SoundPlayer *player, int type);
void PlayTrackNote(struct SoundTrack *track, struct SoundPlayer *player, int key, int velocity, int ticks);
short *GetSequenceVariable(struct SoundPlayer *player, int index);
int StepTrack(struct SoundTrack *track, struct SoundPlayer *player);
int StepSequence(struct SoundPlayer *player);
void InitSequenceState(void);
void UpdateSoundSequences(int tick);

struct SoundTrack *GetPlayerTrack(struct SoundPlayer *player, int index);
void ReleaseTrackChannels(struct SoundTrack *track, struct SoundPlayer *player, int release);
void UpdateTrackChannels(struct SoundTrack *track, struct SoundPlayer *player);
void FreePlayerTrack(struct SoundPlayer *player, int index);
void CloseSoundTrack(struct SoundTrack *track, struct SoundPlayer *player);
void FinishSequence(struct SoundPlayer *player);
void UpdatePlayerChannels(struct SoundPlayer *player);

void CopySoundState(const void *src, void *dest, u32 size);
void StartSequence(u32 player, const unsigned char *sequence, u32 offset, const struct SoundBank *bank);
void StopSequence(u32 player);
void PauseSequence(u32 player, u32 pause);
void SetPlayerParameter(u32 player, u32 offset, u32 value, u32 width);
void SetTrackParameter(u32 player, u32 tracks, u32 offset, u32 value, u32 width);
void SetTrackMute(u32 player, u32 tracks, u32 mute);
void SetTrackChannelMask(u32 player, u32 tracks, u32 channels);
void SetSoundPlayerVariable(unsigned player, unsigned index, short value);
void SetSoundGlobalVariable(unsigned index, short value);
void StartSoundTimers(unsigned channels, unsigned captures, unsigned alarms, unsigned flags);
void StopSoundTimers(unsigned channels, unsigned captures, unsigned alarms, unsigned flags);
void ConfigureSoundCapture(unsigned id, unsigned format, void *dest, unsigned length,
                           int repeat, unsigned input, unsigned output);
void ConfigureSoundAlarm(int id, u64 delay, u64 period, unsigned generation);
void SetChannelTimers(unsigned channels, unsigned timer);
void SetChannelVolumes(unsigned channels, int volume, unsigned shift);
void SetChannelPans(unsigned channels, int pan);
void ConfigurePcmChannel(unsigned channel, const void *source, unsigned format,
                         unsigned repeat, unsigned loopStart, unsigned length,
                         int volume, unsigned shift, unsigned timer, unsigned pan);
void ConfigurePulseChannel(unsigned channel, unsigned duty, int volume,
                           unsigned shift, unsigned timer, unsigned pan);
void ConfigureNoiseChannel(unsigned channel, int volume, unsigned shift,
                           unsigned timer, unsigned pan);
void SetPanAttenuation(int level);
void SetMasterVolume(unsigned volume);
void SetSoundOutput(unsigned left, unsigned right, unsigned channel1, unsigned channel3);
void LockSoundChannels(u32 channels, u32 flags);
void UnlockSoundChannels(u32 channels, u32 flags);
void StopUnlockedChannels(u32 channels, u32 flags);
void InvalidateSequenceData(u32 start, u32 end);
void InvalidateBankData(u32 start, u32 end);
void InvalidateWaveData(u32 start, u32 end);

#endif
