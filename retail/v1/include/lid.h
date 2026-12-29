#ifndef LID_H
#define LID_H

typedef void (*LidCallback)(void);

void InitLidAndSleepState(void);
void UpdateLidAndSleepState(void);
void SetBeforeSleepCallback(LidCallback callback);
void SetAfterSleepCallback(LidCallback callback);
void SetLidOpenedCallback(LidCallback callback);

#endif
