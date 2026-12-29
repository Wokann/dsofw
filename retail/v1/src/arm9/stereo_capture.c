#include "nitro/mi.h"
#include "arm9/cache.h"
#include "stereo_capture.h"
#include "sound_fade.h"
#include "sound_resources.h"
#include "message_queue.h"

enum { PCM_8BIT = 0, PCM_16BIT = 1, SOUND_CLOCK = 0xffb0ff };
enum { EFFECT_MODE = 1, CAPTURE_ONLY = 2 };
enum { OUTPUT_CHANNELS = (1 << 1) | (1 << 3), CAPTURE_UNITS = 3, QUEUE_SIZE = 8 };

struct Capture {
    int active, mode, format;
    void *left, *right;
    int bytes, current;
    u32 reserved, channels, captures;
    int alarm, blocks;
    BufferCallback callback;
    void *arg;
    struct SoundFade fade;
    int stopping, volume;
};

struct CaptureMessage {
    struct Capture *capture;
    int size, offset;
    void *left, *right;
};

static int DeferCapture;
static int MessageIndex;
static struct MessageQueue CaptureQueue;
static struct Capture Processor;
static struct CaptureMessage Messages[QUEUE_SIZE];

void CleanAndInvalidateDataCacheRange(const void *addr, u32 size);
u32 GetRequestTag(void);
int SubmitRequests(int wait);
void WaitForRequest(u32 tag);
void QueueStartTimers(u32 channels, u32 capture, u32 alarms, u32 flags);
void QueueStopTimers(u32 channels, u32 capture, u32 alarms, u32 flags);
void QueueChannelVolume(u32 channels, u32 volume, u32 shift);
void QueueSoundOutput(u32 left, u32 right, u32 channel1, u32 channel3);
void QueuePcmChannel(u32 channel, u32 format, u32 source, u32 repeat,
                     u32 loopStart, u32 length, u32 volume, u32 shift,
                     u32 timer, u32 pan);
void QueueSoundCapture(u32 unit, u32 format, u32 dst, u32 length,
                       u32 repeat, u32 input, u32 output);
void QueueSoundAlarm(u32 index, u32 delay, u32 period, void (*handler)(void *), void *arg);

static void DispatchCaptureBlock(void *arg);
static void StopCapture(void);
static int StartCapture(int mode, void *left, void *right, int bytes,
                        u32 format, u32 input, u32 output, u32 repeat,
                        int rate, u32 volume, int panLeft, int panRight,
                        int blocks, BufferCallback callback, void *arg);

void InitSoundCapture(void)
{
    DeferCapture = 0;
    Processor.active = 0;
}

void UpdateSoundCapture(void)
{
    struct Capture *capture = &Processor;

    if (capture->active && !capture->mode) {
        struct SoundFade *fade = &capture->fade;
        int volume;

        AdvanceSoundFade(fade);
        if (capture->stopping && SoundFadeFinished(fade)) {
            StopCapture();
            return;
        }
        volume = GetSoundFadeValue(fade) >> 8;
        if (volume != capture->volume) {
            QueueChannelVolume(capture->channels, volume, 0);
            capture->volume = volume;
        }
    }
}

int StartEffectCapture(void *buffer, u32 size, int format, int rate, int blocks,
                       BufferCallback callback, void *arg)
{
    StopEffectCapture();
    if (Processor.active)
        return 0;
    {
        volatile u32 zero = 0;

        MIi_CpuClear32(zero, buffer, size);
    }
    CleanAndInvalidateDataCacheRange(buffer, size);
    return StartCapture(EFFECT_MODE, buffer, (u8 *)buffer + size / 2, size / 2,
                        format, 0, 0, 1, rate, 127, 0, 127, blocks, callback, arg);
}

void StopEffectCapture(void)
{
    if (Processor.active && Processor.mode == EFFECT_MODE)
        StopCapture();
}

