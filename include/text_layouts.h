#ifndef TEXT_LAYOUTS_H
#define TEXT_LAYOUTS_H

#include "text_data.h"
#include "language_name.h"
#include "layout_messages.h"

struct TextLayouts {
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
    } alarmEditor;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
    } birthday;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[4];
    } bootMode;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
    } dateSettings;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
    } notices;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text2[LENGTH(BOOT_2)];
        u16 text3[LENGTH(BOOT_3)];
    } boot;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
        u16 text1[LENGTH(DIALOG_1)];
        u16 text2[LENGTH(DIALOG_2)];
    } dialog;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[1];
    } alarm;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
    } timeSettings;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(WIRELESS_0)];
        u16 text1[LENGTH(WIRELESS_1)];
        u16 text2[LENGTH(WIRELESS_2)];
        u16 text3[LENGTH(WIRELESS_3)];
        u16 text4[LENGTH(WIRELESS_4)];
    } wireless;
    struct {
        char magic[4];
        u16 id, count;
    #ifdef EXTEND_8_LANGUAGES
        struct TextEntry entries[8];
        u16 text0[LENGTH(LANGUAGE_ENGLISH)];
        u16 text1[LENGTH(LANGUAGE_GERMAN)];
        u16 text2[LENGTH(LANGUAGE_FRENCH)];
        u16 text3[LENGTH(LANGUAGE_SPANISH)];
        u16 text4[LENGTH(LANGUAGE_ITALIAN)];
        u16 text5[LENGTH(LANGUAGE_JAPANESE)];
        u16 text6[LENGTH(LANGUAGE_CHINESE)];
        u16 text7[LENGTH(LANGUAGE_KOREAN)];
    #else
        struct TextEntry entries[6];
        u16 text0[LENGTH(LANGUAGE_ENGLISH)];
        u16 text1[LENGTH(JAPANESE_OR_CHINESE(LANGUAGE_JAPANESE, LANGUAGE_CHINESE))];
        u16 text2[LENGTH(LANGUAGE_GERMAN)];
        u16 text3[LENGTH(LANGUAGE_FRENCH)];
        u16 text4[LENGTH(LANGUAGE_SPANISH)];
        u16 text5[LENGTH(ITALIAN_OR_KOREAN(LANGUAGE_ITALIAN, LANGUAGE_KOREAN))];
    #endif
    } language;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[5];
        u16 text0[LENGTH(PREVIEW_0)];
        u16 text1[LENGTH(PREVIEW_1)];
        u16 text2[LENGTH(PREVIEW_2)];
        u16 text3[LENGTH(PREVIEW_3)];
        u16 text4[LENGTH(PREVIEW_4)];
    } preview;
    struct {
        char magic[4];
        u16 id, count;
    #ifdef EXTEND_8_LANGUAGES
        struct TextEntry entries[8];
        u16 text0[LENGTH(SETTINGS_LOST_ENGLISH)];
        u16 text1[LENGTH(SETTINGS_LOST_GERMAN)];
        u16 text2[LENGTH(SETTINGS_LOST_FRENCH)];
        u16 text3[LENGTH(SETTINGS_LOST_SPANISH)];
        u16 text4[LENGTH(SETTINGS_LOST_ITALIAN)];
        u16 text5[LENGTH(SETTINGS_LOST_JAPANESE)];
        u16 text6[LENGTH(SETTINGS_LOST_CHINESE)];
        u16 text7[LENGTH(SETTINGS_LOST_KOREAN)];
    #else
        struct TextEntry entries[6];
        u16 text0[LENGTH(SETTINGS_LOST_ENGLISH)];
        u16 text1[LENGTH(SETTINGS_LOST_GERMAN)];
        u16 text2[LENGTH(ITALIAN_OR_KOREAN(SETTINGS_LOST_ITALIAN, SETTINGS_LOST_KOREAN))];
        u16 text3[LENGTH(SETTINGS_LOST_FRENCH)];
        u16 text4[LENGTH(SETTINGS_LOST_SPANISH)];
        u16 text5[LENGTH(JAPANESE_OR_CHINESE(SETTINGS_LOST_JAPANESE, SETTINGS_LOST_CHINESE))];
    #endif
    } settingsLost;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[4];
        u16 text2[LENGTH(STATUS_2)];
        u16 text3[LENGTH(STATUS_3)];
    } status;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
    } calibration;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[6];
        u16 text0[LENGTH(NETWORK_NAMES_0)];
        u16 text1[LENGTH(NETWORK_NAMES_1)];
        u16 text2[LENGTH(NETWORK_NAMES_2)];
        u16 text5[LENGTH(NETWORK_NAMES_5)];
    } networkNames;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
        u16 text1[LENGTH(NETWORK_1)];
    } network;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[9];
        u16 text1[LENGTH(ROOMS_1)];
        u16 text3[LENGTH(ROOMS_3)];
        u16 text5[LENGTH(ROOMS_5)];
        u16 text7[LENGTH(ROOMS_7)];
    } rooms;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[1];
    } themeMenu;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
    } messageEditor;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[2];
    } gbaScreen;
    struct {
        char magic[4];
        u16 id, count;
#ifdef EXTEND_8_LANGUAGES
        struct TextEntry entries[8];
#else
        struct TextEntry entries[6];
#endif
    } languageMenu;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[12];
        u16 text11[LENGTH(CALENDAR_11)];
    } calendar;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[4];
    } info;
    struct {
        char magic[4];
        u16 id, count;
        struct TextEntry entries[3];
    } nameEditor;
};

extern const struct TextLayouts TextLayouts;

#endif
