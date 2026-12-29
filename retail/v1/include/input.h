#ifndef INPUT_H
#define INPUT_H

enum { BUTTON_NONE = -1, BUTTON_DOWN, BUTTON_HELD, BUTTON_OUTSIDE, BUTTON_UP };

struct TouchButtons {
    int first, current, state;
};

void ClearInputKeys(unsigned mask);
void DisableTouchInput(void);
void EnableTouchInput(void);
unsigned long GetKeyFrames(void);
void SetKeyRepeatMask(int mask);
unsigned long GetTouchFrames(void);
unsigned short GetTouchY(void);
unsigned short GetTouchX(void);
int GetTouchState(void);
int TouchPressed(void);
int KeysReleased(int mask);
int KeysHeld(int mask);
int KeysPressed(int mask);
void UpdateInputState(void);
void InitInputState(void);
void ResetInputState(void);
int GetButtonPalette(struct TouchButtons *buttons, int index);
int CheckButtonRepeat(struct TouchButtons *buttons, int index);
int CheckKeyRepeat(int key);
int GetButtonState(struct TouchButtons *buttons, int index);
int CheckButtonPress(struct TouchButtons *buttons, int index);
int CheckButtonRelease(struct TouchButtons *buttons, int index);
void UpdateTouchButtons(struct TouchButtons *buttons, const void *layout);
void ResetTouchButtons(struct TouchButtons *buttons);

#endif
