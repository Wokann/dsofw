#include "nitro/mi.h"
#include "types.h"
#include "layout.h"
#include "input.h"
#include "touch.h"

enum { REPEAT_DELAY = 30, REPEAT_PERIOD = 10 };
enum { TOUCH_IDLE, TOUCH_DOWN, TOUCH_HELD, TOUCH_UP };

struct InputState {
    u32 keyFrames;
    u16 pressed, held, released, repeatMask;
    struct TouchSample sample;
    u16 x, y;
    u32 touchFrames;
    int phase;
    u16 touching;
    int touchEnabled;
} Input;

void ResetTouchButtons(struct TouchButtons *buttons)
{
    buttons->first = -1;
    buttons->current = -1;
    buttons->state = BUTTON_NONE;
}

void UpdateTouchButtons(struct TouchButtons *buttons, const void *layout)
{
    int x = GetTouchX();
    int y = GetTouchY();

    if (GetTouchState() == TOUCH_DOWN) {
        buttons->first = buttons->current = HitTestButtons(layout, x, y);
        buttons->state = buttons->first != -1 ? BUTTON_DOWN : BUTTON_NONE;
    } else if (buttons->first != -1 && GetTouchState() == TOUCH_HELD) {
        buttons->current = HitTestButtons(layout, x, y);
        buttons->state = buttons->first == buttons->current ? BUTTON_HELD : BUTTON_OUTSIDE;
    } else if (buttons->first != -1 && GetTouchState() == TOUCH_UP) {
        buttons->current = HitTestButtons(layout, x, y);
        buttons->state = buttons->first == buttons->current ? BUTTON_UP : BUTTON_OUTSIDE;
    } else {
        ResetTouchButtons(buttons);
    }
}

int CheckButtonRelease(struct TouchButtons *buttons, int index)
{
    return buttons->state == BUTTON_UP && buttons->current == index;
}

int CheckButtonPress(struct TouchButtons *buttons, int index)
{
    return buttons->state == BUTTON_DOWN && buttons->first == index;
}

int GetButtonState(struct TouchButtons *buttons, int index)
{
    int state = BUTTON_NONE;
    if (buttons->first == index)
        state = buttons->state;
    return state;
}

int CheckKeyRepeat(int key)
{
    return KeysPressed(key) || (KeysHeld(key) && GetKeyFrames() > REPEAT_DELAY
        && (GetKeyFrames() - REPEAT_DELAY) % REPEAT_PERIOD == 0);
}

int CheckButtonRepeat(struct TouchButtons *buttons, int index)
{
    return CheckButtonPress(buttons, index)
        || (GetButtonState(buttons, index) == BUTTON_HELD && GetTouchFrames() > REPEAT_DELAY
            && (GetTouchFrames() - REPEAT_DELAY) % REPEAT_PERIOD == 0);
}

int GetButtonPalette(struct TouchButtons *buttons, int index)
{
    int palette;
    switch (GetButtonState(buttons, index)) {
    case BUTTON_DOWN:
    case BUTTON_HELD:
        palette = 3;
        break;
    case BUTTON_OUTSIDE:
        palette = 15;
        break;
    default:
        palette = 2;
        break;
    }
    return palette;
}

void ResetInputState(void)
{
    volatile u32 zero = 0;
    MIi_CpuClearFast(zero, &Input, sizeof(Input));
}

void InitInputState(void)
{
    ResetInputState();
    Input.touchEnabled = 1;
}

#define KEY_INPUT (*(volatile u16 *)0x04000130)
#define SHARED_KEYS (*(volatile u16 *)0x027fffa8)

void UpdateInputState(void)
{
    u16 keys = ((KEY_INPUT | SHARED_KEYS) ^ 0x2fff) & 0x2fff;
    int changed = keys ^ Input.held;

    Input.pressed = keys & changed;
    Input.released = ~keys & changed;
    Input.held = keys;

    if (Input.held & Input.repeatMask)
        Input.keyFrames++;
    else
        Input.keyFrames = 0;

    if (Input.touchEnabled) {
        struct TouchSample raw, sample;
        do {
            RequestTouchSample();
        } while (GetTouchSample(&raw));
        CalibrateTouch(&sample, &raw);
        if (sample.invalid) {
            /* Keep the last coordinates but end the touch.
             * 无效采样沿用上次坐标，按松开处理。 */
            sample = Input.sample;
            sample.pressed = 0;
        }

        if (sample.pressed != Input.sample.pressed) {
            Input.phase = sample.pressed ? TOUCH_DOWN : TOUCH_UP;
            Input.touchFrames = 0;
        } else if (sample.pressed) {
            Input.phase = TOUCH_HELD;
            Input.touchFrames++;
        } else {
            Input.phase = TOUCH_IDLE;
        }
        if (sample.pressed) {
            Input.x = sample.x;
            Input.y = sample.y;
        }
        Input.touching = sample.pressed;
        Input.sample = sample;
    }
}

int KeysPressed(int mask)
{
    return Input.pressed & mask;
}

int KeysHeld(int mask)
{
    return Input.held & mask;
}

int KeysReleased(int mask)
{
    return Input.released & mask;
}

int TouchPressed(void)
{
    return Input.touching;
}

int GetTouchState(void)
{
    return Input.phase;
}

u16 GetTouchX(void)
{
    return Input.x;
}

u16 GetTouchY(void)
{
    return Input.y;
}

u32 GetTouchFrames(void)
{
    return Input.touchFrames;
}

void SetKeyRepeatMask(int mask)
{
    Input.repeatMask = mask;
}

u32 GetKeyFrames(void)
{
    return Input.keyFrames;
}

void EnableTouchInput(void)
{
    Input.touchEnabled = 1;
}

void DisableTouchInput(void)
{
    Input.touchEnabled = 0;
}

void ClearInputKeys(unsigned mask)
{
    u16 keys = mask;
    Input.held &= ~keys;
    Input.pressed &= ~keys;
    Input.released &= ~keys;
}
