#include "text_layouts.h"

#if FW_REGION == INTL
    #define FONT_Y(y) (y)
    #define SETTINGS_X 129
    #define NETWORK_LAYOUT_ID 63456
#elif FW_REGION == IQUE || FW_REGION == KOR
    #define FONT_Y(y) ((y) + 1)
    #define SETTINGS_X 128
    #define NETWORK_LAYOUT_ID 63568
#endif

#define COUNT(name) (sizeof(TextLayouts.name.entries) / sizeof(struct TextEntry))
#define STRING(name, field) (OFFSET(TextLayouts, name.field) - OFFSET(TextLayouts, name))

const struct TextLayouts TextLayouts = {
    .alarmEditor = { "JNLL", 70, COUNT(alarmEditor), {
        { AXIS(168, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(88, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(199, 1, 1), AXIS(11, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .birthday = { "JNLL", 47, COUNT(birthday), {
        { AXIS(0, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(0, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .bootMode = { "JNLL", 47, COUNT(bootMode), {
        { AXIS(128, 1, 1), AXIS(70, 1, 0), 1, 3, STYLE(0, 0, 14), 0 },
        { AXIS(128, 1, 1), AXIS(134, 1, 0), 1, 3, STYLE(0, 0, 14), 0 },
        { AXIS(128, 1, 1), AXIS(103, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(128, 1, 1), AXIS(39, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .dateSettings = { "JNLL", 47, COUNT(dateSettings), {
        { AXIS(0, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(0, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(0, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .notices = { "JNLL", 15, COUNT(notices), {
    #if FW_REGION == INTL || FW_REGION == IQUE
        { AXIS(69, 1, 1), AXIS(180, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(184, 1, 1), AXIS(180, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    #elif FW_REGION == KOR
        { AXIS(69, 1, 1), AXIS(181, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(184, 1, 1), AXIS(181, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    #endif
    }
    },
    .boot = { "JNLL", 105, COUNT(boot), {
        { AXIS(177, 1, 1), AXIS(FONT_Y(81), 1, 0), 1, 0, STYLE(1, 0, 14), 0 },
        { AXIS(80, 1, 1), AXIS(FONT_Y(80), 1, 0), 2, 0, STYLE(1, 0, 0), 0 },
        { AXIS(150, 1, 1), AXIS(95, 1, 0), 1, 1, STYLE(0, 0, 14), STRING(boot, text2) },
        { AXIS(150, 1, 1), AXIS(95, 1, 0), 1, 1, STYLE(0, 0, 14), STRING(boot, text3) },
        { AXIS(80, 0, 0), AXIS(95, 1, 0), 1, 0, STYLE(0, 0, 14), 0 },
    },
        .text2 = BOOT_2,
        .text3 = BOOT_3
    },
    .dialog = { "JNLL", 15, COUNT(dialog), {
    #if FW_REGION == INTL || FW_REGION == IQUE
        { AXIS(128, 1, 0), AXIS(95, 1, 0), 1, 0, STYLE(0, 2, 1), 0 },
    #elif FW_REGION == KOR
        { AXIS(128, 1, 0), AXIS(95, 1, 0), 1, 2, STYLE(0, 2, 1), 0 },
    #endif
        { AXIS(80, 1, 1), AXIS(116, 1, 0), 1, 0, STYLE(0, 0, 14), STRING(dialog, text1) },
        { AXIS(176, 1, 1), AXIS(116, 1, 0), 1, 0, STYLE(0, 0, 14), STRING(dialog, text2) },
    },
        .text1 = DIALOG_1,
        .text2 = DIALOG_2
    },
    .alarm = { "JNLL", 15, COUNT(alarm), {
        { AXIS(128, 1, 1), AXIS(84, 0, 0), 1, 4, STYLE(0, 0, 1), 0 },
    }
    },
    .timeSettings = { "JNLL", 31, COUNT(timeSettings), {
        { AXIS(168, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(88, 1, 1), AXIS(151, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .wireless = { "JNLL", 105, COUNT(wireless), {
        { AXIS(53, 0, 0), AXIS(FONT_Y(70), 1, 0), 1, 0, STYLE(1, 0, 12), STRING(wireless, text0) },
        { AXIS(50, 0, 0), AXIS(55, 1, 0), 1, 0, STYLE(0, 0, 12), STRING(wireless, text1) },
        { AXIS(192, 1, 1), AXIS(70, 1, 0), 1, 0, STYLE(0, 0, 15), STRING(wireless, text2) },
        { AXIS(38, 1, 1), AXIS(95, 1, 0), 1, 0, STYLE(3, 1, 8), STRING(wireless, text3) },
        { AXIS(219, 1, 1), AXIS(95, 1, 0), 1, 0, STYLE(3, 1, 8), STRING(wireless, text4) },
    },
        .text0 = WIRELESS_0,
        .text1 = WIRELESS_1,
        .text2 = WIRELESS_2,
        .text3 = WIRELESS_3,
        .text4 = WIRELESS_4
    },
    .language = { "JNLL", 15, COUNT(language), {
    #ifdef EXTEND_8_LANGUAGES
        { AXIS(128, 1, 1), AXIS( 12, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text0) },
        { AXIS(128, 1, 1), AXIS( 36, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text1) },
        { AXIS(128, 1, 1), AXIS( 60, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text2) },
        { AXIS(128, 1, 1), AXIS( 84, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text3) },
        { AXIS(128, 1, 1), AXIS(108, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text4) },
        { AXIS(128, 1, 1), AXIS(132, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text5) },
        { AXIS(128, 1, 1), AXIS(156, 1, 0), 2, 1, STYLE(FONT_IQUE, 0, 15), STRING(language, text6) },
        { AXIS(128, 1, 1), AXIS(180, 1, 0), 2, 1, STYLE(FONT_NATIVE, 0, 15), STRING(language, text7) },
    },
        .text0 = LANGUAGE_ENGLISH,
        .text1 = LANGUAGE_GERMAN,
        .text2 = LANGUAGE_FRENCH,
        .text3 = LANGUAGE_SPANISH,
        .text4 = LANGUAGE_ITALIAN,
        .text5 = LANGUAGE_JAPANESE,
        .text6 = LANGUAGE_CHINESE,
        .text7 = LANGUAGE_KOREAN
    #else
        { AXIS(128, 1, 1), AXIS(15, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text0) },
        { AXIS(128, 1, 1), AXIS(175, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text1) },
        { AXIS(128, 1, 1), AXIS(47, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text2) },
        { AXIS(128, 1, 1), AXIS(79, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text3) },
        { AXIS(128, 1, 1), AXIS(111, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text4) },
        { AXIS(128, 1, 1), AXIS(143, 1, 0), 2, 2, STYLE(0, 0, 15), STRING(language, text5) },
    },
        .text0 = LANGUAGE_ENGLISH,
        .text1 = JAPANESE_OR_CHINESE(LANGUAGE_JAPANESE, LANGUAGE_CHINESE),
        .text2 = LANGUAGE_GERMAN,
        .text3 = LANGUAGE_FRENCH,
        .text4 = LANGUAGE_SPANISH,
        .text5 = ITALIAN_OR_KOREAN(LANGUAGE_ITALIAN, LANGUAGE_KOREAN)
    #endif
    },
    .preview = { "JNLL", 15, COUNT(preview), {
        { AXIS(17, 0, 0), AXIS(17, 0, 0), 1, 0, STYLE(0, 15, 9), STRING(preview, text0) },
        { AXIS(80, 1, 0), AXIS(33, 0, 0), 1, 0, STYLE(0, 15, 8), STRING(preview, text1) },
        { AXIS(128, 1, 0), AXIS(49, 0, 0), 1, 0, STYLE(0, 15, 9), STRING(preview, text2) },
        { AXIS(175, 1, 0), AXIS(65, 0, 0), 1, 0, STYLE(0, 15, 9), STRING(preview, text3) },
        { AXIS(224, 1, 0), AXIS(81, 0, 0), 1, 0, STYLE(0, 15, 9), STRING(preview, text4) },
    },
        .text0 = PREVIEW_0,
        .text1 = PREVIEW_1,
        .text2 = PREVIEW_2,
        .text3 = PREVIEW_3,
        .text4 = PREVIEW_4
    },
    .settingsLost = { "JNLL", 15, COUNT(settingsLost), {
    #ifdef EXTEND_8_LANGUAGES
        { AXIS(128, 1, 1), AXIS( 12, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text0) },
        { AXIS(128, 1, 1), AXIS( 36, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text1) },
        { AXIS(128, 1, 1), AXIS( 60, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text2) },
        { AXIS(128, 1, 1), AXIS( 84, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text3) },
        { AXIS(128, 1, 1), AXIS(108, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text4) },
        { AXIS(128, 1, 1), AXIS(132, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text5) },
        { AXIS(128, 1, 1), AXIS(156, 1, 0), 1, 1, STYLE(FONT_IQUE_SMALL, 0, 15), STRING(settingsLost, text6) },
        { AXIS(128, 1, 1), AXIS(180, 1, 0), 1, 1, STYLE(FONT_NATIVE_SMALL, 0, 15), STRING(settingsLost, text7) },
    },
        .text0 = SETTINGS_LOST_ENGLISH,
        .text1 = SETTINGS_LOST_GERMAN,
        .text2 = SETTINGS_LOST_FRENCH,
        .text3 = SETTINGS_LOST_SPANISH,
        .text4 = SETTINGS_LOST_ITALIAN,
        .text5 = SETTINGS_LOST_JAPANESE,
        .text6 = SETTINGS_LOST_CHINESE,
        .text7 = SETTINGS_LOST_KOREAN
    #else
        { AXIS(128, 1, 1), AXIS(FONT_Y(15), 1, 0), 2, 2, STYLE(1, 0, 15), STRING(settingsLost, text0) },
        { AXIS(128, 1, 1), AXIS(FONT_Y(47), 1, 0), 2, 2, STYLE(1, 0, 15), STRING(settingsLost, text1) },
        { AXIS(128, 1, 1), AXIS(FONT_Y(143), 1, 0), 2, 2, STYLE(1, 0, 15), STRING(settingsLost, text2) },
        { AXIS(129, 1, 1), AXIS(FONT_Y(79), 1, 0), 2, 2, STYLE(1, 0, 15), STRING(settingsLost, text3) },
        { AXIS(128, 1, 1), AXIS(FONT_Y(111), 1, 0), 2, 2, STYLE(1, 0, 15), STRING(settingsLost, text4) },
        { AXIS(SETTINGS_X, 1, 1), AXIS(FONT_Y(175), 1, 0), 1, 2, STYLE(1, 0, 15), STRING(settingsLost, text5) },
    },
        .text0 = SETTINGS_LOST_ENGLISH,
        .text1 = SETTINGS_LOST_GERMAN,
        .text2 = ITALIAN_OR_KOREAN(SETTINGS_LOST_ITALIAN, SETTINGS_LOST_KOREAN),
        .text3 = SETTINGS_LOST_FRENCH,
        .text4 = SETTINGS_LOST_SPANISH,
        .text5 = JAPANESE_OR_CHINESE(SETTINGS_LOST_JAPANESE, SETTINGS_LOST_CHINESE)
    #endif
    },
    .status = { "JNLL", 15, COUNT(status), {
    #if FW_REGION == INTL || FW_REGION == IQUE
        { AXIS(52, 0, 0), AXIS(175, 1, 0), 1, 1, STYLE(0, 0, 2), 0 },
    #elif FW_REGION == KOR
        { AXIS(52, 0, 0), AXIS(175, 1, 0), 1, 2, STYLE(0, 0, 2), 0 },
    #endif
        { AXIS(52, 0, 0), AXIS(152, 1, 0), 1, 0, STYLE(0, 2, 14), 0 },
        { AXIS(29, 1, 1), AXIS(FONT_Y(185), 1, 0), 1, 0, STYLE(1, 2, 14), STRING(status, text2) },
        { AXIS(42, 1, 1), AXIS(FONT_Y(186), 1, 0), 1, 0, STYLE(1, 14, 8), STRING(status, text3) },
    },
        .text2 = STATUS_2,
        .text3 = STATUS_3
    },
    .calibration = { "JNLL", 31, COUNT(calibration), {
    #if FW_REGION == INTL || FW_REGION == IQUE
        { AXIS(199, 1, 1), AXIS(10, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(128, 1, 0), AXIS(96, 1, 0), 1, 0, STYLE(0, 0, 5), 0 },
        { AXIS(128, 1, 1), AXIS(127, 1, 0), 1, 0, STYLE(0, 0, 5), 0 },
    #elif FW_REGION == KOR
        { AXIS(199, 1, 1), AXIS(11, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(128, 1, 0), AXIS(96, 1, 0), 1, 2, STYLE(0, 0, 5), 0 },
        { AXIS(128, 1, 1), AXIS(127, 1, 0), 1, 2, STYLE(0, 0, 5), 0 },
    #endif
    }
    },
    .networkNames = { "JNLL", NETWORK_LAYOUT_ID, COUNT(networkNames), {
        { AXIS(27, 0, 0), AXIS(19, 0, 0), 1, 0, STYLE(0, 8, 13), STRING(networkNames, text0) },
        { AXIS(30, 0, 0), AXIS(1, 0, 0), 1, 0, STYLE(1, 9, 6), STRING(networkNames, text1) },
        { AXIS(30, 0, 0), AXIS(1, 0, 0), 1, 0, STYLE(1, 9, 14), STRING(networkNames, text2) },
        { AXIS(224, 1, 0), AXIS(FONT_Y(89), 1, 0), 1, 0, STYLE(1, 15, 1), 0 },
        { AXIS(166, 1, 0), AXIS(FONT_Y(89), 1, 0), 1, 0, STYLE(1, 15, 1), 0 },
        { AXIS(0, 1, 1), AXIS(0, 1, 0), 1, 0, STYLE(0, 3, 7), STRING(networkNames, text5) },
    },
        .text0 = NETWORK_NAMES_0,
        .text1 = NETWORK_NAMES_1,
        .text2 = NETWORK_NAMES_2,
        .text5 = NETWORK_NAMES_5
    },
    .network = { "JNLL", 157, COUNT(network), {
        { AXIS(27, 0, 0), AXIS(5, 0, 0), 1, 0, STYLE(0, 0, 2), 0 },
        { AXIS(27, 0, 1), AXIS(5, 0, 0), 1, 0, STYLE(0, 8, 13), STRING(network, text1) },
    },
        .text1 = NETWORK_1
    },
    .rooms = { "JNLL", 47, COUNT(rooms), {
        { AXIS(67, 0, 0), AXIS(42, 0, 0), 1, 0, STYLE(0, 0, 12), 0 },
        { AXIS(176, 1, 1), AXIS(48, 1, 0), 1, 0, STYLE(0, 0, 15), STRING(rooms, text1) },
        { AXIS(67, 0, 0), AXIS(74, 0, 0), 1, 0, STYLE(0, 0, 12), 0 },
        { AXIS(176, 1, 1), AXIS(80, 1, 0), 1, 0, STYLE(0, 0, 15), STRING(rooms, text3) },
        { AXIS(67, 0, 0), AXIS(106, 0, 0), 1, 0, STYLE(0, 0, 12), 0 },
        { AXIS(176, 1, 1), AXIS(112, 1, 0), 1, 0, STYLE(0, 0, 15), STRING(rooms, text5) },
        { AXIS(67, 0, 0), AXIS(138, 0, 0), 1, 0, STYLE(0, 0, 12), 0 },
        { AXIS(176, 1, 1), AXIS(144, 1, 0), 1, 0, STYLE(0, 0, 15), STRING(rooms, text7) },
        { AXIS(128, 1, 1), AXIS(11, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    },
        .text1 = ROOMS_1,
        .text3 = ROOMS_3,
        .text5 = ROOMS_5,
        .text7 = ROOMS_7
    },
    .themeMenu = { "JNLL", 47, COUNT(themeMenu), {
        { AXIS(208, 1, 0), AXIS(FONT_Y(72), 1, 0), 1, 0, STYLE(1, 0, 15), 0 },
    }
    },
    .messageEditor = { "JNLL", 47, COUNT(messageEditor), {
        { AXIS(35, 0, 1), AXIS(33, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
        { AXIS(90, 1, 1), AXIS(151, 1, 0), 1, 14, STYLE(0, 0, 14), 0 },
        { AXIS(190, 1, 1), AXIS(151, 1, 0), 1, 14, STYLE(0, 2, 14), 0 },
    }
    },
    .gbaScreen = { "JNLL", NETWORK_LAYOUT_ID, COUNT(gbaScreen), {
        { AXIS(192, 1, 0), AXIS(127, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
        { AXIS(192, 1, 1), AXIS(63, 1, 0), 1, 0, STYLE(0, 0, 15), 0 },
    }
    },
    .languageMenu = { "JNLL", 31, COUNT(languageMenu), {
#ifdef EXTEND_8_LANGUAGES
        { AXIS( 63, 1, 0), AXIS( 41, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS( 41, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS( 63, 1, 0), AXIS( 77, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS( 77, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS( 63, 1, 0), AXIS(113, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS(113, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
        { AXIS( 63, 1, 0), AXIS(149, 1, 0), 2, 0, STYLE(FONT_IQUE, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS(149, 1, 0), 2, 0, STYLE(FONT_NATIVE, 0, 15), 0 },
#else
    #if FW_REGION == INTL || FW_REGION == IQUE
        { AXIS(63, 1, 0), AXIS(143, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
    #elif FW_REGION == KOR
        { AXIS(63, 1, 1), AXIS(143, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
    #endif
        { AXIS(191, 1, 0), AXIS(143, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
        { AXIS(63, 1, 0), AXIS(47, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS(47, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
        { AXIS(63, 1, 0), AXIS(95, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
        { AXIS(191, 1, 0), AXIS(95, 1, 0), 2, 0, STYLE(0, 0, 15), 0 },
#endif
    }
    },
    .calendar = { "JNLL", 15, COUNT(calendar), {
        { AXIS(184, 1, 1), AXIS(39, 1, 0), 3, 0, STYLE(0, 3, 15), 0 },
        { AXIS(136, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(152, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(168, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(184, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(200, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(216, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(232, 1, 1), AXIS(FONT_Y(55), 1, 0), 1, 0, STYLE(1, 3, 11), 0 },
        { AXIS(160, 1, 1), AXIS(3, 0, 0), 1, 0, STYLE(1, 15, 1), 0 },
        { AXIS(191, 1, 0), AXIS(3, 0, 0), 1, 0, STYLE(1, 15, 1), 0 },
        { AXIS(3, 0, 0), AXIS(3, 0, 0), 1, 0, STYLE(1, 15, 1), 0 },
        { AXIS(161, 1, 1), AXIS(3, 0, 0), 1, 0, STYLE(1, 15, 1), STRING(calendar, text11) },
    },
        .text11 = CALENDAR_11
    },
    .info = { "JNLL", 15, COUNT(info), {
        { AXIS(128, 1, 0), AXIS(14, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
        { AXIS(128, 1, 0), AXIS(92, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
        { AXIS(124, 2, 0), AXIS(168, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
        { AXIS(133, 0, 0), AXIS(168, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
    }
    },
    .nameEditor = { "JNLL", 47, COUNT(nameEditor), {
        { AXIS(51, 0, 0), AXIS(33, 0, 0), 1, 0, STYLE(0, 0, 1), 0 },
        { AXIS(90, 1, 1), AXIS(151, 1, 0), 1, 14, STYLE(0, 2, 14), 0 },
        { AXIS(190, 1, 1), AXIS(151, 1, 0), 1, 14, STYLE(0, 2, 14), 0 },
    }
    },
};
