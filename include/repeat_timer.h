#ifndef REPEAT_TIMER_H
#define REPEAT_TIMER_H

struct RepeatTimer {
    unsigned short frames, delay, next, repeated;
};

void InitChatTimer(struct RepeatTimer *timer);
int RepeatDue(struct RepeatTimer *timer);
void ResetRepeatTimer(struct RepeatTimer *timer);
void TickRepeatTimer(struct RepeatTimer *timer);

int HasRepeated(struct RepeatTimer *timer);
void InitRepeatTimer(struct RepeatTimer *timer, int delay, int interval);

#endif
