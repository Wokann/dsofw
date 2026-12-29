#ifndef STEREO_CAPTURE_H
#define STEREO_CAPTURE_H

typedef void (*BufferCallback)(short *left, short *right, unsigned long bytes, int format, void *arg);

void StopEffectCapture(void);
int StartEffectCapture(void *buffer, unsigned long size, int format, int rate, int blocks,
                       BufferCallback callback, void *arg);
void ResumeSoundCapture(void);
void PauseSoundCapture(void);
void UpdateSoundCapture(void);
void InitSoundCapture(void);

#endif
