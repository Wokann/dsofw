#ifndef UI_FLAGS_H
#define UI_FLAGS_H

void SetUiFlag0(void);
void ClearUiFlag0(void);
int UiTransitionReady(void);
void ShowFirstChoice(void);
void HideFirstChoice(void);
void ShowSecondChoice(void);
void HideSecondChoice(void);
void EnableChoiceInput(void);
void DisableChoiceInput(void);
void UpdateDialogChoices(void);
void DrawDialogChoices(void);
void InitDialogChoices(int first, int second, unsigned long flags);
void InitDialogChoiceText(void *context);

#endif
