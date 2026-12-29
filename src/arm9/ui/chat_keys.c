#include "types.h"
#include "input.h"
#include "repeat_timer.h"

struct ChatKeys {
    struct RepeatTimer timer;
    u16 mask, active;
};

struct ChatKeys ChatKeys;

/* Begin repeating after 40 frames and repeat every 5 frames thereafter.
 * 按住 40 帧后开始连发，此后每 5 帧触发一次。 */
void InitChatTimer(struct RepeatTimer *timer)
{
    timer->frames = 0;
    timer->repeated = 0;
    timer->delay = 40;
    timer->next = 45;
}

void InitRepeatTimer(struct RepeatTimer *timer, int delay, int interval)
{
    timer->frames = 0;
    timer->repeated = 0;
    timer->delay = delay;
    timer->next = delay + interval;
}

void TickRepeatTimer(struct RepeatTimer *timer)
{
    timer->frames++;
    if (timer->frames == timer->delay || timer->frames == timer->next)
        timer->repeated = 1;
    if (timer->frames > timer->next)
        timer->frames = timer->delay + 1;
}

void ResetRepeatTimer(struct RepeatTimer *timer)
{
    timer->frames = 0;
    timer->repeated = 0;
}

int RepeatDue(struct RepeatTimer *timer)
{
    if (timer->frames == timer->delay || timer->frames == timer->next)
        return 1;
    return 0;
}

int HasRepeated(struct RepeatTimer *timer)
{
    return timer->repeated;
}

void InitChatKeys(u16 mask)
{
    InitChatTimer(&ChatKeys.timer);
    ChatKeys.mask = mask;
    ChatKeys.active = 0;
}

void UpdateChatKeys(void)
{
    if (!ChatKeys.active && KeysPressed(ChatKeys.mask)) {
        ChatKeys.active = KeysPressed(ChatKeys.mask);
    } else if (KeysHeld(ChatKeys.active)) {
        TickRepeatTimer(&ChatKeys.timer);
    } else {
        ResetRepeatTimer(&ChatKeys.timer);
        ChatKeys.active = 0;
    }
}

static u16 RepeatedChatKeys(void)
{
    return RepeatDue(&ChatKeys.timer) ? KeysHeld(ChatKeys.active) : 0;
}

u16 GetChatKeys(void)
{
    if (KeysPressed(0x2fff))
        return KeysPressed(0x2fff);
    return RepeatedChatKeys();
}
