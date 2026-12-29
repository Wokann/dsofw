#include "nitro/mi.h"
#include "types.h"
#include "stereo_capture.h"

struct StereoEffect {
    int mode;
    BufferCallback worker;
    void *arg;
    int delay[48]; /* Stereo widening uses only the first two. / 仅前两项用于立体声扩展。 */
};

struct StereoEffect DualBufferCallbackContext;

void QueuePanAttenuation(u32 level);
void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);

void RunDualBufferCallback(s16 *left, s16 *right, u32 bytes, int format, void *arg);

int StartDualBufferProcessor(void *buffer, u32 size, int mode)
{
    volatile u16 zero = 0;
    MIi_CpuClear16(zero, DualBufferCallbackContext.delay, sizeof(DualBufferCallbackContext.delay));
    DualBufferCallbackContext.mode = mode;
    if (mode == 1)
        QueuePanAttenuation(0x3000);
    return StartEffectCapture(buffer, size, 0, 32000, 2, RunDualBufferCallback,
                                        &DualBufferCallbackContext);
}

void StopStereoEffect(void)
{
    if (DualBufferCallbackContext.mode == 1)
        QueuePanAttenuation(0);
    StopEffectCapture();
}

static void WidenStereo(s16 *left, s16 *right, u32 bytes, struct StereoEffect *effect);

void RunDualBufferCallback(s16 *left, s16 *right, u32 bytes, int format, void *arg)
{
    struct StereoEffect *effect = arg;
    if (effect->worker)
        effect->worker(left, right, bytes, format, effect->arg);
    switch (effect->mode) {
    case 0:
        break;
    case 1:
        WidenStereo(left, right, bytes, effect);
        break;
    }
}

static inline int ClampSample(int s)
{
    return s < -32768 ? -32768 : s < 32768 ? s : 32767;
}

static void WidenStereo(s16 *left, s16 *right, u32 bytes, struct StereoEffect *effect)
{
    int count = bytes / sizeof(s16);
    int i;
    s16 tail[2];

    for (i = 0; i < 2; i++)
        tail[i] = ClampSample(left[i + count - 2] - right[i + count - 2]);

    /* Work backwards so the inputs two samples behind are still intact.
     * 逆序处理，避免改写两个采样点之前的原始声道差值。 */
    for (i = count - 1; i >= 2; i--) {
        int diff = left[i - 2] - right[i - 2];
        if (diff >= 0) {
            left[i] = diff + left[i] < 32768 ? (s16)(diff + left[i]) : 32767;
            right[i] = right[i] - diff >= -32768 ? (s16)(right[i] - diff) : -32768;
        } else {
            left[i] = diff + left[i] >= -32768 ? (s16)(diff + left[i]) : -32768;
            right[i] = right[i] - diff < 32768 ? (s16)(right[i] - diff) : 32767;
        }
    }

    for (i = 1; i >= 0; i--) {
        left[i] = ClampSample(left[i] + effect->delay[i]);
        right[i] = ClampSample(right[i] - effect->delay[i]);
    }
    for (i = 0; i < 2; i++)
        effect->delay[i] = tail[i];

    CleanAndInvalidateDataCacheRange(left, bytes);
    CleanAndInvalidateDataCacheRange(right, bytes);
}
