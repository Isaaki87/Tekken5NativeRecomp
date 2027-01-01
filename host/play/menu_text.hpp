// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The configuration menu in the five languages of Tekken 5 PAL. The menu is written in Spanish; every text is turned
// into the chosen language when it is drawn, so the language changes at once when the player changes it. A text that
// is not in the table (a file name, a number) is drawn as it is. Labels stay under 27 characters (value column) and
// help texts under two lines of 76: the menu's font is 8 x 8.
#pragma once

#include "region/edition.hpp"

#include <array>
#include <string>
#include <unordered_map>

#include "cheats_text.hpp"

namespace t5::play {

inline int menu_language_index(const std::string &code) {
    return code == "en" ? 0 : code == "fr" ? 1 : code == "de" ? 2 : code == "it" ? 3 : -1;  // -1: Spanish, the source
}

inline const std::unordered_map<std::string, std::array<const char *, 4>> &menu_table() {
    // es -> en, fr, de, it
    static const std::unordered_map<std::string, std::array<const char *, 4>> table = {
        {"PREPARANDO EL COMBATE...", {"PREPARING THE MATCH...", "PREPARATION DU MATCH...", "KAMPF WIRD VORBEREITET...", "PREPARAZIONE INCONTRO..."}},
        {"REPITE PARA SALIR DEL ONLINE", {"AGAIN TO LEAVE THE MATCH", "ENCORE POUR QUITTER", "NOCHMAL ZUM VERLASSEN", "DI NUOVO PER USCIRE"}},
        {"ESPERANDO AL OTRO JUGADOR...", {"WAITING FOR THE OTHER PLAYER...", "EN ATTENTE DE L'AUTRE JOUEUR...", "WARTEN AUF DEN GEGNER...", "IN ATTESA DELL'AVVERSARIO..."}},
        {"ESTABLE", {"STABLE", "STABLE", "STABIL", "STABILE"}},
        {"IRREGULAR", {"IRREGULAR", "IRREGULIER", "SCHWANKEND", "IRREGOLARE"}},
        {"MALA", {"BAD", "MAUVAIS", "SCHLECHT", "CATTIVA"}},
        {"RETARDO ", {"DELAY ", "RETARD ", "VERZOEGERUNG ", "RITARDO "}},
        {"teclado", {"keyboard", "clavier", "Tastatur", "tastiera"}},
        {"sin mando (o pulsa una de sus teclas)", {"no controller (or press one of its keys)", "pas de manette (ou appuyez sur une touche)", "kein Controller (oder eine Taste drücken)", "nessun controller (o premi un suo tasto)"}},
        {"Se completó el último guardado, que había quedado interrumpido.", {"The last save, which had been interrupted, was completed.", "La dernière sauvegarde, interrompue, a été terminée.", "Das letzte, unterbrochene Speichern wurde abgeschlossen.", "L'ultimo salvataggio, interrotto, è stato completato."}},
        {"La tarjeta de memoria está dañada y no hay copia de seguridad válida. No se ha tocado el fichero.", {"The memory card is damaged and there is no valid backup. The file was not touched.", "La carte mémoire est endommagée et aucune sauvegarde n'est valide. Le fichier n'a pas été modifié.", "Die Memory Card ist beschädigt und es gibt keine gültige Sicherung. Die Datei wurde nicht verändert.", "La memory card è danneggiata e non c'è un backup valido. Il file non è stato toccato."}},
        {"La tarjeta de memoria está dañada y no se puede apartar para usar la copia de seguridad.", {"The memory card is damaged and cannot be moved aside to use the backup.", "La carte mémoire est endommagée et ne peut pas être mise de côté pour utiliser la sauvegarde.", "Die Memory Card ist beschädigt und kann nicht beiseitegelegt werden, um die Sicherung zu nutzen.", "La memory card è danneggiata e non può essere spostata per usare il backup."}},
        {"No se pudo recuperar la tarjeta de memoria desde la copia de seguridad.", {"The memory card could not be restored from the backup.", "La carte mémoire n'a pas pu être restaurée depuis la sauvegarde.", "Die Memory Card konnte nicht aus der Sicherung wiederhergestellt werden.", "Impossibile ripristinare la memory card dal backup."}},
        {"Tarjeta de memoria recuperada de la copia de seguridad.", {"Memory card restored from the backup.", "Carte mémoire restaurée depuis la sauvegarde.", "Memory Card aus der Sicherung wiederhergestellt.", "Memory card ripristinata dal backup."}},
        {"Arriba", {"Up", "Haut", "Oben", "Su"}},
        {"Derecha", {"Right", "Droite", "Rechts", "Destra"}},
        {"Abajo", {"Down", "Bas", "Unten", "Giù"}},
        {"Izquierda", {"Left", "Gauche", "Links", "Sinistra"}},
        {"Triángulo", {"Triangle", "Triangle", "Dreieck", "Triangolo"}},
        {"Círculo", {"Circle", "Rond", "Kreis", "Cerchio"}},
        {"Cruz", {"Cross", "Croix", "Kreuz", "Croce"}},
        {"Cuadrado", {"Square", "Carré", "Quadrat", "Quadrato"}},
        {"Sí", {"Yes", "Oui", "Ja", "Sì"}},
        {"No", {"No", "Non", "Nein", "No"}},
        {"Volver", {"Back", "Retour", "Zurück", "Indietro"}},
        {"VOLVER AL JUEGO", {"BACK TO THE GAME", "RETOUR AU JEU", "ZURÜCK ZUM SPIEL", "TORNA AL GIOCO"}},
        {"JUGAR", {"PLAY", "JOUER", "SPIELEN", "GIOCA"}},
        {"Guarda la configuración y sigue la partida.", {"Saves the settings and goes on with the game.", "Enregistre les réglages et reprend la partie.", "Speichert die Einstellungen und setzt das Spiel fort.", "Salva le impostazioni e riprende la partita."}},
        {"Guarda la configuración y empieza.", {"Saves the settings and starts.", "Enregistre les réglages et démarre.", "Speichert die Einstellungen und startet.", "Salva le impostazioni e avvia."}},
        {"Comprobando el disco...", {"Checking the disc...", "Vérification du disque...", "Disc wird geprüft...", "Verifica del disco..."}},
        {"Antes hay que elegir un disco compatible.", {"Choose a supported disc first.", "Choisissez d'abord un disque compatible.", "Wähle zuerst eine unterstützte Disc.", "Scegli prima un disco compatibile."}},
        {"REINICIAR EL JUEGO", {"RESTART THE GAME", "REDEMARRER LE JEU", "SPIEL NEU STARTEN", "RIAVVIA IL GIOCO"}},
        {"Aplica los cambios pendientes. Se pierde la partida en curso; lo guardado en la tarjeta no.", {"Applies pending changes. The match in progress is lost; what the card holds is not.", "Applique les changements. La partie en cours est perdue, pas la carte mémoire.", "Wendet offene Änderungen an. Das laufende Match geht verloren, die Karte nicht.", "Applica le modifiche. La partita in corso si perde; la memory card no."}},
        {"hay cambios pendientes", {"changes pending", "changements en attente", "Änderungen offen", "modifiche in sospeso"}},
        {"El disco elegido no es válido.", {"The chosen disc is not valid.", "Le disque choisi n'est pas valide.", "Die gewählte Disc ist ungültig.", "Il disco scelto non è valido."}},
        {"Disco (ISO)", {"Disc (ISO)", "Disque (ISO)", "Disc (ISO)", "Disco (ISO)"}},
        {"Elegir la imagen de tu propio disco, " T5_EDITION_NAME ". Nunca se modifica.", {"Choose the image of your own " T5_EDITION_NAME " disc. It is never modified.", "Choisir l'image de votre propre disque " T5_EDITION_NAME ". Jamais modifiée.", "Image deiner eigenen " T5_EDITION_DISC_DE " wählen. Sie wird nie verändert.", "Scegli l'immagine del tuo disco " T5_EDITION_NAME ". Non viene mai modificata."}},
        {"(elegir)", {"(choose)", "(choisir)", "(wählen)", "(scegli)"}},
        {"Perfil gráfico", {"Graphics profile", "Profil graphique", "Grafikprofil", "Profilo grafico"}},
        {"Ahorro: x1 a 720p. Equilibrado: x2 a 1080p. Calidad: x3 a 1080p con nitidez. Puntos de partida.", {"Saver: x1 at 720p. Balanced: x2 at 1080p. Quality: x3 at 1080p, sharpened. Starting points.", "Éco : x1 en 720p. Équilibré : x2 en 1080p. Qualité : x3 en 1080p, netteté. Points de départ.", "Sparen: x1 bei 720p. Ausgewogen: x2 bei 1080p. Qualität: x3 bei 1080p, scharf. Ausgangspunkte.", "Risparmio: x1 a 720p. Bilanciato: x2 a 1080p. Qualità: x3 a 1080p, nitido. Punti di partenza."}},
        {"Personalizado", {"Custom", "Personnalisé", "Eigene", "Personalizzato"}},
        {"Ahorro", {"Saver", "Éco", "Sparen", "Risparmio"}},
        {"Equilibrado", {"Balanced", "Équilibré", "Ausgewogen", "Bilanciato"}},
        {"Calidad", {"Quality", "Qualité", "Qualität", "Qualità"}},
        {"Modo de vídeo", {"Video mode", "Mode vidéo", "Videomodus", "Modalità video"}},
        {"Progresivo 525p, 60 Hz", {"Progressive 525p, 60 Hz", "Progressif 525p, 60 Hz", "Progressiv 525p, 60 Hz", "Progressivo 525p, 60 Hz"}},
#ifdef T5_EDITION_US
        {"Los dos son del propio Tekken 5. Necesita reiniciar el juego.", {"Both are Tekken 5's own. Needs a game restart.", "Les deux sont ceux de Tekken 5. Nécessite de relancer le jeu.", "Beide stammen von Tekken 5 selbst. Neustart des Spiels nötig.", "Entrambe sono di Tekken 5. Richiede il riavvio del gioco."}},
#endif
        {"Los tres son del propio Tekken 5. No existe progresivo a 50 Hz. Necesita reiniciar el juego.", {"All three are Tekken 5's own. There is no 50 Hz progressive. Needs a game restart.", "Les trois sont ceux de Tekken 5. Pas de progressif 50 Hz. Redémarrage du jeu requis.", "Alle drei stammen aus Tekken 5. Kein 50-Hz-Progressiv. Spiel-Neustart nötig.", "Tutte e tre sono di Tekken 5. Niente progressivo a 50 Hz. Serve riavviare il gioco."}},
        {"Imagen y pantalla", {"Picture and display", "Image et écran", "Bild und Anzeige", "Immagine e schermo"}},
        {"Pantalla completa, resoluciones, escalado, nitidez y formato.", {"Full screen, resolutions, scaling, sharpness and aspect.", "Plein écran, résolutions, mise à l'échelle, netteté et format.", "Vollbild, Auflösungen, Skalierung, Schärfe und Format.", "Schermo intero, risoluzioni, scalatura, nitidezza e formato."}},
        {"Sonido y mando", {"Sound and controller", "Son et manette", "Ton und Controller", "Audio e controller"}},
        {"Volumen, vibración y zona muerta.", {"Volume, vibration and dead zone.", "Volume, vibration et zone morte.", "Lautstärke, Vibration und Totzone.", "Volume, vibrazione e zona morta."}},
        {"Controles del jugador 2", {"Player 2 controls", "Commandes joueur 2", "Steuerung Spieler 2", "Comandi giocatore 2"}},
        {"Controles del jugador 1", {"Player 1 controls", "Commandes joueur 1", "Steuerung Spieler 1", "Comandi giocatore 1"}},
        {"Ver y cambiar los botones.", {"See and change the buttons.", "Voir et changer les boutons.", "Tasten ansehen und ändern.", "Vedi e cambia i pulsanti."}},
        {"Sistema y diagnóstico", {"System and diagnostics", "Système et diagnostic", "System und Diagnose", "Sistema e diagnostica"}},
        {"Monitor de rendimiento, instrucciones, idioma, arranque y tarjeta.", {"Performance monitor, instructions, language, start-up and card.", "Moniteur, instructions, langue, démarrage et carte mémoire.", "Leistungsmonitor, Befehlssatz, Sprache, Start und Karte.", "Monitor, istruzioni, lingua, avvio e memory card."}},
        {"SALIR DEL JUEGO", {"QUIT THE GAME", "QUITTER LE JEU", "SPIEL BEENDEN", "ESCI DAL GIOCO"}},
        {"SALIR", {"QUIT", "QUITTER", "BEENDEN", "ESCI"}},
        {"Cierra Tekken 5. Espera a que termine de guardarse la tarjeta.", {"Closes Tekken 5. Waits until the memory card has been saved.", "Ferme Tekken 5. Attend la fin de l'enregistrement de la carte.", "Schließt Tekken 5. Wartet, bis die Karte gespeichert ist.", "Chiude Tekken 5. Attende il salvataggio della memory card."}},
        {"Pantalla", {"Display", "Affichage", "Anzeige", "Schermo"}},
        {"Completa", {"Full screen", "Plein écran", "Vollbild", "Intero"}},
        {"Completa sin cambiar de modo", {"Full screen, desktop mode", "Plein écran sans changer", "Vollbild ohne Moduswechsel", "Intero senza cambiare modo"}},
        {"Ventana", {"Window", "Fenêtre", "Fenster", "Finestra"}},
        {"Completa usa la resolución de salida. La segunda deja el escritorio como está. F11 cambia en el juego.", {"Full screen uses the output resolution. The second keeps the desktop. F11 switches in game.", "Plein écran utilise la sortie. Le second garde le bureau. F11 bascule en jeu.", "Vollbild nutzt die Ausgabeauflösung. Das zweite lässt den Desktop. F11 wechselt im Spiel.", "Intero usa la risoluzione di uscita. Il secondo lascia il desktop. F11 cambia in gioco."}},
        {"Resolución de salida", {"Output resolution", "Résolution de sortie", "Ausgabeauflösung", "Risoluzione di uscita"}},
        {"La de la pantalla", {"The display's", "Celle de l'écran", "Die des Bildschirms", "Quella dello schermo"}},
        {"La de la pantalla o la ventana. Si la pantalla no tiene ese modo, se usa el suyo.", {"Of the display or the window. If the display lacks that mode, its own is used.", "De l'écran ou de la fenêtre. Sinon, celle de l'écran est utilisée.", "Des Bildschirms oder Fensters. Fehlt der Modus, wird der eigene genutzt.", "Dello schermo o della finestra. Se manca quel modo, si usa il suo."}},
        {"Resolución interna", {"Internal resolution", "Résolution interne", "Interne Auflösung", "Risoluzione interna"}},
        {"Veces la de PS2 (640x448). Independiente de la salida. Necesita reiniciar el juego.", {"Times the PS2's (640x448). Independent of the output. Needs a game restart.", "Fois celle de la PS2 (640x448). Indépendante de la sortie. Redémarrage requis.", "Vielfaches der PS2 (640x448). Unabhängig von der Ausgabe. Neustart nötig.", "Volte quella PS2 (640x448). Indipendente dall'uscita. Serve riavviare."}},
        {"Medidas del renderizador", {"Renderer measures", "Mesures du rendu", "Renderer-Messwerte", "Misure del renderer"}},
        {"IronProfile: una línea de medidas por segundo en user/logs. Apagado no cuesta nada. Necesita reiniciar el juego.", {"IronProfile: one line of measures a second in user/logs. Off, it costs nothing. Needs a game restart.", "IronProfile : une ligne de mesures par seconde dans user/logs. Éteint, ne coûte rien. Redémarrage requis.", "IronProfile: eine Zeile Messwerte pro Sekunde in user/logs. Aus kostet es nichts. Neustart nötig.", "IronProfile: una riga di misure al secondo in user/logs. Spento non costa nulla. Serve riavviare."}},
        {"API gráfica", {"Graphics API", "API graphique", "Grafik-API", "API grafica"}},
        {"Automática: Vulkan, luego DirectX 12, luego 11, según lo que tenga la tarjeta. Las tres dan la misma imagen. Necesita reiniciar el juego.", {"Automatic: Vulkan, then DirectX 12, then 11, by what the card has. All three give the same picture. Needs a game restart.", "Automatique : Vulkan, puis DirectX 12, puis 11, selon la carte. Les trois donnent la même image. Redémarrage requis.", "Automatisch: Vulkan, dann DirectX 12, dann 11, je nach Karte. Alle drei zeigen dasselbe Bild. Neustart nötig.", "Automatica: Vulkan, poi DirectX 12, poi 11, secondo la scheda. Le tre danno la stessa immagine. Serve riavviare."}},
        {"1,25x", {"1.25x", "1,25x", "1,25x", "1,25x"}},
        {"1,5x", {"1.5x", "1,5x", "1,5x", "1,5x"}},
        {"1,75x", {"1.75x", "1,75x", "1,75x", "1,75x"}},
        {"Escalado a la pantalla", {"Scaling to the display", "Mise à l'échelle", "Skalierung", "Scalatura allo schermo"}},
        {"Bilineal", {"Bilinear", "Bilinéaire", "Bilinear", "Bilineare"}},
        {"Bilineal: el más ligero. FSR 1 y Lanczos: bordes más definidos, más trabajo para la gráfica. Necesita reiniciar el juego.", {"Bilinear: the lightest. FSR 1 and Lanczos: crisper edges, more work for the GPU. Needs a game restart.", "Bilinéaire : le plus léger. FSR 1 et Lanczos : bords plus nets, plus de travail GPU. Redémarrage requis.", "Bilinear: am leichtesten. FSR 1 und Lanczos: schärfere Kanten, mehr GPU-Arbeit. Neustart nötig.", "Bilineare: il più leggero. FSR 1 e Lanczos: bordi più nitidi, più lavoro GPU. Serve riavviare."}},
        {"Nitidez", {"Sharpness", "Netteté", "Schärfe", "Nitidezza"}},
        {"Suave", {"Soft", "Douce", "Leicht", "Leggera"}},
        {"Media", {"Medium", "Moyenne", "Mittel", "Media"}},
        {"Fuerte", {"Strong", "Forte", "Stark", "Forte"}},
        {"Realce RCAS de FSR. No actúa con el escalado bilineal. Necesita reiniciar el juego.", {"FSR's RCAS sharpening. Not with bilinear scaling. Needs a game restart.", "Netteté RCAS de FSR. Sans effet en bilinéaire. Redémarrage requis.", "RCAS-Schärfung von FSR. Nicht bei bilinear. Neustart nötig.", "Nitidezza RCAS di FSR. Non con la bilineare. Serve riavviare."}},
        {"Suavizado de bordes", {"Edge smoothing", "Lissage des bords", "Kantenglättung", "Antialiasing"}},
        {"FXAA. Suaviza también un poco los textos. Necesita reiniciar el juego.", {"FXAA. Also softens texts a little. Needs a game restart.", "FXAA. Adoucit aussi un peu les textes. Redémarrage requis.", "FXAA. Glättet auch Texte etwas. Neustart nötig.", "FXAA. Ammorbidisce un po' anche i testi. Serve riavviare."}},
        {"Formato de imagen", {"Aspect ratio", "Format d'image", "Bildformat", "Formato immagine"}},
        {"Llenar la pantalla", {"Fill the screen", "Remplir l'écran", "Bildschirm füllen", "Riempi lo schermo"}},
                {"La consola recibe el formato al arrancar. Si el juego conserva otro ajuste, revisa PANORÁMICO en AJUSTES DE PANTALLA.", {"The console gets the format at start-up. If the game keeps another setting, check SCREEN RATIO in DISPLAY SETTINGS.", "La console reçoit le format au démarrage. Si le jeu garde un autre réglage, vérifiez le format dans OPTIONS VIDÉO.", "Die Konsole erhält das Format beim Start. Behält das Spiel eine andere Einstellung, prüfe das Bildformat im Spielmenü.", "La console riceve il formato all'avvio. Se il gioco ne mantiene un altro, controlla il formato nelle opzioni video."}},
        {"Presentación", {"Presentation", "Présentation", "Darstellung", "Presentazione"}},
        {"Sin cortes, sin esperas", {"No tearing, no waiting", "Sans déchirure ni attente", "Ohne Risse, ohne Warten", "Senza tearing né attese"}},
        {"Con sincronía vertical", {"Vertical sync", "Synchro verticale", "Vertikale Synchronisation", "Sincronia verticale"}},
        {"Inmediata (con cortes)", {"Immediate (tearing)", "Immédiate (déchirure)", "Sofort (mit Rissen)", "Immediata (tearing)"}},
        {"Recomendada: sin cortes, sin esperas. Necesita reiniciar el juego.", {"Recommended: no tearing, no waiting. Needs a game restart.", "Conseillé : sans déchirure ni attente. Redémarrage requis.", "Empfohlen: ohne Risse, ohne Warten. Neustart nötig.", "Consigliata: senza tearing né attese. Serve riavviare."}},
        {"Volumen", {"Volume", "Volume", "Lautstärke", "Volume"}},
        {"Colchón de audio", {"Audio buffer", "Tampon audio", "Audiopuffer", "Buffer audio"}},
        {"Menos: menor retardo. Más: más margen ante tirones. Necesita reiniciar el juego.", {"Less: lower latency. More: more margin against hitches. Needs a game restart.", "Moins : latence plus faible. Plus : plus de marge. Redémarrage requis.", "Weniger: geringere Latenz. Mehr: mehr Reserve. Neustart nötig.", "Meno: latenza minore. Più: più margine. Serve riavviare."}},
        {"Vibración", {"Vibration", "Vibration", "Vibration", "Vibrazione"}},
        {"Actívala también en el juego: OPCIONES, CONFIGURACIÓN DEL MANDO.", {"Turn it on in the game too: OPTIONS, CONTROLLER SETUP.", "Activez-la aussi dans le jeu : OPTIONS, CONFIGURATION MANETTE.", "Auch im Spiel einschalten: OPTIONEN, CONTROLLER-EINSTELLUNGEN.", "Attivala anche nel gioco: OPZIONI, CONFIGURAZIONE CONTROLLER."}},
        {"Zona muerta del stick", {"Stick dead zone", "Zone morte du stick", "Stick-Totzone", "Zona morta stick"}},
        {"Monitor de rendimiento", {"Performance monitor", "Moniteur de perf.", "Leistungsmonitor", "Monitor prestazioni"}},
        {"Solo FPS", {"FPS only", "FPS seuls", "Nur FPS", "Solo FPS"}},
        {"Completo", {"Full", "Complet", "Vollständig", "Completo"}},
        {"Se ve sobre el juego. Para medir sin influir, déjalo apagado: el registro se guarda igual.", {"Shown over the game. To measure without influence leave it off: the log is kept anyway.", "Affiché sur le jeu. Pour mesurer sans influence, laissez-le éteint : le journal reste.", "Über dem Spiel. Zum Messen ohne Einfluss aus lassen: das Protokoll bleibt.", "Visibile sul gioco. Per misurare senza influire lascialo spento: il registro resta."}},
        {"Modo diagnóstico", {"Diagnostic mode", "Mode diagnostic", "Diagnosemodus", "Modalità diagnostica"}},
        {"Guarda medidas de cada fotograma en user/diag al salir. Necesita reiniciar el juego.", {"Saves per-frame measurements in user/diag on exit. Needs a game restart.", "Enregistre les mesures par image dans user/diag. Redémarrage requis.", "Speichert Messwerte je Bild in user/diag. Neustart nötig.", "Salva le misure per fotogramma in user/diag. Serve riavviare."}},
        {"Instrucciones (ISA)", {"Instructions (ISA)", "Instructions (ISA)", "Befehlssatz (ISA)", "Istruzioni (ISA)"}},
        {"Automática", {"Automatic", "Automatique", "Automatisch", "Automatica"}},
        {"Automática elige la mejor de este procesador. Necesita reiniciar el juego.", {"Automatic picks the best for this processor. Needs a game restart.", "Automatique choisit la meilleure pour ce processeur. Redémarrage requis.", "Automatisch wählt das Beste für diesen Prozessor. Neustart nötig.", "Automatica sceglie la migliore per questo processore. Serve riavviare."}},
        {"Idioma de la consola", {"Language", "Langue", "Sprache", "Lingua"}},
        {"Necesita reiniciar el juego.", {"Needs a game restart.", "Redémarrage du jeu requis.", "Spiel-Neustart nötig.", "Serve riavviare il gioco."}},
        {"Arranque rápido", {"Fast start", "Démarrage rapide", "Schnellstart", "Avvio rapido"}},
        {"Pasa StarBlade pulsando START por ti en cuanto el juego lo permite. No: arranque original.", {"Passes StarBlade by pressing START for you as soon as allowed. No: original start.", "Passe StarBlade en appuyant sur START dès que possible. Non : démarrage d'origine.", "Überspringt StarBlade mit START, sobald möglich. Nein: Originalstart.", "Supera StarBlade premendo START appena possibile. No: avvio originale."}},
        {"Tarjeta de memoria", {"Memory card", "Carte mémoire", "Memory Card", "Memory card"}},
        {"Tarjeta de 8 MB en la ranura 1, en la carpeta user. Necesita reiniciar el juego.", {"8 MB card in slot 1, in the user folder. Needs a game restart.", "Carte de 8 Mo en fente 1, dossier user. Redémarrage requis.", "8-MB-Karte in Steckplatz 1, im Ordner user. Neustart nötig.", "Card da 8 MB nello slot 1, cartella user. Serve riavviare."}},
        {"Verificar el disco entero", {"Verify the whole disc", "Vérifier tout le disque", "Ganze Disc prüfen", "Verifica tutto il disco"}},
        {"Compara toda la imagen con el volcado de referencia. Tarda unos segundos.", {"Compares the whole image with the reference dump. Takes a few seconds.", "Compare toute l'image au dump de référence. Quelques secondes.", "Vergleicht das ganze Image mit dem Referenz-Dump. Dauert Sekunden.", "Confronta tutta l'immagine con il dump di riferimento. Pochi secondi."}},
        {"Unidad", {"Drive", "Lecteur", "Laufwerk", "Unità"}},
        {"Subir una carpeta", {"Up one folder", "Dossier parent", "Ordner nach oben", "Cartella superiore"}},
        {"Usar esta imagen de disco", {"Use this disc image", "Utiliser cette image disque", "Dieses Disc-Image nutzen", "Usa questa immagine disco"}},
        {"Abrir la carpeta", {"Open the folder", "Ouvrir le dossier", "Ordner öffnen", "Apri la cartella"}},
        {"Usar la ventana de Windows", {"Use the Windows dialog", "Fenêtre de Windows", "Windows-Dialog nutzen", "Finestra di Windows"}},
        {"Para ratón o pantalla táctil.", {"For mouse or touch screen.", "Pour souris ou écran tactile.", "Für Maus oder Touchscreen.", "Per mouse o touch screen."}},
        {"Intro: cambiar. Pulsa luego la tecla o el botón del mando. Supr: quitar los dos.", {"Enter: change, then press the key or button. Delete: clear both.", "Entrée : changer, puis la touche ou le bouton. Suppr : effacer les deux.", "Enter: ändern, dann Taste oder Knopf drücken. Entf: beide löschen.", "Invio: cambia, poi premi tasto o pulsante. Canc: cancella entrambi."}},
        {"Restablecer", {"Reset", "Réinitialiser", "Zurücksetzen", "Ripristina"}},
        {"Vuelve a los controles de fábrica de este jugador.", {"Back to this player's default controls.", "Commandes d'origine de ce joueur.", "Standardsteuerung dieses Spielers.", "Comandi predefiniti di questo giocatore."}},
        {"Elige la imagen de tu disco de " T5_EDITION_NAME ".", {"Choose the image of your " T5_EDITION_NAME " disc.", "Choisissez l'image de votre disque " T5_EDITION_NAME ".", "Wähle das Image deiner " T5_EDITION_DISC_DE ".", "Scegli l'immagine del tuo disco " T5_EDITION_NAME "."}},
        {"IMAGEN Y PANTALLA", {"PICTURE AND DISPLAY", "IMAGE ET ECRAN", "BILD UND ANZEIGE", "IMMAGINE E SCHERMO"}},
        {"SONIDO Y MANDO", {"SOUND AND CONTROLLER", "SON ET MANETTE", "TON UND CONTROLLER", "AUDIO E CONTROLLER"}},
        {"SISTEMA Y DIAGNÓSTICO", {"SYSTEM AND DIAGNOSTICS", "SYSTEME ET DIAGNOSTIC", "SYSTEM UND DIAGNOSE", "SISTEMA E DIAGNOSTICA"}},
        {"ELEGIR EL DISCO", {"CHOOSE THE DISC", "CHOISIR LE DISQUE", "DISC WÄHLEN", "SCEGLI IL DISCO"}},
        {"CONTROLES DEL JUGADOR 1", {"PLAYER 1 CONTROLS", "COMMANDES JOUEUR 1", "STEUERUNG SPIELER 1", "COMANDI GIOCATORE 1"}},
        {"CONTROLES DEL JUGADOR 2", {"PLAYER 2 CONTROLS", "COMMANDES JOUEUR 2", "STEUERUNG SPIELER 2", "COMANDI GIOCATORE 2"}},
        {"Unidades", {"Drives", "Lecteurs", "Laufwerke", "Unità"}},
        {"Teclado           Mando", {"Keyboard          Controller", "Clavier           Manette", "Tastatur          Controller", "Tastiera          Controller"}},
        {"pulsa una tecla o un botón...", {"press a key or a button...", "appuyez sur une touche...", "Taste oder Knopf drücken...", "premi un tasto o un pulsante..."}},
        {"Cambios pendientes: se aplican con REINICIAR EL JUEGO o la próxima vez.", {"Pending changes: applied by RESTART THE GAME or next time.", "Changements en attente : REDEMARRER LE JEU ou la prochaine fois.", "Offene Änderungen: mit SPIEL NEU STARTEN oder beim nächsten Mal.", "Modifiche in sospeso: con RIAVVIA IL GIOCO o la prossima volta."}},
        {"Mando: cruceta, A aceptar, B volver, LB/RB saltar", {"Controller: d-pad, A accept, B back, LB/RB jump", "Manette : croix, A valider, B retour, LB/RB sauter", "Controller: Steuerkreuz, A OK, B zurück, LB/RB springen", "Controller: croce, A conferma, B indietro, LB/RB salta"}},
        {"Tekken 5 Native Recomp - configuración", {"Tekken 5 Native Recomp - settings", "Tekken 5 Native Recomp - paramètres", "Tekken 5 Native Recomp - Einstellungen", "Tekken 5 Native Recomp - impostazioni"}},
        {"No se encuentra el fichero.", {"The file cannot be found.", "Fichier introuvable.", "Datei nicht gefunden.", "File non trovato."}},
        {"No es un disco de PS2 reconocible. Se necesita " T5_EDITION_NAME ", " T5_EDITION_ID ".", {"Not a recognisable PS2 disc. " T5_EDITION_NAME ", " T5_EDITION_ID " is needed.", "Disque PS2 non reconnu. " T5_EDITION_NAME ", " T5_EDITION_ID " requis.", "Keine erkennbare PS2-Disc. " T5_EDITION_NAME ", " T5_EDITION_ID " nötig.", "Disco PS2 non riconosciuto. Serve " T5_EDITION_NAME ", " T5_EDITION_ID "."}},
        {T5_EDITION_NAME " (" T5_EDITION_ID "): compatible.", {T5_EDITION_NAME " (" T5_EDITION_ID "): supported.", T5_EDITION_NAME " (" T5_EDITION_ID ") : compatible.", T5_EDITION_NAME " (" T5_EDITION_ID "): unterstützt.", T5_EDITION_NAME " (" T5_EDITION_ID "): compatibile."}},
        {"Imagen completa verificada: idéntica al volcado de referencia.", {"Whole image verified: identical to the reference dump.", "Image complète vérifiée : identique au dump de référence.", "Ganzes Image geprüft: identisch mit dem Referenz-Dump.", "Immagine completa verificata: identica al dump di riferimento."}},
        {"La imagen completa no coincide con el volcado de referencia.", {"The whole image does not match the reference dump.", "L'image complète ne correspond pas au dump de référence.", "Das ganze Image entspricht nicht dem Referenz-Dump.", "L'immagine completa non corrisponde al dump di riferimento."}},
        {"StarBlade no está en esta versión. Tekken 5 vuelve a empezar; lo guardado en la tarjeta de memoria se conserva.", {"StarBlade is not in this version. Tekken 5 starts again; what is saved on the memory card is kept.", "StarBlade n'est pas dans cette version. Tekken 5 redémarre ; la carte mémoire est conservée.", "StarBlade ist in dieser Version nicht enthalten. Tekken 5 startet neu; die Memory Card bleibt erhalten.", "StarBlade non è in questa versione. Tekken 5 ricomincia; la memory card resta com'è."}},
    };
    return table;
}

// Texts made of a fixed start and something else (a file name, an error): the start is translated.
inline std::string menu_prefixed(const std::string &es, int lang) {
    static const std::array<std::array<const char *, 5>, 9> starts = {{
        {"No se pudo iniciar el juego: ", "The game could not start: ", "Le jeu n'a pas pu démarrer : ", "Das Spiel konnte nicht starten: ", "Impossibile avviare il gioco: "},
        {"No se pudo iniciar el vídeo: ", "The video could not start: ", "La vidéo n'a pas pu démarrer : ", "Das Video konnte nicht starten: ", "Impossibile avviare il video: "},
        {"El juego se ha detenido: ", "The game stopped: ", "Le jeu s'est arrêté : ", "Das Spiel wurde angehalten: ", "Il gioco si è fermato: "},
        {"Es otro juego u otra edición (", "Another game or edition (", "Autre jeu ou édition (", "Anderes Spiel oder Edition (", "Altro gioco o edizione ("},
        {"Al disco le falta ", "The disc lacks ", "Il manque au disque ", "Der Disc fehlt ", "Al disco manca "},
        {"Imagen no válida: ", "Image not valid: ", "Image non valide : ", "Ungültiges Image: ", "Immagine non valida: "},
        {"No se pudo leer: ", "Could not be read: ", "Lecture impossible : ", "Nicht lesbar: ", "Lettura non riuscita: "},
        {"No se puede guardar ", "Cannot save ", "Impossible d'enregistrer ", "Speichern nicht möglich: ", "Impossibile salvare "},
        {"). Se necesita " T5_EDITION_NAME ", " T5_EDITION_ID ".", "). " T5_EDITION_NAME ", " T5_EDITION_ID " is needed.", "). " T5_EDITION_NAME ", " T5_EDITION_ID " requis.", "). " T5_EDITION_NAME ", " T5_EDITION_ID " nötig.", "). Serve " T5_EDITION_NAME ", " T5_EDITION_ID "."},
    }};
    std::string out = es;
    for (const auto &s : starts) {
        const std::string from = s[0];
        if (const auto at = out.find(from); at != std::string::npos) out.replace(at, from.size(), s[static_cast<std::size_t>(lang) + 1]);
    }
    return out;
}

inline std::string menu_text(const std::string &es, const std::string &language) {
    const int lang = menu_language_index(language);
    if (lang < 0 || es.empty()) return es;
    const auto &t = menu_table();
    if (const auto it = t.find(es); it != t.end()) return it->second[static_cast<std::size_t>(lang)];
    if (std::string cheats; cheats_text(es, lang, cheats)) return cheats;
    return menu_prefixed(es, lang);
}

}