static int StartCapture(int mode, void *left, void *right, int bytes,
                        u32 format, u32 input, u32 output, u32 repeat,
                        int rate, u32 volume, int panLeft, int panRight,
                        int blocks, BufferCallback callback, void *arg)
{
    int captureFormat, pcmFormat;
    u32 channels = 0;
    int timer, period, delay;
    int alarm = -1;
    struct Capture *capture = &Processor;
    int eightBit;

    CleanAndInvalidateDataCacheRange(left, bytes);
    CleanAndInvalidateDataCacheRange(right, bytes);
    eightBit = format == 1;
    timer = (int)SOUND_CLOCK / rate;
    if (callback) {
        int samples = bytes;
        int ticks;

        if (!eightBit)
            samples >>= 1;
        /* The alarm counts in units of 32 sound timer ticks.
         * 硬件闹钟每 32 个声音时钟计一次，分块回调需按此取整。 */
        timer += 16;
        timer &= ~31;
        ticks = timer >> 5;
        period = ticks * (samples / blocks);
        delay = 32;
        if (!eightBit)
            delay >>= 1;
        delay *= ticks;
    }
    /* Playback and capture use opposite format bits.
     * 播放通道与采集单元的采样格式位含义相反。 */
    switch (eightBit) {
    default:
        pcmFormat = PCM_8BIT;
        break;
    case 0:
        pcmFormat = PCM_16BIT;
        break;
    }
    captureFormat = eightBit ? 1 : 0;
    if (mode != CAPTURE_ONLY)
        channels = OUTPUT_CHANNELS;
    if (callback) {
        alarm = ReserveSoundAlarm();
        if (alarm < 0)
            return 0;
    }
    /* Undo earlier reservations if either capture or channel allocation fails.
     * 采集单元或播放通道分配失败时，归还先前占用的资源。 */
    if (!ReserveSoundCaptures(CAPTURE_UNITS)) {
        if (alarm >= 0)
            FreeSoundAlarm(alarm);
        return 0;
    }
    if (!ReserveSoundChannels(OUTPUT_CHANNELS)) {
        if (alarm >= 0)
            FreeSoundAlarm(alarm);
        FreeSoundCaptures(CAPTURE_UNITS);
        return 0;
    }
    QueuePcmChannel(1, pcmFormat, (u32)left, repeat ? 1 : 2, 0, (u32)bytes >> 2, volume, 0, timer, panLeft);
    QueueSoundCapture(0, captureFormat, (u32)left, (u32)bytes >> 2, repeat, input, output);
    QueuePcmChannel(3, pcmFormat, (u32)right, repeat ? 1 : 2, 0, (u32)bytes >> 2, volume, 0, timer, panRight);
    QueueSoundCapture(1, captureFormat, (u32)right, (u32)bytes >> 2, repeat, input, output);
    if (alarm >= 0)
        QueueSoundAlarm(alarm, period + delay, period, DispatchCaptureBlock, capture);
    if (mode == EFFECT_MODE)
        QueueSoundOutput(3, 3, 1, 1);
    QueueStartTimers(channels, CAPTURE_UNITS, alarm >= 0 ? 1UL << alarm : 0, 0);
    capture->active = 1;
    capture->mode = mode;
    capture->reserved = OUTPUT_CHANNELS;
    capture->channels = channels;
    capture->captures = CAPTURE_UNITS;
    capture->alarm = alarm;
    capture->format = format;
    capture->left = left;
    capture->right = right;
    capture->bytes = bytes;
    capture->current = 0;
    capture->blocks = blocks;
    capture->callback = callback;
    capture->arg = arg;
    capture->volume = volume;
    InitSoundFade(&capture->fade);
    SetSoundFade(&capture->fade, volume << 8, 1);
    capture->stopping = 0;
    return 1;
}

static void StopCapture(void)
{
    struct Capture *capture = &Processor;
    int alarm = capture->alarm >= 0;

    QueueStopTimers(capture->channels, capture->captures, alarm ? 1UL << capture->alarm : 0, 0);
    if (alarm) {
        u32 tag = GetRequestTag();

        SubmitRequests(1);
        WaitForRequest(tag);
        while (ReceiveMessage(&CaptureQueue, 0, 0))
            ;
    }
    if (capture->captures)
        FreeSoundCaptures(capture->captures);
    if (capture->reserved)
        FreeSoundChannels(capture->reserved);
    if (alarm)
        FreeSoundAlarm(capture->alarm);
    if (capture->mode == EFFECT_MODE)
        QueueSoundOutput(0, 0, 0, 0);
    capture->active = 0;
}

void PauseSoundCapture(void)
{
    struct Capture *capture = &Processor;

    if (capture->active) {
        u32 tag;

        QueueStopTimers(capture->channels, capture->captures,
                        capture->alarm >= 0 ? 1UL << capture->alarm : 0, 0);
        tag = GetRequestTag();
        SubmitRequests(1);
        WaitForRequest(tag);
    }
}

void ResumeSoundCapture(void)
{
    struct Capture *capture = &Processor;

    if (capture->active) {
        capture->current = 0;
        {
            volatile u32 zero = 0;

            MIi_CpuClear32(zero, capture->left, capture->bytes);
        }
        {
            volatile u32 zero = 0;

            MIi_CpuClear32(zero, capture->right, capture->bytes);
        }
        CleanAndInvalidateDataCacheRange(capture->left, capture->bytes);
        CleanAndInvalidateDataCacheRange(capture->right, capture->bytes);
        QueueStartTimers(capture->channels, capture->captures,
                         capture->alarm >= 0 ? 1UL << capture->alarm : 0, 0);
    }
}

static void DispatchCaptureBlock(void *arg)
{
    struct Capture *capture = arg;
    int bytes = capture->bytes / capture->blocks;
    int offset = bytes * capture->current;
    void *left = (u8 *)capture->left + offset;
    void *right = (u8 *)capture->right + offset;

    InvalidateDataCacheRange(left, bytes);
    InvalidateDataCacheRange(right, bytes);
    if (DeferCapture) {
        struct CaptureMessage *message = &Messages[MessageIndex];

        message->capture = capture;
        message->size = bytes;
        message->offset = offset;
        message->left = left;
        message->right = right;
        SendMessage(&CaptureQueue, message, 0);
        if (++MessageIndex >= QUEUE_SIZE)
            MessageIndex = 0;
    } else {
        capture->callback(left, right, bytes, capture->format, capture->arg);
    }
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    if (++capture->current >= capture->blocks)
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    capture->current = ((volatile struct Capture *)capture)->current + 1;
    if (capture->current >= capture->blocks)
#endif
        capture->current = 0;
}
