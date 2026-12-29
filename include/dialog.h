#ifndef DIALOG_H
#define DIALOG_H

int GetDialogPhase(void);
void RefreshDialogChoices(void);
int ReadDialogChoice(void);
void UpdateDialogPanel(void);
void DrawDialogPanel(void);
void ResetDialogPanel(void);
void InitDialogTilemap(void);
void InitDialogText(void *context);
void ShowDialog(int id, int style);
void ShowDialogText(int id, int style, const unsigned short *text);
int DialogActive(void);
int DialogClosing(void);
void CloseDialog(void);
int DialogChoiceSelected(int index);
void SetDialogChoiceText(int id, int index);

#endif
