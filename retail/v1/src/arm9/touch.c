#include "hardware/math.h"
#include "types.h"
#include "touch.h"

struct TouchAxis {
    int origin, scale, inverse;
};

typedef void (*TouchCallback)(u16 command, int result, u8 index);

struct TouchAdjustment {
    struct TouchAxis x, y;
};

struct TouchState {
    TouchCallback callback;
    struct TouchSample sample;
    volatile u16 index;
    struct TouchSample *buffer;
    u16 count;
    u16 interval;
    struct TouchAdjustment adjustment;
    u16 calibrated;
    u16 mode;
    volatile u16 errors, pending;
};

enum { TOUCH_TAG = 6, SAMPLE = 0, START_AUTO, STOP_AUTO, AUTO_SAMPLE = 16 };
enum { SAMPLE_BIT = 1, FIFO_ERROR = 4 };
#define TOUCH_PACKET (3UL << 24)
#define DIV_BUSY 0x8000

u16 TouchInitialized;
struct TouchState Touch;

void InitPxi(void);
void Arm9SetPxiReceiveCallback(u32 tag, void (*callback)(u32, u32, int));
int IsPxiCallbackReady(u32 tag, u32 cpu);
int SendPxiWord(u32 tag, u32 data, int error);
u32 Arm9DisableIrqReturnPriorMask(void);
u32 Arm9RestoreIrqMask(u32 mask);
void HaltUntilReset(void);
static void WaitTouch(u16 bits);

static inline void ReadTouchSample(struct TouchSample *sample)
{
    union {
        u16 half[2];
        struct {
            u32 x : 12;
            u32 y : 12;
            u32 pressed : 1;
            u32 invalid : 2;
        } bits;
    } raw;

    /* The shared sample is only halfword aligned. / 共享采样区仅按半字对齐。 */
    raw.half[0] = *(volatile u16 *)0x027fffaa;
    raw.half[1] = *(volatile u16 *)0x027fffac;
    sample->x = raw.bits.x;
    sample->y = raw.bits.y;
    sample->pressed = (u8)raw.bits.pressed;
    sample->invalid = (u8)raw.bits.invalid;
}

