#ifndef CHAT_SOUND_H
#define CHAT_SOUND_H

struct SoundHandle {
    struct SoundPlayer *player;
};

/* The 26-byte sound descriptor precedes the drawing in a received message.
 * 收到的消息在笔迹前带有 26 字节的音效描述。 */
struct ChatEffect {
    unsigned char kind, interval;
    unsigned char field2, field3, flags, field5;
    signed char steps[20];
};

struct ChatEffectPresets {
    struct ChatEffect normal;
    unsigned short padding;
    struct ChatEffect up, left, down, right;
};

extern struct ChatEffectPresets ChatPresets;

void ResetSequenceHandle(struct SoundHandle *handle);
void StopSequenceByHandle(struct SoundHandle *handle, int frames);
void SetTrackPitch(struct SoundHandle *handle, unsigned mask, int pitch);
void InitChatEffects(void);
void PlayReceivedEffect(const struct ChatEffect *effect);
void SelectChatEffect(const struct ChatEffect *effect);
void StartChatEffect(void);
void UpdateChatEffects(void);
void StartStrokeSound(int sound);
void UpdateStrokeSound(int distance);
void StopStrokeSound(void);
void InitChatSound(void);
void UpdateChatSound(void);

#endif
