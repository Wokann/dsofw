#ifndef SETTINGS_PAGES_H
#define SETTINGS_PAGES_H

enum SettingsPage {
    PAGE_NONE, PAGE_SETTINGS, PAGE_GBA_SCREEN, PAGE_UNUSED,
    PAGE_LANGUAGE, PAGE_THEME, PAGE_CALIBRATION, PAGE_NAME,
    PAGE_MESSAGE, PAGE_ALARM, PAGE_TIME, PAGE_DATE,
    PAGE_BIRTHDAY, PAGE_BOOT_MODE, PAGE_SETUP, PAGE_NOTICE
};

void FirmwareUiEntry(void);
void ClearRegisteredCallbacks(void);
void RegisterCallback(void (*callback)(void));

void InitSettingsIcons(void);
void InitSettingsMenu(void);
int ShowSettingsMenu(void);
int UpdateSettingsMenu(void);
int HideSettingsMenu(void);

void InitGbaScreen(void);
int ShowGbaScreen(void);
int UpdateGbaScreen(void);
int HideGbaScreen(void);

void InitLanguageMenu(void);
int FadeInLanguageMenu(void);
int UpdateLanguageMenu(void);
int FadeOutLanguageMenu(void);

void InitThemeMenu(void);
int FadeInThemeMenu(void);
int UpdateThemeMenu(void);
int FadeOutThemeMenu(void);

void InitCalibration(void);
int FadeInCalibration(void);
int UpdateCalibration(void);
int FadeOutCalibration(void);

void InitNameEditor(void);
int ShowNameEditor(void);
int UpdateNameEditor(void);
int HideNameEditor(void);

void InitMessageEditor(void);
int ShowMessageEditor(void);
int UpdateMessageEditor(void);
int HideMessageEditor(void);

void InitAlarmMenu(void);
int ShowAlarmMenu(void);
int UpdateAlarmMenu(void);
int HideAlarmMenu(void);

void InitTimeMenu(void);
int ShowTimeMenu(void);
int UpdateTimeMenu(void);
int HideTimeMenu(void);

void InitDateMenu(void);
int ShowDateMenu(void);
int UpdateDateMenu(void);
int HideDateMenu(void);

void InitBirthdayMenu(void);
int ShowBirthdayMenu(void);
int UpdateBirthdayMenu(void);
int HideBirthdayMenu(void);

void InitBootModeMenu(void);
int ShowBootModeMenu(void);
int UpdateBootModeMenu(void);
int HideBootModeMenu(void);

void InitSetupScreen(void);
int ShowSetupScreen(void);
int UpdateSetupScreen(void);
int FinishUiState(void);

void InitSetupNotice(void);
int ShowSetupNotice(void);
int UpdateSetupNotice(void);
int HideSetupNotice(void);

#endif
