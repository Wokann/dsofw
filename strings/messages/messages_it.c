#if FW_REGION != KOR || defined(EXTEND_8_LANGUAGES)
#include "language_name.h"

#define BANK Messages_Italian
#define MESSAGES(X) \
    X(  0, "Calibrazione completata. Puoi\ntestarla toccando le icone {TARGET}.") \
    X(  1, "Premi {B} per annullare.") \
    X(  2, "{X} Ripeti") \
    X(  3, "{A} Chiudi") \
    X(  4, "{A} Sì") \
    X(  5, "{B} No") \
    X(  6, "Tanti auguri!\nOggi è il compleanno di ∩!") \
    X(  7, "∩ ha cambiato stanza.\nOra è nella stanza ⊿.") \
    X(  8, "Entra nella stanza ⊿: ∩") \
    X(  9, "Esce dalla stanza ⊿: ∩") \
    X( 10, "{PICTOCHAT}") \
    X( 11, "Stanza A") \
    X( 12, "Stanza B") \
    X( 13, "Stanza C") \
    X( 14, "Stanza D") \
    X( 15, "Scegli la stanza in cui vuoi chattare.") \
    X( 16, "Scegli colore") \
    X( 17, "Annulla") \
    X( 18, "Conferma") \
    X( 19, "{X} Attiva la sveglia") \
    X( 20, "Ore") \
    X( 21, "Minuti") \
    X( 22, "Giorno") \
    X( 23, "Mese") \
    X( 24, "Quando accendi la console\nappare automaticamente il\nmenu di sistema.") \
    X( 25, "{AUTO} Modalità automatica") \
    X( 26, "Se accendi la console con una scheda DS\no una cassetta di gioco inserita, inizia\nautomaticamente il gioco.") \
    X( 27, "{MANUAL} Modalità manuale") \
    X( 28, "Giorno") \
    X( 29, "Mese") \
    X( 30, "Anno") \
    X( 31, "{A} Conferma") \
    X( 32, "{A} Inserisci") \
    X( 33, "{A} Seleziona") \
    X( 34, "{A} OK") \
    X( 35, "{A} Seleziona") \
    X( 36, "－－－－－－－－") \
    X( 37, "{A} Sì") \
    X( 38, "{B} Indietro") \
    X( 39, "{B} Annulla") \
    X( 40, "{B} Cancella") \
    X( 41, "{B} No") \
    X( 42, "{B} Esci") \
    X( 43, "－－－－－－－－－") \
    X( 44, "PictoChat") \
    X( 45, "Non è inserita alcuna\nscheda DS.") \
    X( 46, "ああああああああああああああ\nあ\nあ") \
    X( 47, "Avvia gioco GBA.") \
    X( 48, "Non è inserita alcuna\ncassetta di gioco.") \
    X( 49, "È inserita una cassetta\nopzioni DS.") \
    X( 50, "------------------------\n------------------------\n------------------------") \
    X( 51, "Impostazioni") \
    X( 52, "Download DS") \
    X( 53, "No") \
    X( 54, "Sì") \
    X( 55, "La sveglia è stata disattivata.") \
    X( 56, "Vuoi disattivare la sveglia?") \
    X( 57, "La sveglia suonerà a\nquest'ora: ●●:●●.\nVa bene?") \
    X( 58, "Vuoi attivare la funzione di\nvibrazione insieme alla sveglia?") \
    X( 59, "Errore di trasmissione.\nRitorna alla selezione stanze.") \
    X( 60, "La stanza ⊿ è piena.\nNon puoi entrarci.") \
    X( 61, "Errore di trasmissione.\nSpegni la console.") \
    X( 62, "Download in corso.") \
    X( 63, "Il download è stato annullato.") \
    X( 64, "È stato raggiunto il numero massimo\ndi partecipanti. Impossibile\neffettuare il download.") \
    X( 65, "Il download del software è\ncompletato.") \
    X( 66, "Prima di tutto devi configurare le\nimpostazioni di sistema. Tocca il\ntouch screen o premi un pulsante.") \
    X( 67, "Controlla le impostazioni di sistema.\nTocca il touch screen o premi un\npulsante.") \
    X( 68, "La lingua impostata diventerà\nl'italiano.\nConfermi la selezione?") \
    X( 69, "Vuoi scaricare questo software?") \
    X( 70, "Ristabilire la comunicazione?") \
    X( 71, "Errore di trasmissione.\nDownload non completato.") \
    X( 72, "La console si spegnerà.\nVa bene?") \
    X( 73, "Le nuove impostazioni si attiveranno\nsoltanto alla riaccensione della\nconsole. Vuoi spegnerla adesso?") \
    X( 74, "Ricerca di software da\nscaricare in corso.") \
    X( 75, "L'ora della sveglia è stata salvata.") \
    X( 76, "Ora la modalità di avvio è\nimpostata su \"automatica\".") \
    X( 77, "Il compleanno è stato salvato.") \
    X( 78, "Ora lo schermo della modalità GBA\nè il touch screen.") \
    X( 79, "Il colore è stato salvato.") \
    X( 80, "Il messaggio è stato salvato.") \
    X( 81, "La data è stata salvata.") \
    X( 82, "Lingua impostata: inglese.") \
    X( 83, "Lingua impostata: francese.") \
    X( 84, "Lingua impostata: tedesco.") \
    X( 85, "Lingua impostata: italiano.") \
    X( 86, "") \
    X( 87, "Ora la modalità di avvio\nè impostata su \"manuale\".") \
    X( 88, "Il nome utente è stato salvato.") \
    X( 89, "Il touch screen è stato calibrato.") \
    X( 90, "Lingua impostata: spagnolo.") \
    X( 91, "L'ora è stata salvata.") \
    X( 92, "Ora lo schermo della modalità GBA\nè lo schermo superiore.") \
    X( 93, "---------------------------------\n---------------------------------\n---------------------------------") \
    X( 94, "La sveglia è attivata. Per disattivarla,\ntocca il touch screen o premi un pulsante.\nNon puoi disattivarla premendo {L} o {R}.\nSe necessario, regola il volume.") \
    X( 95, "È scattata la sveglia! Per disattivarla,\ntocca il touch screen o premi un pulsante.\nNon puoi disattivarla premendo {L} o {R}.") \
    X( 96, "Tempo trascorso da quando è scattata la\nsveglia: ●●:●●. Per disattivarla, tocca il touch\nscreen o premi un pulsante.\nNon puoi disattivarla premendo {L} o {R}.") \
    X( 97, "-------------------------------------\n-------------------------------------\n-------------------------------------") \
    X( 98, "Ore") \
    X( 99, "Minuti") \
    X(100, "Touch\nscreen") \
    X(101, "Schermo\nsuperiore") \
    X(102, LANGUAGE_NAME_ENGLISH) \
    X(103, LANGUAGE_NAME_FRENCH) \
    X(104, LANGUAGE_NAME_GERMAN) \
    X(105, LANGUAGE_NAME_ITALIAN) \
    X(106, JAPANESE_OR_CHINESE(LANGUAGE_NAME_JAPANESE, LANGUAGE_NAME_CHINESE)) \
    X(107, LANGUAGE_NAME_SPANISH) \
    X(108, "00:00") \
    X(109, "DD/MM") \
    X(110, "Ve") \
    X(111, "Scarica software tramite il download DS.") \
    X(112, "Scegli la lingua, la modalità di avvio e lo\nschermo della modalità GBA.") \
    X(113, "Scegli la modalità in cui si presenta\nla console all'accensione.") \
    X(114, "Scegli lo schermo che vuoi utilizzare\nquando ti trovi in modalità GBA.") \
    X(115, "Imposta la lingua del sistema.") \
    X(116, "Inserisci i tuoi dati personali.") \
    X(117, "Inserisci il tuo soprannome.") \
    X(118, "Seleziona il colore che preferisci.") \
    X(119, "Inserisci la data del tuo compleanno.") \
    X(120, "Inserisci un messaggio personale.") \
    X(121, "Calibra il touch screen. Tocca {TARGET} sullo\nschermo con lo stilo.") \
    X(122, "Qui puoi cambiare le impostazioni.\nScegli l'impostazione da modificare.") \
    X(123, "Imposta la data, l'ora e la sveglia.") \
    X(124, "Inserisci la data di oggi.") \
    X(125, "Inserisci l'ora attuale.") \
    X(126, "Tocca l'icona della sveglia ({ALARM}) per\nfarla suonare all'ora impostata.") \
    X(127, "---------------------------------\n---------------------------------") \
    X(128, "Lu") \
    X(129, "-------------") \
    X(130, "Sa") \
    X(131, "Do") \
    X(132, "Gi") \
    X(133, "Download DS") \
    X(134, "Opzioni") \
    X(135, "Modalità di avvio") \
    X(136, "Modalità GBA") \
    X(137, "Lingua") \
    X(138, "Scheda personale") \
    X(139, "Nome utente") \
    X(140, "Colore") \
    X(141, "Compleanno") \
    X(142, "Messaggio") \
    X(143, "Touch screen") \
    X(144, "Impostazioni") \
    X(145, "Orologio") \
    X(146, "Data") \
    X(147, "Ora") \
    X(148, "Sveglia") \
    X(149, "－－－－－－－－－－－－－－－－－－－") \
    X(150, "Ma") \
    X(151, "Me") \
    X(152, "MM/YYYY") \
    X(153, "DD/MM/YYYY") \
    X(154, "Ora attuale") \
    X(155, "00:00:00") \
    X(156, "Tempo restante:") \
    X(157, "Tempo trascorso:") \
    X(158, "-----------------") \
    X(159, "Sveglia") \
    X(160, "Annulla") \
    X(161, "Conferma") \
    X(162, "Seleziona la lingua del sistema.") \
    X(163, "Le impostazioni di sistema sono state perdute.\nTocca {TARGET}.")

#define SLOT2_MESSAGES(X) \
    X(164, "Avvia gioco DS (SLOT2).")

#include "bmg.h"
#endif
