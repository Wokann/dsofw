#include "boot_launch.h"
#include "system_frame.h"
#include "user_settings.h"

#define KEY_INPUT (*(volatile u16 *)0x04000130)
#define KEY_XY (*(volatile u16 *)0x027fffa8)
struct CardFlags {
    unsigned char : 2;
    unsigned char autoStart : 1;
};

#define CARD_FLAGS ((const struct CardFlags *)0x027ffe1f)

enum {
    A = 1, B = 2, START = 8, R = 0x100, L = 0x200, X = 0x400, Y = 0x800,
    KEYS = 0x2fff
};

struct FrameState FrameState;

void Arm9SwiVBlankIntrWait(void);

static inline u16 ReadBootKeys(void)
{
    return ((KEY_INPUT | KEY_XY) ^ KEYS) & KEYS;
}

static inline int Slot1Present(void)
{
    return (BOOT_FLAGS & 2) ? 1 : 0;
}

static inline int Slot2Present(void)
{
    return (BOOT_FLAGS & 1) ? 1 : 0;
}

static inline int ForceSlot1(struct FrameState *state, u16 keys)
{
    int force = 0;
    int allowed = 0;

    if (Slot1Present() && state->allowShortcut)
        allowed = 1;
    if (allowed && (keys & (A | B | R | X | Y)) == (A | B | R | X | Y))
        force = 1;
    return force;
}

static inline int CardRequestsBoot(void)
{
    int boot = 0;
    if (Slot1Present() && CARD_FLAGS->autoStart)
        boot = 1;
    return boot;
}

static inline int AutoSlot1Enabled(void)
{
    int enabled = 0;
    if (USER_SETTINGS->autoBoot && Slot1Present())
        enabled = 1;
    return enabled;
}

static inline int AutoSlot1(struct FrameState *state)
{
    int boot = 0;
    if (AutoSlot1Enabled() && !state->startHeld)
        boot = 1;
    return boot;
}

void ReadBootOptions(void)
{
    struct FrameState *state = GetFrameState();
    u16 keys = ReadBootKeys();
    int boot;

    state->option9 = USER_SETTINGS->option9;
    state->setupNeeded = !(USER_SETTINGS->option13 & USER_SETTINGS->option15 &
                           USER_SETTINGS->option11 & USER_SETTINGS->option14 &
                           USER_SETTINGS->option10);
    state->option13 = USER_SETTINGS->option13;
    state->allowShortcut = state->setupNeeded | state->option9;
    state->startHeld = (keys & START) ? 1 : 0;
    state->forceSlot1 = ForceSlot1(state, keys);
    boot = 0;
    if (Slot1Present() && CardRequestsBoot())
        boot = 1;
    state->forceSlot1 |= boot;
    state->autoSlot1 = AutoSlot1(state);
}

void CheckSlot2Boot(void)
{
    struct FrameState *state = GetFrameState();
    u16 keys = ReadBootKeys();

    /* A forced Slot-1 launch takes priority. / 优先处理强制启动 Slot-1。 */
    if (state->forceSlot1)
        return;
    if (state->allowShortcut && (keys & (A | B | L | X | Y)) == (A | B | L | X | Y)) {
        state->bootSlot2 = 1;
    } else if (USER_SETTINGS->autoBoot && Slot2Present() && !state->startHeld) {
        if (!Slot1Present()) {
            state->bootSlot2 = 1;
        } else {
            /* Both slots occupied: sample B for 30 VBlanks. / 双卡时等待 B 键持续 30 帧。 */
            int frames = 0;
            while (keys & B) {
                Arm9SwiVBlankIntrWait();
                keys = ReadBootKeys();
                if (++frames >= 30) {
                    state->bootSlot2 = 1;
                    break;
                }
            }
        }
    }
}

void InitFrameState(void)
{
    FrameState.flags = 0;
    FrameState.frame = 0;
    FrameState.backlightEnabled = 1;
    FrameState.backlightOn = 1;
}

struct FrameState *GetFrameState(void)
{
    return &FrameState;
}
