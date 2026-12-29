#include "radio_service.h"

#define RADIO_VCOUNT (*(volatile u16 *)0x04000006)
#define WIFI_CLOCK_LOW (*(volatile u16 *)0x048080f8)
#define WIFI_CLOCK_HIGH (*(volatile u16 *)0x048080fa)
#define ADJUSTED_WIFI_TIME (*(volatile u16 *)0x0380fff0)

void CreateRadioScanline(struct ScanlineAlarm *alarm);
void RadioScanlineHook(void);
void QueueRadioTick(void);
void FinishParentScanline(void);
void UpdateScanlineAdjustedWifiTime(void);
static void ComputeRadioPhase(void);
static void AdjustRadioScanline(void);
static void StartChildScanline(void);
static void CorrectChildScanline(void);
static void FinishChildScanline(void);
static void StartParentScanline(void);

static inline u32 ReadRadioClock(void)
{
    u16 first = WIFI_CLOCK_LOW;
    u32 high = WIFI_CLOCK_HIGH;
    u16 low = WIFI_CLOCK_LOW;

    /* Recheck the high half on rollover. / 低位回绕时重读高位。 */
    if (first > low)
        high = WIFI_CLOCK_HIGH;
    high <<= 16;
    high |= low;
    return high;
}

void InitRadioScanlineAlarm(void)
{
    struct WirelessState *state = GetWirelessService()->state;
    CreateRadioScanline(&state->scanline);
}

void ScheduleRadioTransfer(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->role == 1) {
        ScheduleRadioLine(&state->scanline, 211);
    } else if (state->status->role == 2) {
        state->status->inSync = 0;
        ScheduleRadioLine(&state->scanline, 200);
        state->status->phaseDelta = 0;
    }
}

void OnRadioScanline(void *arg)
{
    switch ((u32)arg) {
    case 200:
        RadioScanlineHook();
        StartChildScanline();
        break;
    case 210:
        CorrectChildScanline();
        break;
    case 240:
        FinishChildScanline();
        break;
    case 211:
        RadioScanlineHook();
        StartParentScanline();
        break;
    case 260:
        FinishParentScanline();
        break;
    }
}

void UpdateScanlineAdjustedWifiTime(void)
{
    u16 line = RADIO_VCOUNT;
    u32 us = ReadRadioClock();
    ADJUSTED_WIFI_TIME = (us * 2 - line * 127) >> 7;
}

static void ComputeRadioPhase(void)
{
    u32 now;
    int i;
    struct WirelessState *state = GetWirelessService()->state;
    u32 target;
    u16 line;

    state->status->adjustedTime <<= 6;
    now = ReadRadioClock();
    line = RADIO_VCOUNT;
    target = (((now & 0x3fffc0) * 2 + (263 - line) * 127) >> 1) & 0x3fffc0;
    if (state->status->adjustedTime > target) {
        state->status->phaseDelta = 0;
        return;
    }
    /* Advance by whole frames to the next phase. / 逐帧推进到下一个同步点。 */
    for (i = 1; i < 30; i++) {
        if (state->status->adjustedTime > target) {
            state->status->phaseDelta = state->status->adjustedTime - target;
            if (state->status->phaseDelta > 0x4000)
                state->status->phaseDelta = 0;
            break;
        }
        state->status->adjustedTime += 16715;
    }
}

static void AdjustRadioScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;
    u32 delta = state->status->phaseDelta;

    if (delta > 140 && delta <= 300) {
        RADIO_VCOUNT = 210;
        state->status->phaseDelta -= 65;
    } else if (delta > 300 && delta <= 500) {
        RADIO_VCOUNT = 209;
        state->status->phaseDelta -= 130;
    } else if (delta > 500 && delta <= 1000) {
        RADIO_VCOUNT = 208;
        state->status->phaseDelta -= 195;
    } else if (delta > 1000 && delta <= 16800) {
        RADIO_VCOUNT = 202;
        state->status->phaseDelta -= 585;
    }
}

static void StartChildScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    state->status->adjustedTime = ADJUSTED_WIFI_TIME;
    if (state->status->previousTime != state->status->adjustedTime) {
        state->status->previousTime = state->status->adjustedTime;
        ComputeRadioPhase();
    }
    if (state->status->phaseDelta > 140) {
        ScheduleRadioLine(&state->scanline, 210);
    } else {
        state->status->inSync = 1;
        ScheduleRadioLine(&state->scanline, 240);
    }
}

static void CorrectChildScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->phaseDelta > 400)
        state->status->inSync = 0;
    AdjustRadioScanline();
    ScheduleRadioLine(&state->scanline, 240);
}

static void FinishChildScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->transferring == 1) {
        ScheduleRadioLine(&state->scanline, 200);
        QueueRadioTick();
    }
}

static void StartParentScanline(void)
{
    struct WirelessState *state = GetWirelessService()->state;

    if (state->status->syncFrames >= 60) {
        if (RADIO_VCOUNT == 211)
            RADIO_VCOUNT = 211;
        state->status->syncFrames = 0;
    } else {
        state->status->syncFrames++;
    }
    UpdateScanlineAdjustedWifiTime();
    ScheduleRadioLine(&state->scanline, 260);
}
