#ifndef PROFILE_INPUT_H
#define PROFILE_INPUT_H

#include "utf16.h"

void CycleProfileKana(void);
int IsProfileCursorAt(int index);
void BackspaceProfile(void);
int HasProfileText(void);
int GetProfileInputLength(void);
u16 *GetProfileInputText(void);
void ApplyProfileKey(void);
void BeginMessageInput(void);
void BeginNameInput(void);

#endif
