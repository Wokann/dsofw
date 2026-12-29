#include "language_name.h"

#define BANK Messages_German
#define MESSAGES(X) \
    X(  0, "Kalibrierung erfolgreich. Berühre {TARGET},\num die Kalibrierung zu testen.") \
    X(  1, "Drücke {B}, um keine\nÄnderungen durchzuführen.") \
    X(  2, "{X} Neuer Versuch") \
    X(  3, "{A} Beenden") \
    X(  4, "{A} Ja") \
    X(  5, "{B} Nein") \
    X(  6, "Alles Gute!\n∩ hat heute Geburtstag!") \
    X(  7, "∩ hat nun den\nRaum von ⊿ betreten.") \
    X(  8, "Betreten {RIGHT}⊿ ∩") \
    X(  9, "Verlassen {LEFT}⊿ ∩") \
    X( 10, "{PICTOCHAT}") \
    X( 11, "Chat-Raum A") \
    X( 12, "Chat-Raum B") \
    X( 13, "Chat-Raum C") \
    X( 14, "Chat-Raum D") \
    X( 15, "Wähle einen Chat-Raum.") \
    X( 16, "Wähle Farbe") \
    X( 17, "Abbruch") \
    X( 18, "Bestätigen") \
    X( 19, "{X} Alarm aktivieren") \
    X( 20, "Stunde") \
    X( 21, "Minute") \
    X( 22, "Tag") \
    X( 23, "Monat") \
    X( 24, "Das Hauptmenü erscheint\nautomatisch, wenn du das\nGerät einschaltest.") \
    X( 25, "{AUTO} Auto-Modus") \
    X( 26, "Ist beim Einschalten eine DS-Karte\noder ein Modul eingesteckt, beginnt\ndas Spiel automatisch.") \
    X( 27, "{MANUAL} Manueller Modus") \
    X( 28, "Tag") \
    X( 29, "Monat") \
    X( 30, "Jahr") \
    X( 31, "{A} Bestätigen") \
    X( 32, "{A} Eingabe") \
    X( 33, "{A} Betreten") \
    X( 34, "{A} OK") \
    X( 35, "{A} Auswahl") \
    X( 36, "－－－－－－－－") \
    X( 37, "{A} Ja") \
    X( 38, "{B} Zurück") \
    X( 39, "{B} Abbruch") \
    X( 40, "{B} Löschen") \
    X( 41, "{B} Nein") \
    X( 42, "{B} Ende") \
    X( 43, "－－－－－－－－－") \
    X( 44, "PictoChat") \
    X( 45, "Es befindet sich keine\nDS-Karte im Kartenschlitz.") \
    X( 46, "ああああああああああああああ\nあ\nあ") \
    X( 47, "GBA-Spiel wird gestartet.") \
    X( 48, "Es befindet sich kein Modul\nim Modulschacht.") \
    X( 49, "Im Modulschacht befindet\nsich ein DS-Optionsmodul.") \
    X( 50, "------------------------\n------------------------\n------------------------") \
    X( 51, "Einstellungen") \
    X( 52, "DS-Download-Spiel") \
    X( 53, "Nein") \
    X( 54, "Ja") \
    X( 55, "Der Alarm wurde deaktiviert.") \
    X( 56, "Möchtest du den Alarm deaktivieren?") \
    X( 57, "Möchtest du den Alarm für\n●●:●● einstellen?") \
    X( 58, "Möchtest du beim Alarm auch die\nRumble-Funktion aktivieren?") \
    X( 59, "Verbindungsfehler. Bitte kehre zur\nRaum-Auswahl zurück.") \
    X( 60, "Chat-Raum ⊿ ist voll. Du kannst\nChat-Raum ⊿ nicht betreten.") \
    X( 61, "Verbindungsfehler. Bitte\nschalte das Gerät aus.") \
    X( 62, "Download erfolgt...") \
    X( 63, "Download wurde abgebrochen.") \
    X( 64, "Die maximale Teilnehmerzahl wurde\nerreicht. Download nicht möglich.") \
    X( 65, "Die Software wurde\nerfolgreich heruntergeladen.") \
    X( 66, "Du musst zuerst die System-\neinstellungen justieren. Bitte\nberühre den Touchscreen oder\ndrücke einen Knopf.") \
    X( 67, "Bestätige deine Einstellungen.\nBerühre den Touchscreen oder\ndrücke einen Knopf.") \
    X( 68, "Die Sprache wird auf Deutsch\numgeschaltet. Ist das okay?") \
    X( 69, "Möchtest du diese Software\nherunterladen?") \
    X( 70, "Übertragung fortsetzen?") \
    X( 71, "Verbindungsfehler. Software konnte\nnicht heruntergeladen werden.") \
    X( 72, "Das System wird nun ausgeschaltet.") \
    X( 73, "Um die neuen Einstellungen zu\naktivieren, muss ein Neustart\ndurchgeführt werden. Möchtest du\njetzt ausschalten?") \
    X( 74, "Suche nach Software zum\nDownload läuft.") \
    X( 75, "Alarmeinstell. wurden gespeichert.") \
    X( 76, "Systemstart ist auf Auto eingestellt.") \
    X( 77, "Geburtsdatum wurde gespeichert.") \
    X( 78, "GBA-Bildschirm wird auf dem\nTouchscreen eingeblendet.") \
    X( 79, "Farbe wurde gespeichert.") \
    X( 80, "Kommentar wurde gespeichert.") \
    X( 81, "Datum wurde gespeichert.") \
    X( 82, "Spracheinstellung: Englisch") \
    X( 83, "Spracheinstellung: Französisch") \
    X( 84, "Spracheinstellung: Deutsch") \
    X( 85, "Spracheinstellung: Italienisch") \
    X( 86, "Spracheinstellung: Japanisch") \
    X( 87, "Systemstart ist auf Manuell\neingestellt.") \
    X( 88, "User-Name wurde gespeichert.") \
    X( 89, "Der Touchscreen wurde kalibriert.") \
    X( 90, "Spracheinstellung: Spanisch") \
    X( 91, "Uhrzeit wurde gespeichert.") \
    X( 92, "GBA-Bildschirm wird auf dem\nTopscreen eingeblendet.") \
    X( 93, "---------------------------------\n---------------------------------\n---------------------------------") \
    X( 94, "Alarm wurde eingestellt. Berühre den Touch-\nscreen oder drücke einen Knopf, um ihn zu\ndeaktivieren. {L}{R} deaktivieren den Alarm nicht.\n(Stelle die Lautstärke ein, falls nötig.)") \
    X( 95, "Der Alarm wurde aktiviert. Berühre den\nTouchscreen oder drücke einen Knopf,\num ihn zu deaktivieren. {L}{R} deaktivieren\nden Alarm nicht.") \
    X( 96, "Alarm ist um ●●:●● überschritten. Berühre\nden Touchscreen oder drücke einen Knopf,\num ihn zu deaktivieren. {L}{R} deaktivieren\nden Alarm nicht.") \
    X( 97, "-------------------------------------\n-------------------------------------\n-------------------------------------") \
    X( 98, "Stunde") \
    X( 99, "Minute") \
    X(100, "Touch-\nscreen") \
    X(101, "Top-\nscreen") \
    X(102, LANGUAGE_NAME_ENGLISH) \
    X(103, LANGUAGE_NAME_FRENCH) \
    X(104, LANGUAGE_NAME_GERMAN) \
    X(105, ITALIAN_OR_KOREAN(LANGUAGE_NAME_ITALIAN, LANGUAGE_NAME_KOREAN)) \
    X(106, JAPANESE_OR_CHINESE(LANGUAGE_NAME_JAPANESE, LANGUAGE_NAME_CHINESE)) \
    X(107, LANGUAGE_NAME_SPANISH) \
    X(108, "00:00") \
    X(109, "DD.MM.") \
    X(110, "Fr") \
    X(111, "Lade Software via DS-Download-Spiel\nherunter.") \
    X(112, "Weitere Einstellungen ändern.") \
    X(113, "Stelle ein, wie dein Nintendo DS-System\nstarten soll, wenn du es einschaltest.") \
    X(114, "Wähle den Bildschirm, den du für den\nGBA-Modus nutzen möchtest.") \
    X(115, "Wähle die gewünschte Sprache.") \
    X(116, "Gib User-Informationen ein.") \
    X(117, "Gib deinen Spitznamen ein.") \
    X(118, "Wähle deine Lieblingsfarbe.") \
    X(119, "Gib dein Geburtsdatum ein.") \
    X(120, "Gib eine persönliche Nachricht ein.") \
    X(121, "Kalibriere den Touchscreen.\nBerühre {TARGET} mit dem Touchpen.") \
    X(122, "Ändere deine Einstellungen. Wähle eine\nEinstellung, die du ändern möchtest.") \
    X(123, "Ändere Datum, Zeit und\nAlarmeinstellungen.") \
    X(124, "Gib das heutige Datum ein.") \
    X(125, "Gib die aktuelle Zeit ein.") \
    X(126, "Berühre ({ALARM}) zum Aktivieren des\nAlarms zur gewünschten Zeit.") \
    X(127, "---------------------------------\n---------------------------------") \
    X(128, "Mo") \
    X(129, "-------------") \
    X(130, "Sa") \
    X(131, "So") \
    X(132, "Do") \
    X(133, "DS-Download-Spiel") \
    X(134, "Optionen") \
    X(135, "Start-up") \
    X(136, "GBA-Modus") \
    X(137, "Sprache") \
    X(138, "User") \
    X(139, "User-Name") \
    X(140, "Farbe") \
    X(141, "Geburtsdatum") \
    X(142, "Kommentar") \
    X(143, "Touchscreen") \
    X(144, "Einstellungen") \
    X(145, "Uhr") \
    X(146, "Datum") \
    X(147, "Zeit") \
    X(148, "Alarm") \
    X(149, "－－－－－－－－－－－－－－－－－－－") \
    X(150, "Di") \
    X(151, "Mi") \
    X(152, "MM.YYYY") \
    X(153, "DD.MM.YYYY") \
    X(154, "Aktuelle Zeit") \
    X(155, "00:00:00") \
    X(156, "Verbleibende Zeit") \
    X(157, "Vergangene Zeit") \
    X(158, "-----------------") \
    X(159, "Alarmeinstellung") \
    X(160, "Abbruch") \
    X(161, "Bestätigen") \
    X(162, "Wähle die gewünschte Sprache.") \
    X(163, "Systemeinstellungen sind gelöscht.\nBitte berühre {TARGET}.")

#define SLOT2_MESSAGES(X) \
    X(164, "DS-Spiel starten (SLOT2).")

#include "bmg.h"
