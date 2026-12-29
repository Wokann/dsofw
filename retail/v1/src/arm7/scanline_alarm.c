#include "scanline_alarm.h"
#include "arm7_irq.h"

#define DISPLAY_STATUS (*(volatile u16 *)0x04000004)
#define SCANLINE (*(volatile u16 *)0x04000006)
#define IRQ_FLAGS (*(volatile u32 *)0x0380fff8)
enum { SCANLINE_IRQ = 4, SCANLINE_ENABLE = 0x20, FRAME_LINES = 263 };

struct ScanlineQueue {
    struct ScanlineAlarm *head, *tail;
};

struct ScanlineQueue ScanlineQueue;
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    static u32 ScanlineFrame;
    static u32 LastScanline;
#endif
static u16 ScanlineReady;

static inline void EnableScanlineIrq(int line)
{
    /* DISPSTAT maps line bit 8 to bit 7. / 扫描线第 8 位存入 DISPSTAT 的第 7 位。 */
    DISPLAY_STATUS = ((line & 0x100) >> 1) | ((DISPLAY_STATUS & 0x3f) | ((line & 0xff) << 8));
    DISPLAY_STATUS |= SCANLINE_ENABLE;
    Arm7EnableIrqMask(SCANLINE_IRQ);
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
void ScanlineInterrupt(void);

int WrapScanline(int line)
{
    while (line < 0)
        line += FRAME_LINES;
    while (line >= FRAME_LINES)
        line -= FRAME_LINES;
    return line;
}

void ScheduleScanline(struct ScanlineAlarm *alarm)
{
    int now = (short)SCANLINE;

    WrapScanline(alarm->line - now);
    Arm7SetIrqHandlers(SCANLINE_IRQ, ScanlineInterrupt);
    EnableScanlineIrq(alarm->line);
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void ScheduleScanline(struct ScanlineAlarm *alarm);
void DispatchScanlineAlarms(void);
u32 Arm7ClearIrqFlags(u32 bits);
#endif

void Arm7InitScanlineAlarms(void)
{
    if (ScanlineReady)
        return;
    ScanlineReady = 1;
    ScanlineQueue.head = 0;
    ScanlineQueue.tail = 0;
    Arm7DisableIrqMask(SCANLINE_IRQ);
#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    ScanlineFrame = 0;
    LastScanline = 0;
#endif
}

int Arm7ScanlineAlarmsReady(void)
{
    return ScanlineReady;
}

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
void AppendAlarm(struct ScanlineAlarm *alarm);
void RemoveScanlineAlarm(struct ScanlineAlarm *alarm);
u32 UpdateScanlineFrame(u32 line);
int CheckScanlineTime(struct ScanlineAlarm *alarm, u32 frame, int line);

void InsertScanlineAlarm(struct ScanlineAlarm *alarm)
{
    struct ScanlineAlarm *next;

    /* Equal times keep their insertion order. / 同一帧同一行按插入顺序执行。 */
    for (next = ScanlineQueue.head; next; next = next->next) {
        if (next->frame >= alarm->frame &&
            (next->frame != alarm->frame || next->line > alarm->line)) {
            struct ScanlineAlarm *prev = next->prev;
            alarm->prev = prev;
            alarm->next = next;
            next->prev = alarm;
            if (prev)
                prev->next = alarm;
            else {
                ScanlineQueue.head = alarm;
                ScheduleScanline(alarm);
            }
            return;
        }
    }
    AppendAlarm(alarm);
}

void AppendAlarm(struct ScanlineAlarm *alarm)
{
    struct ScanlineAlarm *tail = ScanlineQueue.tail;
    alarm->prev = tail;
    alarm->next = 0;
    ScanlineQueue.tail = alarm;
    if (tail)
        tail->next = alarm;
    else {
        ScanlineQueue.head = alarm;
        ScheduleScanline(alarm);
    }
}

void RemoveScanlineAlarm(struct ScanlineAlarm *alarm)
{
    struct ScanlineAlarm *prev, *next;

    if (!alarm)
        return;
    prev = alarm->prev;
    next = alarm->next;
    if (next)
        next->prev = prev;
    else
        ScanlineQueue.tail = prev;
    if (prev)
        prev->next = next;
    else
        ScanlineQueue.head = next;
}

#endif

void Arm7CreateScanlineAlarm(struct ScanlineAlarm *alarm)
{
    alarm->handler = 0;
    alarm->tag = 0;
    alarm->fired = 0;
}

#if FW_REGION == INTL && FW_INTL_VERSION < 3
static inline void AppendAlarm(struct ScanlineAlarm *alarm)
{
    struct ScanlineAlarm *tail;

    alarm->next = 0;
    tail = ScanlineQueue.tail;
    ScanlineQueue.tail = alarm;
    alarm->prev = tail;
    if (tail) {
        tail->next = alarm;
    } else {
        ScanlineQueue.tail = alarm;
        ScanlineQueue.head = alarm;
        ScheduleScanline(alarm);
    }
}

static inline unsigned Earlier(struct ScanlineAlarm *a, struct ScanlineAlarm *b, int now)
{
    int first = WrapScanline(a->line - now);
    int second = WrapScanline(b->line - now);
    if (first < second)
        return 1;
    return 0;
}

void InsertScanlineAlarm(struct ScanlineAlarm *alarm)
{
    int now = SCANLINE;
    struct ScanlineAlarm *next;

    for (next = ScanlineQueue.head; next; next = next->next) {
        if (Earlier(alarm, next, now)) {
            alarm->prev = next->prev;
            next->prev = alarm;
            alarm->next = next;
            if (alarm->prev) {
                alarm->prev->next = alarm;
            } else {
                ScanlineQueue.head = alarm;
                ScheduleScanline(alarm);
            }
            return;
        }
    }
    AppendAlarm(alarm);
}

void RequeueScanlineAlarm(struct ScanlineAlarm *alarm)
{
    AppendAlarm(alarm);
}

void Arm7SetScanlineAlarm(struct ScanlineAlarm *alarm, int line,
                          ScanlineHandler handler, void *arg)
{
    u32 mask;

    if (!alarm || alarm->handler)
        Arm7HaltUntilReset();
    mask = Arm7DisableIrq();
    alarm->periodic = 0;
    alarm->line = line;
    alarm->delay = 10;
    alarm->handler = handler;
    alarm->arg = arg;
    InsertScanlineAlarm(alarm);
    Arm7RestoreIrq(mask);
}

void Arm7SetPeriodicScanlineAlarm(struct ScanlineAlarm *alarm, int line, int delay,
                                 ScanlineHandler handler, void *arg)
{
    u32 mask;

    if (!alarm || alarm->handler)
        Arm7HaltUntilReset();
    mask = Arm7DisableIrq();
    alarm->periodic = 1;
    alarm->line = line;
    alarm->delay = delay;
    alarm->handler = handler;
    alarm->arg = arg;
    InsertScanlineAlarm(alarm);
    Arm7RestoreIrq(mask);
}

void CancelScanlineAlarm(struct ScanlineAlarm *alarm)
{
    u32 mask = Arm7DisableIrq();
    struct ScanlineAlarm *next;

    if (!alarm->handler) {
        Arm7RestoreIrq(mask);
        return;
    }
    next = alarm->next;
    if (!next)
        ScanlineQueue.tail = alarm->prev;
    else
        next->prev = alarm->prev;

    if (alarm->prev)
        alarm->prev->next = next;
    else {
        ScanlineQueue.head = next;
        if (next)
            ScheduleScanline(next);
    }
    alarm->handler = 0;
    Arm7RestoreIrq(mask);
}

void DispatchScanlineAlarms(void)
{
    struct ScanlineAlarm *alarm, *next;
    int now, delta;

    Arm7DisableIrqMask(SCANLINE_IRQ);
    DISPLAY_STATUS &= ~SCANLINE_ENABLE;
    IRQ_FLAGS |= SCANLINE_IRQ;
    now = (short)SCANLINE;
    alarm = ScanlineQueue.head;
    if (!alarm)
        return;

    delta = WrapScanline(now - alarm->line);
    if (delta > 0 && delta < FRAME_LINES - 10) {
        ScheduleScanline(alarm);
        return;
    }
    for (;;) {
        ScanlineHandler handler;

        next = alarm->next;
        ScanlineQueue.head = next;
        if (!next)
            ScanlineQueue.tail = 0;
        else
            next->prev = 0;
        handler = alarm->handler;
        alarm->handler = 0;
        if (handler)
            handler(alarm->arg);
        /* Do not fire a requeued alarm twice in this IRQ. / 本次中断内跳过已触发的周期项。 */
        alarm->fired = 1;
        if (alarm->periodic) {
            alarm->handler = handler;
            RequeueScanlineAlarm(alarm);
        }
        next = ScanlineQueue.head;
        if (!next || next->fired)
            break;
        now = SCANLINE;
        delta = WrapScanline(now - next->line);
        next = ScanlineQueue.head;
        if (delta >= next->delay)
            break;
        if (WrapScanline(next->line - alarm->line) > next->delay)
            break;
        alarm = next;
    }

    if (next)
        ScheduleScanline(next);
    for (alarm = ScanlineQueue.head; alarm; alarm = alarm->next)
        alarm->fired = 0;
}

void Arm7SetScanlineTag(struct ScanlineAlarm *alarm, u32 tag)
{
    alarm->tag = tag;
}

void Arm7CancelScanlineTag(u32 tag)
{
    struct ScanlineAlarm *alarm, *next;
    u32 mask;

    if (!tag)
        return;
    mask = Arm7DisableIrq();
    alarm = ScanlineQueue.head;
    next = alarm ? alarm->next : 0;
    while (alarm) {
        if (alarm->tag == tag)
            CancelScanlineAlarm(alarm);
        alarm = next;
        next = alarm ? alarm->next : 0;
    }
    Arm7RestoreIrq(mask);
}
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
static inline void SetFrameAlarm(struct ScanlineAlarm *alarm, int line, int delay,
                                 ScanlineHandler handler, void *arg, int periodic)
{
    u32 mask = Arm7DisableIrq();
    int now;
    u32 frame;

    if (!alarm || alarm->handler)
        Arm7HaltUntilReset();
    now = SCANLINE;
    frame = UpdateScanlineFrame(now);
    alarm->periodic = periodic;
    alarm->line = line;
    alarm->frame = line > now ? frame : frame + 1;
    alarm->delay = delay;
    alarm->handler = handler;
    alarm->arg = arg;
    alarm->cancelled = 0;
    InsertScanlineAlarm(alarm);
    Arm7RestoreIrq(mask);
}

void Arm7SetScanlineAlarm(struct ScanlineAlarm *alarm, int line, int delay,
                          ScanlineHandler handler, void *arg)
{
    SetFrameAlarm(alarm, line, delay, handler, arg, 0);
}

void Arm7SetPeriodicScanlineAlarm(struct ScanlineAlarm *alarm, int line, int delay,
                                 ScanlineHandler handler, void *arg)
{
    SetFrameAlarm(alarm, line, delay, handler, arg, 1);
}

void ScheduleScanline(struct ScanlineAlarm *alarm)
{
    Arm7SetIrqHandlers(SCANLINE_IRQ, DispatchScanlineAlarms);
    EnableScanlineIrq(alarm->line);
}

void Arm7SetScanlineTag(struct ScanlineAlarm *alarm, u32 tag)
{
    if (!tag)
        Arm7HaltUntilReset();
    if (alarm)
        alarm->tag = tag;
}

void CancelScanlineAlarm(struct ScanlineAlarm *alarm)
{
    u32 mask = Arm7DisableIrq();
    alarm->cancelled = 1;
    if (!alarm->handler) {
        Arm7RestoreIrq(mask);
        return;
    }
    RemoveScanlineAlarm(alarm);
    alarm->handler = 0;
    Arm7RestoreIrq(mask);
}

void Arm7CancelScanlineTag(u32 tag)
{
    struct ScanlineAlarm *alarm, *next;
    u32 mask = Arm7DisableIrq();

    if (!tag)
        Arm7HaltUntilReset();
    alarm = ScanlineQueue.head;
    next = alarm ? alarm->next : 0;
    while (alarm) {
        if (alarm->tag == tag)
            CancelScanlineAlarm(alarm);
        alarm = next;
        next = alarm ? alarm->next : 0;
    }
    Arm7RestoreIrq(mask);
}

enum { SCANLINE_EARLY, SCANLINE_DUE, SCANLINE_LATE };

void DispatchScanlineAlarms(void)
{
    struct ScanlineAlarm *alarm;
    int status, now;
    u32 frame;
    ScanlineHandler handler;

    Arm7DisableIrqMask(SCANLINE_IRQ);
    DISPLAY_STATUS &= ~SCANLINE_ENABLE;
    IRQ_FLAGS |= SCANLINE_IRQ;
    status = DISPLAY_STATUS;
    UpdateScanlineFrame((((status >> 8) & 255) | ((status << 1) & 256)) - 1);
    while ((alarm = ScanlineQueue.head) != 0) {
        now = SCANLINE;
        frame = UpdateScanlineFrame(now);
        switch (CheckScanlineTime(alarm, frame, now)) {
        case SCANLINE_EARLY:
            ScheduleScanline(alarm);
            now = SCANLINE;
            if (alarm->line != now || alarm->frame != frame)
                return;
            Arm7DisableIrqMask(SCANLINE_IRQ);
            DISPLAY_STATUS &= ~SCANLINE_ENABLE;
            Arm7ClearIrqFlags(SCANLINE_IRQ);
            /* The target line arrived while arming the IRQ. / 设置中断时已到达目标行。 */
        case SCANLINE_DUE:
            handler = alarm->handler;
            RemoveScanlineAlarm(alarm);
            alarm->handler = 0;
            if (handler)
                handler(alarm->arg);
            if (alarm->periodic && !alarm->cancelled) {
                alarm->handler = handler;
                alarm->frame = ScanlineFrame + 1;
                AppendAlarm(alarm);
            }
            break;
        case SCANLINE_LATE:
            RemoveScanlineAlarm(alarm);
            AppendAlarm(alarm);
            alarm->frame = ScanlineFrame + 1;
            break;
        }
    }
}

int CheckScanlineTime(struct ScanlineAlarm *alarm, u32 frame, int line)
{
    int frames = frame - alarm->frame;
    int lines = line - alarm->line;
    if (frames < 0 || (frames == 0 && lines < 0))
        return SCANLINE_EARLY;
    if (lines < 0)
        lines += FRAME_LINES;
    return lines <= alarm->delay ? SCANLINE_DUE : SCANLINE_LATE;
}

u32 UpdateScanlineFrame(u32 line)
{
    u32 mask = Arm7DisableIrq();
    if (line < LastScanline)
        ScanlineFrame++;
    LastScanline = line;
    Arm7RestoreIrq(mask);
    return ScanlineFrame;
}
#endif
