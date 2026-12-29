#include "language_name.h"

#define BANK Messages_French
#define MESSAGES(X) \
    X(  0, "Calibrage terminé. Touchez les\nmarques {TARGET} pour tester le calibrage.") \
    X(  1, "Appuyez sur {B} pour annuler.") \
    X(  2, "{X} Nouvel essai") \
    X(  3, "{A} Fermer") \
    X(  4, "{A} Oui") \
    X(  5, "{B} Non") \
    X(  6, "Joyeux anniversaire!\nC'est aujourd'hui\nl'anniversaire de ∩!") \
    X(  7, "∩ se rend dans\nla salle de chat ⊿.") \
    X(  8, "Entre {RIGHT}⊿ ∩") \
    X(  9, "Quitte {LEFT}⊿ ∩") \
    X( 10, "{PICTOCHAT}") \
    X( 11, "Salle de chat A") \
    X( 12, "Salle de chat B") \
    X( 13, "Salle de chat C") \
    X( 14, "Salle de chat D") \
    X( 15, "Veuillez choisir une salle de chat.") \
    X( 16, "Couleur") \
    X( 17, "Annuler") \
    X( 18, "Confirmer") \
    X( 19, "{X} Activer l'alarme") \
    X( 20, "Heure") \
    X( 21, "Minute") \
    X( 22, "Jour") \
    X( 23, "Mois") \
    X( 24, "Le menu principal apparaît\nautomatiquement quand\nvous allumez la console.") \
    X( 25, "{AUTO} Mode automatique") \
    X( 26, "Si une carte DS ou une cartouche de\njeu est insérée quand vous allumez,\nle jeu démarre automatiquement.") \
    X( 27, "{MANUAL} Mode manuel") \
    X( 28, "Jour") \
    X( 29, "Mois") \
    X( 30, "Année") \
    X( 31, "{A} Confirmer") \
    X( 32, "{A} Entrée") \
    X( 33, "{A} Joindre") \
    X( 34, "{A} OK") \
    X( 35, "{A} Sélectionner") \
    X( 36, "－－－－－－－－") \
    X( 37, "{A} Oui") \
    X( 38, "{B} Retour") \
    X( 39, "{B} Annuler") \
    X( 40, "{B} Effacer") \
    X( 41, "{B} Non") \
    X( 42, "{B} Quitter") \
    X( 43, "－－－－－－－－－") \
    X( 44, "PictoChat") \
    X( 45, "Aucune carte DS\nn'est insérée.") \
    X( 46, "ああああああああああああああ\nあ\nあ") \
    X( 47, "Démarrer le jeu GBA.") \
    X( 48, "Aucune cartouche de jeu\nn'est insérée.") \
    X( 49, "Il y a une cartouche\nd'option DS inséree.") \
    X( 50, "------------------------\n------------------------\n------------------------") \
    X( 51, "Paramètres") \
    X( 52, "Téléchargement DS") \
    X( 53, "Non") \
    X( 54, "Oui") \
    X( 55, "L'alarme a été désactivée.") \
    X( 56, "Voulez-vous désactiver l'alarme?") \
    X( 57, "Voulez-vous activer\nl'alarme pour qu'elle\nsonne à ●●:●●?") \
    X( 58, "Voulez-vous que la fonction\nvibration accompagne l'alarme?") \
    X( 59, "Erreur de transmission.\nRetour à la sélection de salle.") \
    X( 60, "16 personnes se trouvent déjà\ndans la salle ⊿. Vous ne pouvez\npas y entrer.") \
    X( 61, "Erreur de transmission.\nVeuillez éteindre la console.") \
    X( 62, "Téléchargement en cours...") \
    X( 63, "Le téléchargement a été annulé.") \
    X( 64, "Le nombre maximum de\nparticipants a été atteint.\nTéléchargement impossible.") \
    X( 65, "Téléchargement du logiciel réussi.") \
    X( 66, "Vous devez régler les paramètres\navant de commencer. Veuillez\ntoucher l'écran tactile ou appuyer\nsur un bouton.") \
    X( 67, "Veuillez confirmer vos paramètres.\nTouchez l'écran tactile ou appuyez\nsur un bouton.") \
    X( 68, "La langue par défaut sera\nle français. OK?") \
    X( 69, "Voulez-vous télécharger\nce logiciel?") \
    X( 70, "Reprendre la transmission?") \
    X( 71, "Erreur de transmission.\nLe téléchargement a échoué.") \
    X( 72, "Voulez-vous éteindre\nla console?") \
    X( 73, "Vous devez redémarrer pour que\nles nouveaux paramètres soient\npris en compte. Voulez-voulez\néteindre maintenant?") \
    X( 74, "Recherche de logiciels\nà télécharger en cours...") \
    X( 75, "L'alarme a été sauvegardée.") \
    X( 76, "Le démarrage est réglé\nsur automatique.") \
    X( 77, "La date d'anniversaire\na été sauvegardée.") \
    X( 78, "Le mode GBA s'affiche\nsur l'écran tactile.") \
    X( 79, "La couleur a été sauvegardée.") \
    X( 80, "Le message a été sauvegardé.") \
    X( 81, "La date a été sauvegardée.") \
    X( 82, "La langue est réglée sur anglais.") \
    X( 83, "La langue est réglée sur français.") \
    X( 84, "La langue est réglée sur allemand.") \
    X( 85, "La langue est réglée sur italien.") \
    X( 86, "") \
    X( 87, "Le démarrage est réglé sur manuel.") \
    X( 88, "Le nom de l'utilisateur\na été sauvegardé.") \
    X( 89, "L'écran tactile a été calibré.") \
    X( 90, "La langue est réglée sur espagnol.") \
    X( 91, "L'heure a été sauvegardée.") \
    X( 92, "Le mode GBA s'affiche\nsur l'écran supérieur.") \
    X( 93, "---------------------------------\n---------------------------------\n---------------------------------") \
    X( 94, "L'alarme est activée. Touchez l'écran tactile\nou appuyez sur un bouton pour la\ndésactiver. {L}{R} ne peuvent pas la désactiver. \n(Ajustez le volume si nécessaire.)") \
    X( 95, "Pour éteindre la sonnerie de\nl'alarme, touchez l'écran tactile\nou appuyez sur un bouton.") \
    X( 96, "L'alarme est passée depuis ●●:●●. Pour\ndésactiver l'alarme, touchez l'écran\ntactile ou appuyez sur un bouton.") \
    X( 97, "-------------------------------------\n-------------------------------------\n-------------------------------------") \
    X( 98, "Heure") \
    X( 99, "Minute") \
    X(100, "Ecran tactile") \
    X(101, "Ecran supérieur") \
    X(102, LANGUAGE_NAME_ENGLISH) \
    X(103, LANGUAGE_NAME_FRENCH) \
    X(104, LANGUAGE_NAME_GERMAN) \
    X(105, ITALIAN_OR_KOREAN(LANGUAGE_NAME_ITALIAN, LANGUAGE_NAME_KOREAN)) \
    X(106, JAPANESE_OR_CHINESE(LANGUAGE_NAME_JAPANESE, LANGUAGE_NAME_CHINESE)) \
    X(107, LANGUAGE_NAME_SPANISH) \
    X(108, "00:00") \
    X(109, "DD/MM") \
    X(110, "Ve") \
    X(111, "Télécharger un logiciel\nvia le téléchargement DS.") \
    X(112, "Changer d'autres paramètres.") \
    X(113, "Choisissez le type de démarrage\nlorsque vous allumez la console.") \
    X(114, "Choisissez l'écran que vous voulez\nutiliser en démarrant le mode GBA.") \
    X(115, "Sélectionnez la langue que\nvous voulez utiliser.") \
    X(116, "Entrer les informations\nsur l'utilisateur.") \
    X(117, "Entrez votre surnom.") \
    X(118, "Sélectionnez votre\ncouleur favorite.") \
    X(119, "Entrez votre date d'anniversaire.") \
    X(120, "Entrez un message personnel.") \
    X(121, "Pour calibrer l'écran tactile, veuillez\npointer la marque {TARGET} avec le stylet.") \
    X(122, "Changer les paramètres. Choisissez\nle paramètre à modifier.") \
    X(123, "Changer la date, l'heure et l'alarme.") \
    X(124, "Entrez la date d'aujourd'hui.") \
    X(125, "Réglez l'heure.") \
    X(126, "Pointez l'icône de l'alarme ({ALARM}) pour\nla faire sonner à l'heure choisie.") \
    X(127, "---------------------------------\n---------------------------------") \
    X(128, "Lu") \
    X(129, "-------------") \
    X(130, "Sa") \
    X(131, "Di") \
    X(132, "Je") \
    X(133, "Téléchargement DS") \
    X(134, "Options") \
    X(135, "Démarrage") \
    X(136, "Mode GBA") \
    X(137, "Langue") \
    X(138, "Utilisateur") \
    X(139, "Nom de l'utilisateur") \
    X(140, "Couleur") \
    X(141, "Anniversaire") \
    X(142, "Message") \
    X(143, "Ecran tactile") \
    X(144, "Paramètres") \
    X(145, "Horloge") \
    X(146, "Date") \
    X(147, "Heure") \
    X(148, "Alarme") \
    X(149, "－－－－－－－－－－－－－－－－－－－") \
    X(150, "Ma") \
    X(151, "Me") \
    X(152, "MM/YYYY") \
    X(153, "DD/MM/YYYY") \
    X(154, "Heure") \
    X(155, "00:00:00") \
    X(156, "Temps restant:") \
    X(157, "Temps écoulé:") \
    X(158, "-----------------") \
    X(159, "Alarme") \
    X(160, "Annuler") \
    X(161, "Confirmer") \
    X(162, "Sélectionnez la langue à utiliser.") \
    X(163, "Les paramètres ont été perdus. \nPointez la marque {TARGET}.")

#define SLOT2_MESSAGES(X) \
    X(164, "Lancer le jeu DS (SLOT2).")

#include "bmg.h"
