#include "language_name.h"

#define BANK Messages_English
#define MESSAGES(X) \
    X(  0, "Calibration complete. Touch the\n{TARGET} marks to test the calibration.") \
    X(  1, "Press {B} to cancel.") \
    X(  2, "{X} Try again") \
    X(  3, "{A} Close") \
    X(  4, "{A} Yes") \
    X(  5, "{B} No") \
    X(  6, "Happy Birthday!\nToday is ∩'s Birthday!") \
    X(  7, "∩ has moved to\nChat Room ⊿.") \
    X(  8, "Now entering ⊿: ∩") \
    X(  9, "Now leaving ⊿: ∩") \
    X( 10, "{PICTOCHAT}") \
    X( 11, "Chat Room A") \
    X( 12, "Chat Room B") \
    X( 13, "Chat Room C") \
    X( 14, "Chat Room D") \
    X( 15, "Choose a Chat Room to join.") \
    X( 16, "Choose Color") \
    X( 17, "Cancel") \
    X( 18, "Confirm") \
    X( 19, "{X} Turn Alarm On") \
    X( 20, "Hour") \
    X( 21, "Minute") \
    X( 22, "Day") \
    X( 23, "Month") \
    X( 24, "The Main Menu will appear\nautomatically when you turn\nthe power on.") \
    X( 25, "{AUTO} Auto Mode") \
    X( 26, "If a DS Card or a Game Pak is\ninserted when you power up, the\ngame will begin automatically.") \
    X( 27, "{MANUAL} Manual Mode") \
    X( 28, "Day") \
    X( 29, "Month") \
    X( 30, "Year") \
    X( 31, "{A} Confirm") \
    X( 32, "{A} Input") \
    X( 33, "{A} Join") \
    X( 34, "{A} OK") \
    X( 35, "{A} Select") \
    X( 36, "－－－－－－－－") \
    X( 37, "{A} Yes") \
    X( 38, "{B} Go back") \
    X( 39, "{B} Cancel") \
    X( 40, "{B} Erase") \
    X( 41, "{B} No") \
    X( 42, "{B} Quit") \
    X( 43, "－－－－－－－－－") \
    X( 44, "PictoChat") \
    X( 45, "There is no DS Card\ninserted.") \
    X( 46, "ああああああああああああああ\nあ\nあ") \
    X( 47, "Start GBA game.") \
    X( 48, "There is no Game Pak\ninserted.") \
    X( 49, "There is a DS Option\nPak inserted.") \
    X( 50, "------------------------\n------------------------\n------------------------") \
    X( 51, "Settings") \
    X( 52, "DS Download Play") \
    X( 53, "No") \
    X( 54, "Yes") \
    X( 55, "The alarm has been turned off.") \
    X( 56, "Would you like to turn the\nalarm off?") \
    X( 57, "The alarm has been set for ●●:●●.\nWould you like to turn the alarm on?") \
    X( 58, "Would you like the Rumble Feature\nto accompany the alarm?") \
    X( 59, "Communication error.\nReturn to room selection.") \
    X( 60, "Chat Room ⊿ is full. You\ncannot enter Chat Room ⊿.") \
    X( 61, "Communication error.\nPlease turn the power off.") \
    X( 62, "Downloading...") \
    X( 63, "Download has been canceled.") \
    X( 64, "Maximum number of participants has\nbeen reached. Unable to download.") \
    X( 65, "The software has been\nsuccessfully downloaded.") \
    X( 66, "Before you begin, you must adjust\nsystem settings. Please touch the\nTouch Screen or press any button.") \
    X( 67, "Confirm your system settings.\nTouch the Touch Screen\nor press any button.") \
    X( 68, "This will change your settings to\nEnglish. Is this OK?") \
    X( 69, "Would you like to download\nthis software?") \
    X( 70, "Resume communication?") \
    X( 71, "Communication error.\nDownload not completed.") \
    X( 72, "The system will now shut down.") \
    X( 73, "In order for the new settings\nto take effect, you must restart\nyour system. Shut down now?") \
    X( 74, "Looking for software available\nfor download...") \
    X( 75, "Alarm setting saved.") \
    X( 76, "System start-up set to Auto.") \
    X( 77, "Birthday setting saved.") \
    X( 78, "Default GBA screen\nset to Touch Screen.") \
    X( 79, "Color setting saved.") \
    X( 80, "Message saved.") \
    X( 81, "Date setting saved.") \
    X( 82, "Language set to English.") \
    X( 83, "Language set to French.") \
    X( 84, "Language set to German.") \
    X( 85, "Language set to Italian.") \
    X( 86, "「日本語」に設定しました。") \
    X( 87, "System start-up set to Manual.") \
    X( 88, "User Name saved.") \
    X( 89, "The Touch Screen has\nbeen calibrated.") \
    X( 90, "Language set to Spanish.") \
    X( 91, "Time setting saved.") \
    X( 92, "Default GBA screen\nset to Top Screen.") \
    X( 93, "---------------------------------\n---------------------------------\n---------------------------------") \
    X( 94, "The alarm is currently on. Touch the Touch\nScreen or press any button to turn it off.\n{L}{R} will not turn the alarm off.\n(Adjust volume if necessary.)") \
    X( 95, "The alarm has been turned on.\nTo turn the alarm off, touch the Touch\nScreen or press any button.\n{L}{R} will not turn the alarm off.") \
    X( 96, "It is ●●:●● past the set alarm time.\nTo turn the alarm off, touch the Touch\nScreen or press any button.\n{L}{R} will not turn the alarm off.") \
    X( 97, "-------------------------------------\n-------------------------------------\n-------------------------------------") \
    X( 98, "Hour") \
    X( 99, "Minute") \
    X(100, "Touch\nScreen") \
    X(101, "Top\nScreen") \
    X(102, LANGUAGE_NAME_ENGLISH) \
    X(103, LANGUAGE_NAME_FRENCH) \
    X(104, LANGUAGE_NAME_GERMAN) \
    X(105, ITALIAN_OR_KOREAN(LANGUAGE_NAME_ITALIAN, LANGUAGE_NAME_KOREAN)) \
    X(106, JAPANESE_OR_CHINESE(LANGUAGE_NAME_JAPANESE, LANGUAGE_NAME_CHINESE)) \
    X(107, LANGUAGE_NAME_SPANISH) \
    X(108, "00:00") \
    X(109, "MM/DD") \
    X(110, "Fr") \
    X(111, "Download software via DS Download Play.") \
    X(112, "Change other settings.") \
    X(113, "Set how you would like your system to\nstart up when you turn the power on.") \
    X(114, "Select the screen you would like to use\nwhen starting GBA Mode.") \
    X(115, "Select the language to use.") \
    X(116, "Enter user information.") \
    X(117, "Enter your nickname.") \
    X(118, "Select your favorite color.") \
    X(119, "Enter your birthday.") \
    X(120, "Enter a personal message.") \
    X(121, "To calibrate the Touch Screen, tap the\ncenter of the {TARGET} marks with the stylus.") \
    X(122, "Change system settings here. Select\nthe setting you'd like to change.") \
    X(123, "Change date, time, and alarm settings.") \
    X(124, "Enter today's date.") \
    X(125, "Enter the current time.") \
    X(126, "Tap the alarm icon ({ALARM}) to have the\nalarm sound at the designated time.") \
    X(127, "---------------------------------\n---------------------------------") \
    X(128, "Mo") \
    X(129, "-------------") \
    X(130, "Sa") \
    X(131, "Su") \
    X(132, "Th") \
    X(133, "DS Download Play") \
    X(134, "Options") \
    X(135, "Start-up") \
    X(136, "GBA Mode") \
    X(137, "Language") \
    X(138, "User") \
    X(139, "User Name") \
    X(140, "Color") \
    X(141, "Birthday") \
    X(142, "Message") \
    X(143, "Touch Screen") \
    X(144, "Settings") \
    X(145, "Clock") \
    X(146, "Date") \
    X(147, "Time") \
    X(148, "Alarm") \
    X(149, "－－－－－－－－－－－－－－－－－－－") \
    X(150, "Tu") \
    X(151, "We") \
    X(152, "MM/YYYY") \
    X(153, "MM/DD/YYYY") \
    X(154, "Current Time") \
    X(155, "00:00:00") \
    X(156, "Time Remaining") \
    X(157, "Elapsed Time") \
    X(158, "-----------------") \
    X(159, "Alarm Setting") \
    X(160, "Cancel") \
    X(161, "Confirm") \
    X(162, "Select the language to use.") \
    X(163, "System settings have been lost. Tap {TARGET}.")

#define SLOT2_MESSAGES(X) \
    X(164, "Start SLOT2 DS game.")

#include "bmg.h"