static void ReceiveTouchReply(u32 tag, u32 data, int error)
{
    u16 word = data;
    u16 command = (word & 0x7f00) >> 8;
    int result;

    if (error) {
        Touch.errors |= 1UL << command;
        if (Touch.callback)
            Touch.callback(command, FIFO_ERROR, 0);
        return;
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (command == AUTO_SAMPLE) {
        if (++Touch.index >= Touch.count)
            Touch.index = 0;
        ReadTouchSample(&Touch.buffer[Touch.index]);
        if (Touch.callback)
            Touch.callback(command, 0, Touch.index);
        return;
    }
#endif

    if (!(data & 0x01000000))
        return;
    do {
        switch ((u8)word) {
        case 0:
        #if FW_REGION == INTL && FW_INTL_VERSION < 3
            switch (command) {
            case SAMPLE:
                ReadTouchSample(&Touch.sample);
                Touch.mode = 0;
                break;
            case START_AUTO:
                Touch.mode = 2;
                break;
            case STOP_AUTO:
                Touch.mode = 0;
                break;
            }
        #elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
            if (command == SAMPLE)
                ReadTouchSample(&Touch.sample);
            Touch.mode = 0;
        #endif
            Touch.pending &= ~(1UL << command);
            if (Touch.callback)
                Touch.callback(command, 0, 0);
            return;
        case 4:
            result = 3;
            break;
        case 2:
            result = 1;
            break;
        case 3:
            result = 2;
            break;
        default:
            /* Unknown replies stop the system. / 未知回复转入停机处理。 */
            continue;
        }
        Touch.errors |= 1UL << command;
        Touch.pending &= ~(1UL << command);
        if (Touch.callback)
            Touch.callback(command, result & 0xff, 0);
        return;
    } while (0);
    HaltUntilReset();
}

void InitTouch(void)
{
    if (TouchInitialized)
        return;
    TouchInitialized = 1;
    InitPxi();
    Touch.index = 0;
    /* The sample notification is optional. PXI replies still update the state.
     * 采样通知可为空，PXI 应答仍会更新触摸状态。 */
    Touch.callback = 0;
    Touch.buffer = 0;
    Touch.mode = 0;
    Touch.calibrated = 0;
    Touch.pending = 0;
    Touch.errors = 0;
    while (!IsPxiCallbackReady(TOUCH_TAG, 1)) {}
    Arm9SetPxiReceiveCallback(TOUCH_TAG, ReceiveTouchReply);
}

static inline void StartDivision(int numerator, int denominator)
{
    REG_DIVCNT = 0;
    REG_DIV_NUMER_L = numerator;
    REG_DIV_DENOM = (u32)denominator;
}

static inline int FinishDivision(void)
{
    while (REG_DIVCNT & DIV_BUSY) {}
    return REG_DIV_RESULT_L;
}

void SetTouchCalibration(const struct TouchCalibration *cal)
{
    u32 mask;

#if FW_REGION == IQUE || FW_REGION == KOR || defined(NTR)
    if (!cal) {
        Touch.calibrated = 0;
        return;
    }
#endif

    mask = Arm9DisableIrqReturnPriorMask();
    StartDivision(1 << 28, cal->xScale);
    Touch.adjustment.x.origin = cal->x0;
    Touch.adjustment.x.scale = cal->xScale;
    Touch.adjustment.x.inverse = FinishDivision();
    StartDivision(1 << 28, cal->yScale);
    Touch.adjustment.y.origin = cal->y0;
    Touch.adjustment.y.scale = cal->yScale;
    Touch.adjustment.y.inverse = FinishDivision();
    Arm9RestoreIrqMask(mask);
    Touch.calibrated = 1;
}

static inline int SendTouchRequest(void)
{
    if (SendPxiWord(TOUCH_TAG, TOUCH_PACKET, 0) < 0)
        return 0;
    return 1;
}

void RequestTouchSample(void)
{
    u32 mask = Arm9DisableIrqReturnPriorMask();

    if (!SendTouchRequest()) {
        Arm9RestoreIrqMask(mask);
        Touch.errors |= SAMPLE_BIT;
        if (Touch.callback)
            Touch.callback(SAMPLE, FIFO_ERROR, 0);
    } else {
        Touch.pending |= SAMPLE_BIT;
        Touch.errors &= ~SAMPLE_BIT;
        Arm9RestoreIrqMask(mask);
    }
}

int GetTouchSample(struct TouchSample *out)
{
    WaitTouch(SAMPLE_BIT);
    if (Touch.errors & SAMPLE_BIT)
        return 1;
    *out = Touch.sample;
    return 0;
}

int ComputeTouchCalibration(struct TouchCalibration *out,
                            u16 x1, u16 y1, u16 px1, u16 py1,
                            u16 x2, u16 y2, u16 px2, u16 py2)
{
    int scale, origin;
    int dy, dpy;
    u32 mask;

    if (x1 >= 4096 || y1 >= 4096 || x2 >= 4096 || y2 >= 4096)
        return 1;
    if (px1 >= 256 || px2 >= 256 || py1 >= 192 || py2 >= 192)
        return 1;
    if (px1 == px2 || py1 == py2 || x1 == x2 || y1 == y2)
        return 1;

    mask = Arm9DisableIrqReturnPriorMask();
    /* Start the second division while checking the first axis. / 校验 X 轴时让除法器并行计算 Y 轴。 */
    StartDivision((x1 - x2) * 256, px1 - px2);
    dy = y1 - y2;
    dpy = py1 - py2;
    scale = FinishDivision();
    StartDivision(dy * 256, dpy);
    if (scale >= 32768 || scale < -32768) {
        Arm9RestoreIrqMask(mask);
        return 1;
    }
    out->xScale = scale;
    /* The firmware narrows the offset before testing its range. / 固件先截成有符号 16 位，再检查范围。 */
    origin = (s16)(((x1 + x2) * 256 - out->xScale * (px1 + px2)) >> 7);
    if (origin >= 32768 || origin < -32768) {
        Arm9RestoreIrqMask(mask);
        return 1;
    }
    out->x0 = origin;

    scale = FinishDivision();
    Arm9RestoreIrqMask(mask);
    if (scale >= 32768 || scale < -32768)
        return 1;
    out->yScale = scale;
    origin = (s16)(((y1 + y2) * 256 - out->yScale * (py1 + py2)) >> 7);
    if (origin >= 32768 || origin < -32768)
        return 1;
    out->y0 = origin;
    return 0;
}

void CalibrateTouch(struct TouchSample *out, const struct TouchSample *raw)
{
    if (!Touch.calibrated) {
        *out = *raw;
        return;
    }
    out->pressed = raw->pressed;
    out->invalid = raw->invalid;
    if (!raw->pressed) {
        out->x = 0;
        out->y = 0;
        return;
    }
    struct TouchAdjustment *cal = &Touch.adjustment;
    /* The origin uses quarter ADC units. / 原点以四分之一 ADC 单位表示。 */
    out->x = (cal->x.inverse * ((s64)(raw->x * 4) - cal->x.origin)) >> 22;
    if ((s16)out->x < 0)
        out->x = 0;
    else if ((s16)out->x > 255)
        out->x = 255;
    out->y = (cal->y.inverse * ((s64)(raw->y * 4) - cal->y.origin)) >> 22;
    if ((s16)out->y < 0)
        out->y = 0;
    else if ((s16)out->y > 191)
        out->y = 191;
}

static void WaitTouch(u16 bits)
{
    while (Touch.pending & bits) {}
}
