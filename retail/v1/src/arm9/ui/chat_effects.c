#include "player_manager.h"
#include "ui_sound.h"

enum { EFFECT_PLAYERS = 4, MAX_STEPS = 16 };
enum { HOLD = 25, REST = 26, END_EFFECT = 27, EMPTY_STEP = 28 };
enum { VARY_PITCH = 1, SWING = 2, TRACK_OPTION = 4 };

/* Presets sent with drawings. / 随绘图消息发送的音效预设。 */
struct ChatEffectPresets ChatPresets = {
    { 0, 4, 0, 0, 0, 0, { 1, 4, 9, 11, 16, END_EFFECT } },
    0,
    { 8, 0, 0, 4, 100, 12, { 14, 16, 17, 19, END_EFFECT } },
    { 3, 0, 100, 2, 0, 12, { HOLD, HOLD, HOLD, 14, 16, 17, END_EFFECT } },
    { 1, 100, 0, 0, 0, 26, { END_EFFECT } },
    { 0, 0, 10, 0, 0, 100, { END_EFFECT } }
};

struct EffectPlayer {
    struct SoundHandle handle;
    struct ChatEffect effect;
    u32 started, active;
    u16 delay, interval;
    u8 cursor, variation;
};

#if FW_REGION == INTL && FW_INTL_VERSION < 3
    u32 SoundIdleFrames;
#endif
u32 EffectFrame;
const struct ChatEffect *PendingEffect;
struct EffectPlayer EffectPlayers[EFFECT_PLAYERS];

void SetEffectDelay(int index);
u8 CheckEffectLength(const struct ChatEffect *effect);
void ClearEffect(struct ChatEffect *effect, int count);

void InitChatEffects(void)
{
    u8 i;
    PendingEffect = &ChatPresets.normal;
    for (i = 0; i < EFFECT_PLAYERS; i++) {
        ResetSequenceHandle(&EffectPlayers[i].handle);
        EffectPlayers[i].started = 0;
        ClearEffect(&EffectPlayers[i].effect, MAX_STEPS);
    }
}

void ClearEffect(struct ChatEffect *effect, int count)
{
    int i;
    u8 *data = (u8 *)effect;
    effect->kind = 10;
    for (i = 1; i < 6u; i++)
        data[i] = 0;
    if (count > MAX_STEPS)
        count = MAX_STEPS;
    for (i = 0; i < count; i++)
        effect->steps[i] = EMPTY_STEP;
}

void SelectChatEffect(const struct ChatEffect *effect)
{
    if (effect->kind == 1)
        PendingEffect = &ChatPresets.normal;
    else if (CheckEffectLength(effect))
        PendingEffect = effect;
    else
        PendingEffect = 0;
}

u8 CheckEffectLength(const struct ChatEffect *effect)
{
    u8 length = 0;
    u8 i;
    if (!effect->interval || effect->interval > 48)
        return 0;
    do {
        if ((u8)effect->steps[length++] == END_EFFECT)
            break;
    } while (length < MAX_STEPS + 1);
    for (i = 0; i < length; i++) {
        if ((u8)effect->steps[i] >= 29)
            return 0;
    }
    if (length >= MAX_STEPS + 1)
        length = 0;
    return length;
}

void StartChatEffect(void)
{
    if (PendingEffect) {
        u8 i = 0;
        u8 oldest = 0;
        u32 time = ~0UL;
        struct EffectPlayer *player;
        for (; i < EFFECT_PLAYERS; i++) {
            if (!EffectPlayers[i].active)
                break;
            if (time > EffectPlayers[i].started) {
                time = EffectPlayers[i].started;
                oldest = i;
            }
        }
        /* Fall back to the oldest of the four active effects.
         * 四个槽都在使用时，复用最早启动的一个。 */
        if (i == EFFECT_PLAYERS)
            i = oldest;
        player = &EffectPlayers[i];
        player->active = 1;
        player->delay = 0;
        player->cursor = 0;
        player->variation = (EffectFrame & 15) + 3;
        player->started = EffectFrame;
        player->effect = *PendingEffect;
        PendingEffect = 0;
    }
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
/* The increment reads the counter again after using its previous value.
 * 计数器先参与当前步的计算，递增前再读取一次。 */
static inline u8 ReadEffectCounter(const volatile u8 *counter)
{
    return *counter;
}
#endif

void UpdateChatEffects(void)
{
    signed char step;
    u8 i;
    for (i = 0; i < EFFECT_PLAYERS; i++) {
        struct EffectPlayer *player = &EffectPlayers[i];
        struct ChatEffect *effect = &player->effect;
        if (player->active) {
            if (!player->delay) {
                if (player->cursor == 0)
                    player->interval = effect->interval;
                if (player->cursor >= MAX_STEPS + 1)
                    step = END_EFFECT;
                else {
                #if FW_REGION == INTL && FW_INTL_VERSION < 3
                    step = player->effect.steps[player->cursor++];
                #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                    u8 cursor = player->cursor;
                    player->cursor = ReadEffectCounter(&player->cursor) + 1;
                    step = player->effect.steps[cursor];
                #endif
                }
                if (step <= 24) {
                    SetEffectDelay(i);
                    StopSequenceByHandle(&player->handle, 0);
                    StartPlayerSequence(&player->handle, i, 0, 96, 0, SFX_CHAT_EFFECT);
                    if (effect->flags & VARY_PITCH) {
                        signed char delta = (EffectFrame % player->variation & 3) - 2;
                    #if FW_REGION == INTL && FW_INTL_VERSION < 3
                        player->variation++;
                    #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                        player->variation = ReadEffectCounter(&player->variation) + 1;
                    #endif
                        step += delta;
                        if (step < 0)
                            step = 0;
                        else if (step > 24)
                            step = 24;
                    }
                    SetTrackPitch(&player->handle, 1, step * 64);
                    if (effect->flags & TRACK_OPTION)
                        SetTrackOption(&player->handle, 1, 40);
                } else if (step == REST) {
                    SetEffectDelay(i);
                    StopSequenceByHandle(&player->handle, 0);
                } else if (step == HOLD) {
                    SetEffectDelay(i);
                } else if (step == END_EFFECT) {
                    player->active = 0;
                    StopSequenceByHandle(&player->handle, 0);
                }
            } else {
            #if FW_REGION == INTL && FW_INTL_VERSION < 3
                player->delay--;
            #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
                player->delay = player->delay - 1;
            #endif
            }
        }
    }
    EffectFrame++;
    CheckIdleChannels();
}

void SetEffectDelay(int index)
{
    struct EffectPlayer *player = &EffectPlayers[index];
    int interval = player->interval;
    if (player->effect.flags & SWING) {
        if (player->cursor % 2)
            player->delay = interval + interval / 3;
        else
            player->delay = interval - interval / 3;
    } else {
        player->delay = interval;
    }
}
