#include "language_name.h"

#define BANK Messages_Spanish
#define MESSAGES(X) \
    X(  0, "Ya está calibrada la pantalla.\nDa un suave toque sobre las\nmarcas {TARGET} para comprobarlo.") \
    X(  1, "Pulsa el Botón {B} para cancelar.") \
    X(  2, "{X} Intentar de nuevo") \
    X(  3, "{A} Cerrar") \
    X(  4, "{A} Sí") \
    X(  5, "{B} No") \
    X(  6, "¡Felicidades!\n¡Hoy es el cumpleaños\nde ∩!") \
    X(  7, "∩ se ha ido\na la sala de chat ⊿.") \
    X(  8, "Entra en la sala ⊿: ∩") \
    X(  9, "Sale de la sala ⊿: ∩") \
    X( 10, "{PICTOCHAT}") \
    X( 11, "Sala de chat A") \
    X( 12, "Sala de chat B") \
    X( 13, "Sala de chat C") \
    X( 14, "Sala de chat D") \
    X( 15, "Elige la sala de chat en la que quieras entrar.") \
    X( 16, "Elige un color") \
    X( 17, "Cancelar") \
    X( 18, "Confirmar") \
    X( 19, "{X} Poner la alarma") \
    X( 20, "Hora") \
    X( 21, "Minuto") \
    X( 22, "Día") \
    X( 23, "Mes") \
    X( 24, "Cuando enciendas la consola,\naparecerá el menú superior.") \
    X( 25, "{AUTO} Modo automático") \
    X( 26, "Si hay una tarjeta DS o un cartucho\ninsertado al encender la consola,\naccederás enseguida al contenido.") \
    X( 27, "{MANUAL} Modo manual") \
    X( 28, "Día") \
    X( 29, "Mes") \
    X( 30, "Año") \
    X( 31, "{A} Confirmar") \
    X( 32, "{A} Añadir") \
    X( 33, "{A} Conectar") \
    X( 34, "{A} OK") \
    X( 35, "{A} Seleccionar") \
    X( 36, "－－－－－－－－") \
    X( 37, "{A} Sí") \
    X( 38, "{B} Cancelar") \
    X( 39, "{B} Cancelar") \
    X( 40, "{B} Borrar") \
    X( 41, "{B} No") \
    X( 42, "{B} Salir") \
    X( 43, "－－－－－－－－－") \
    X( 44, "PictoChat") \
    X( 45, "No se detecta ninguna\ntarjeta DS.") \
    X( 46, "ああああああああああああああ\nあ\nあ") \
    X( 47, "Jugar al juego de GBA.") \
    X( 48, "No se detecta ningún\ncartucho.") \
    X( 49, "Se ha detectado un\ncartucho con opción de DS.") \
    X( 50, "------------------------\n------------------------\n------------------------") \
    X( 51, "Configuración") \
    X( 52, "Descarga DS") \
    X( 53, "No") \
    X( 54, "Sí") \
    X( 55, "Acabas de quitar la alarma.") \
    X( 56, "¿Quieres quitar la alarma?") \
    X( 57, "¿Quieres poner la alarma a las ●●:●●?") \
    X( 58, "¿Quieres activar la función\nde vibración junto con la alarma?") \
    X( 59, "Se ha producido un error\nen la comunicación.\nVuelve a seleccionar una sala.") \
    X( 60, "La sala de chat ⊿ está llena.\nNo queda sitio para nadie más.") \
    X( 61, "Se ha producido un error\nen la comunicación.\nApaga la consola.") \
    X( 62, "Descargando los datos...") \
    X( 63, "Se ha cancelado\nla descarga de datos.") \
    X( 64, "Se ha alcanzado el número\nmáximo de participantes.\nNo es posible descargar los datos.") \
    X( 65, "Se han descargado los datos.") \
    X( 66, "Antes de comenzar, debes realizar\nla configuración. Toca la pantalla\ntáctil o pulsa cualquier botón.") \
    X( 67, "Confirma la configuración.\nToca la pantalla táctil\no pulsa cualquier botón.") \
    X( 68, "Si confirmas, los mensajes saldrán\nen español. ¿Estás de acuerdo?") \
    X( 69, "¿Quieres descargar los datos?") \
    X( 70, "¿Quieres continuar\ncon la comunicación?") \
    X( 71, "Se ha producido un error\nen la comunicación.\nNo se han podido descargar\nlos datos.") \
    X( 72, "¿Quieres apagar la consola?") \
    X( 73, "Para activar la nueva configuración,\ndebes reiniciar la consola.\n¿Quieres apagar la consola ahora?") \
    X( 74, "Buscando datos para\ndescargar...") \
    X( 75, "Acabas de guardar la alarma.") \
    X( 76, "El modo de inicio de la\nconsola será automático.") \
    X( 77, "Acabas de guardar\nla fecha de cumpleaños.") \
    X( 78, "La pantalla GBA quedará configurada\npor defecto como pantalla táctil.") \
    X( 79, "Acabas de guardar\nel color.") \
    X( 80, "Acabas de guardar el mensaje.") \
    X( 81, "Acabas de guardar la fecha.") \
    X( 82, "Los mensajes saldrán en inglés.") \
    X( 83, "Los mensajes saldrán en francés.") \
    X( 84, "Los mensajes saldrán en alemán.") \
    X( 85, "Los mensajes saldrán en italiano.") \
    X( 86, "Los mensajes saldrán en japonés.") \
    X( 87, "El modo de inicio de la\nconsola será manual.") \
    X( 88, "Acabas de guardar\nel nombre del usuario.") \
    X( 89, "Acabas de calibrar la pantalla táctil.") \
    X( 90, "Los mensajes saldrán en español.") \
    X( 91, "Acabas de guardar la hora.") \
    X( 92, "La pantalla GBA aparecerá por\ndefecto como pantalla superior.") \
    X( 93, "---------------------------------\n---------------------------------\n---------------------------------") \
    X( 94, "La alarma está puesta. Toca la pantalla\ntáctil o pulsa cualquier botón para quitarla.\nLos Botones {L} y {R} no sirven para quitarla.\n(Ajusta el volumen si es necesario.)") \
    X( 95, "Se ha activado la alarma.\nSi quieres quitarla, toca la pantalla\ntáctil o pulsa cualquier botón.\nLos Botones {L} y {R} no sirven para quitarla.") \
    X( 96, "La alarma ha sonado hace ●●:●●.\nSi quieres quitarla, toca la pantalla\ntáctil o pulsa cualquier botón.\nLos Botones {L} y {R} no sirven para quitarla.") \
    X( 97, "-------------------------------------\n-------------------------------------\n-------------------------------------") \
    X( 98, "Hora") \
    X( 99, "Minuto") \
    X(100, "Pantalla\ntáctil") \
    X(101, "Pantalla\nsuperior") \
    X(102, LANGUAGE_NAME_ENGLISH) \
    X(103, LANGUAGE_NAME_FRENCH) \
    X(104, LANGUAGE_NAME_GERMAN) \
    X(105, ITALIAN_OR_KOREAN(LANGUAGE_NAME_ITALIAN, LANGUAGE_NAME_KOREAN)) \
    X(106, JAPANESE_OR_CHINESE(LANGUAGE_NAME_JAPANESE, LANGUAGE_NAME_CHINESE)) \
    X(107, LANGUAGE_NAME_SPANISH) \
    X(108, "00:00") \
    X(109, "DD/MM") \
    X(110, "Vi") \
    X(111, "Descarga de datos mediante\ndescarga DS.") \
    X(112, "Aquí puedes cambiar otras opciones.") \
    X(113, "Selecciona el modo de inicio\nal encender la consola.") \
    X(114, "Selecciona la pantalla de inicio\npara el modo GBA.") \
    X(115, "Selecciona el idioma que quieras.") \
    X(116, "Escribe los datos del usuario.") \
    X(117, "Escribe un apodo.") \
    X(118, "Selecciona un color.") \
    X(119, "Escribe una fecha de cumpleaños.") \
    X(120, "Escribe algún mensaje.") \
    X(121, "Calibra la pantalla táctil dando un suave\ntoque en la marca {TARGET} con el lápiz táctil.") \
    X(122, "Aquí puedes cambiar la configuración de\nla consola. Elige lo que quieras cambiar.") \
    X(123, "Cambia la fecha, la hora y la alarma.") \
    X(124, "Pon la fecha de hoy.") \
    X(125, "Pon la consola en hora.") \
    X(126, "Da un golpecito sobre el icono\nde la alarma ({ALARM}) para ponerla.") \
    X(127, "---------------------------------\n---------------------------------") \
    X(128, "Lu") \
    X(129, "-------------") \
    X(130, "Sa") \
    X(131, "Do") \
    X(132, "Ju") \
    X(133, "Descarga DS") \
    X(134, "Opciones") \
    X(135, "Modo de inicio") \
    X(136, "Modo GBA") \
    X(137, "Idioma") \
    X(138, "Usuario") \
    X(139, "Nombre del usuario") \
    X(140, "Color") \
    X(141, "Cumpleaños") \
    X(142, "Mensaje") \
    X(143, "Pantalla táctil") \
    X(144, "Configuración") \
    X(145, "Reloj") \
    X(146, "Fecha") \
    X(147, "Hora") \
    X(148, "Alarma") \
    X(149, "－－－－－－－－－－－－－－－－－－－") \
    X(150, "Ma") \
    X(151, "Mi") \
    X(152, "MM/YYYY") \
    X(153, "DD/MM/YYYY") \
    X(154, "Hora actual") \
    X(155, "00:00:00") \
    X(156, "Tiempo restante") \
    X(157, "Ha sonado hace") \
    X(158, "-----------------") \
    X(159, "Hora de la alarma") \
    X(160, "Cancelar") \
    X(161, "Confirmar") \
    X(162, "Selecciona el idioma que quieras.") \
    X(163, "Se ha perdido la configuración.\nDa un suave toque sobre la marca {TARGET}.")

#define SLOT2_MESSAGES(X) \
    X(164, "Jugar en DS (SLOT2).")

#include "bmg.h"
