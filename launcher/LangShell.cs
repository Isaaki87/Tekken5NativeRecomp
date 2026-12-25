// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The texts of the window since v0.2.0. The names and helps of the game's settings are not here: M() takes them from the
// game's own menu (host/play/menu_text.hpp and cheats_text.hpp, put in this program by tools/build_launcher.py).
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;

namespace T5Launcher
{
    static partial class Lang
    {
        static Dictionary<string, string[]> menu;

        public static bool HasMenu(string spanish) { M(spanish); return menu.ContainsKey(spanish); }

        // A text of the game's menu, by its Spanish source; as it is when the menu has no such text.
        public static string M(string spanish)
        {
            if (menu == null)
            {
                var m = new Dictionary<string, string[]>();
                using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("menu.tsv"))
                using (var r = new StreamReader(s, System.Text.Encoding.UTF8))
                    for (string line; (line = r.ReadLine()) != null;)
                    {
                        var c = line.Split('\t');  // es (as in the source), en, fr, de, it, es (to show)
                        m[c[0]] = new[] { c[1], c[5], c[2], c[3], c[4] };
                    }
                menu = m;
            }
            string[] row;
            return menu.TryGetValue(spanish, out row) ? row[current] : spanish;
        }

        static readonly Dictionary<string, string[]> Shell = new Dictionary<string, string[]>
        {
            // en, es, fr, de, it
            { "yes", new[] { "Yes", "Sí", "Oui", "Ja", "Sì" } },
            { "no", new[] { "No", "No", "Non", "Nein", "No" } },
            { "close", new[] { "Close", "Cerrar", "Fermer", "Schließen", "Chiudi" } },
            { "open", new[] { "Open", "Abrir", "Ouvrir", "Öffnen", "Apri" } },
            { "create", new[] { "Create", "Crear", "Créer", "Erstellen", "Crea" } },
            { "reset", new[] { "Reset", "Restablecer", "Réinitialiser", "Zurücksetzen", "Ripristina" } },
            { "see", new[] { "See", "Ver", "Voir", "Ansehen", "Vedi" } },
            { "keys_hint", new[] { "Arrows: move and change · Enter: accept · Esc: back · Page Up/Down: section", "Flechas: moverse y cambiar · Intro: aceptar · Esc: atrás · Re Pág/Av Pág: sección", "Flèches : naviguer et modifier · Entrée : valider · Échap : retour · Page préc./suiv. : section", "Pfeile: bewegen und ändern · Enter: bestätigen · Esc: zurück · Bild auf/ab: Bereich", "Frecce: spostarsi e cambiare · Invio: conferma · Esc: indietro · Pag su/giù: sezione" } },
            { "pad_hint", new[] { "D-pad: move and change · A: accept · B: back · LB/RB: section", "Cruceta: moverse y cambiar · A: aceptar · B: atrás · LB/RB: sección", "Croix : naviguer et modifier · A : valider · B : retour · LB/RB : section", "Steuerkreuz: bewegen und ändern · A: bestätigen · B: zurück · LB/RB: Bereich", "Croce: spostarsi e cambiare · A: conferma · B: indietro · LB/RB: sezione" } },
            { "unofficial", new[] { "Unofficial project, not related to Bandai Namco or Sony", "Proyecto no oficial, sin relación con Bandai Namco ni Sony", "Projet non officiel, sans lien avec Bandai Namco ni Sony", "Inoffizielles Projekt, ohne Verbindung zu Bandai Namco oder Sony", "Progetto non ufficiale, senza legami con Bandai Namco o Sony" } },
            { "page_play", new[] { "Play", "Jugar", "Jouer", "Spielen", "Gioca" } },
            { "page_video", new[] { "Picture", "Imagen", "Image", "Bild", "Immagine" } },
            { "page_controls", new[] { "Sound and controls", "Sonido y controles", "Son et commandes", "Ton und Steuerung", "Audio e comandi" } },
            { "page_advisor", new[] { "IronAdvisor", "IronAdvisor", "IronAdvisor", "IronAdvisor", "IronAdvisor" } },
            { "page_system", new[] { "System", "Sistema", "Système", "System", "Sistema" } },
            { "page_saves", new[] { "Memory card", "Tarjeta de memoria", "Carte mémoire", "Memory Card", "Memory card" } },
            { "page_cheats", new[] { "IronCheats", "IronCheats", "IronCheats", "IronCheats", "IronCheats" } },
            { "page_about", new[] { "Updates", "Actualizaciones", "Mises à jour", "Updates", "Aggiornamenti" } },
            { "st_ready", new[] { "Ready to play", "Listo para jugar", "Prêt à jouer", "Spielbereit", "Pronto a giocare" } },
            { "st_check", new[] { "Ready: the disc is checked the first time", "Listo: el disco se comprueba la primera vez", "Prêt : le disque est vérifié la première fois", "Bereit: Die Disc wird beim ersten Mal geprüft", "Pronto: il disco viene verificato la prima volta" } },
            { "st_nodisc", new[] { "Your Tekken 5 disc image is needed", "Falta tu imagen de disco de Tekken 5", "Il faut votre image disque de Tekken 5", "Dein Disc-Image von Tekken 5 fehlt", "Serve la tua immagine disco di Tekken 5" } },
            { "st_damaged", new[] { "A game file is missing or damaged", "Falta un archivo del juego o está dañado", "Un fichier du jeu manque ou est endommagé", "Eine Spieldatei fehlt oder ist beschädigt", "Un file del gioco manca o è danneggiato" } },
            { "st_build", new[] { "The game has to be built once", "Hay que construir el juego una vez", "Le jeu doit être construit une fois", "Das Spiel muss einmal gebaut werden", "Il gioco va costruito una volta" } },
            { "st_running", new[] { "The game is running", "El juego está en marcha", "Le jeu est en cours", "Das Spiel läuft", "Il gioco è in esecuzione" } },
            { "st_busy", new[] { "Working…", "Trabajando…", "En cours…", "In Arbeit…", "In corso…" } },
            { "find_disc", new[] { "Find it on this PC", "Buscarla en este PC", "La chercher sur ce PC", "Auf diesem PC suchen", "Cercala in questo PC" } },
            { "pick_disc", new[] { "Choose the file…", "Elegir el archivo…", "Choisir le fichier…", "Datei wählen…", "Scegli il file…" } },
            { "searching", new[] { "Searching the drives…", "Buscando en los discos…", "Recherche sur les disques…", "Laufwerke werden durchsucht…", "Ricerca nei dischi…" } },
            { "disc_not_found", new[] { "No Tekken 5 PAL image was found. You can choose the file yourself.", "No se encontró ninguna imagen de Tekken 5 PAL. Puedes elegir el archivo tú.", "Aucune image de Tekken 5 PAL trouvée. Vous pouvez choisir le fichier.", "Kein Image von Tekken 5 PAL gefunden. Du kannst die Datei selbst wählen.", "Nessuna immagine di Tekken 5 PAL trovata. Puoi scegliere il file tu." } },
            { "disc_found", new[] { "Which one?", "¿Cuál de ellas?", "Laquelle ?", "Welche davon?", "Quale?" } },
            { "change", new[] { "Change", "Cambiar", "Changer", "Ändern", "Cambia" } },
            { "quick", new[] { "Quick settings", "Ajustes rápidos", "Réglages rapides", "Schnelleinstellungen", "Impostazioni rapide" } },
            { "screen", new[] { "Display", "Pantalla", "Affichage", "Anzeige", "Schermo" } },
            { "picture", new[] { "Picture", "Imagen", "Image", "Bild", "Immagine" } },
            { "sound", new[] { "Sound", "Sonido", "Son", "Ton", "Audio" } },
            { "controls", new[] { "Controls", "Controles", "Commandes", "Steuerung", "Comandi" } },
            { "buttons", new[] { "Buttons of each player", "Botones de cada jugador", "Boutons de chaque joueur", "Tasten jedes Spielers", "Pulsanti di ogni giocatore" } },
            { "buttons_help", new[] { "Keyboard and controller. Opens the game's own menu.", "Teclado y mando. Abre el menú del propio juego.", "Clavier et manette. Ouvre le menu du jeu.", "Tastatur und Controller. Öffnet das Menü des Spiels.", "Tastiera e controller. Apre il menu del gioco." } },
            { "player", new[] { "Player {0}", "Jugador {0}", "Joueur {0}", "Spieler {0}", "Giocatore {0}" } },
            { "performance", new[] { "Performance", "Rendimiento", "Performances", "Leistung", "Prestazioni" } },
            { "files", new[] { "Files", "Archivos", "Fichiers", "Dateien", "File" } },
            { "defaults", new[] { "Default settings", "Ajustes de fábrica", "Réglages par défaut", "Standardeinstellungen", "Impostazioni predefinite" } },
            { "defaults_help", new[] { "Picture, sound and system. The disc, the buttons and the saves stay.", "Imagen, sonido y sistema. El disco, los botones y las partidas se quedan.", "Image, son et système. Le disque, les boutons et les sauvegardes restent.", "Bild, Ton und System. Disc, Tasten und Spielstände bleiben.", "Immagine, audio e sistema. Il disco, i pulsanti e i salvataggi restano." } },
            { "card_file", new[] { "The card", "La tarjeta", "La carte", "Die Karte", "La card" } },
            { "card_none", new[] { "There is no memory card yet: the game makes it when it starts.", "Aún no hay tarjeta de memoria: el juego la crea al arrancar.", "Pas encore de carte mémoire : le jeu la crée au démarrage.", "Noch keine Memory Card: Das Spiel legt sie beim Start an.", "Ancora nessuna memory card: il gioco la crea all'avvio." } },
            { "copy_now", new[] { "Make a copy now", "Hacer una copia ahora", "Faire une copie", "Jetzt sichern", "Fai una copia ora" } },
            { "copies", new[] { "Copies ({0})", "Copias ({0})", "Copies ({0})", "Sicherungen ({0})", "Copie ({0})" } },
            { "restore", new[] { "Restore", "Restaurar", "Restaurer", "Zurückholen", "Ripristina" } },
            { "restore_help", new[] { "The card goes back to this copy the next time the game starts. The current one is copied first.", "La tarjeta vuelve a esta copia la próxima vez que arranque el juego. Antes se copia la actual.", "La carte revient à cette copie au prochain démarrage du jeu. L'actuelle est copiée avant.", "Beim nächsten Spielstart wird diese Sicherung zurückgeholt. Die aktuelle Karte wird vorher gesichert.", "La card torna a questa copia al prossimo avvio del gioco. Prima si copia quella attuale." } },
            { "restore_pending", new[] { "It will be restored when the game starts", "Se restaurará al arrancar el juego", "Sera restaurée au démarrage du jeu", "Wird beim Spielstart zurückgeholt", "Sarà ripristinata all'avvio del gioco" } },
            { "restore_cancel", new[] { "Do not restore", "No restaurar", "Ne pas restaurer", "Nicht zurückholen", "Non ripristinare" } },
            { "modes_card", new[] { "Tekken 1, 2 and 3 and Devil Within use the same card.", "Tekken 1, 2 y 3 y Devil Within usan la misma tarjeta.", "Tekken 1, 2 et 3 et Devil Within utilisent la même carte.", "Tekken 1, 2 und 3 und Devil Within nutzen dieselbe Karte.", "Tekken 1, 2 e 3 e Devil Within usano la stessa card." } },
            { "cheats_live", new[] { "Fighters and money are changed with the game running (F1). Cheats act in Tekken 5, not in Tekken 1, 2 and 3 or Devil Within.", "Los personajes y el dinero se cambian con el juego en marcha (F1). Los trucos actúan en Tekken 5, no en Tekken 1, 2 y 3 ni en Devil Within.", "Les personnages et l'argent se changent en jeu (F1). Les codes agissent dans Tekken 5, pas dans Tekken 1, 2 et 3 ni Devil Within.", "Kämpfer und Geld werden im laufenden Spiel geändert (F1). Cheats wirken in Tekken 5, nicht in Tekken 1, 2 und 3 oder Devil Within.", "Personaggi e denaro si cambiano a gioco avviato (F1). I trucchi agiscono in Tekken 5, non in Tekken 1, 2 e 3 né in Devil Within." } },
            { "cheats_on", new[] { "Cheats are on: what the game saves in this session will not reach your card.", "Hay trucos activos: lo que guarde el juego en esta sesión no llegará a tu tarjeta.", "Des codes sont actifs : les sauvegardes de cette session n'atteindront pas votre carte.", "Cheats sind an: Was das Spiel in dieser Sitzung speichert, erreicht deine Karte nicht.", "Trucchi attivi: ciò che il gioco salva in questa sessione non arriverà alla tua card." } },
            { "new_version", new[] { "New version", "Versión nueva", "Nouvelle version", "Neue Version", "Nuova versione" } },
            { "later", new[] { "Later", "Más tarde", "Plus tard", "Später", "Più tardi" } },
            { "project", new[] { "Project", "Proyecto", "Projet", "Projekt", "Progetto" } },
            { "repository", new[] { "Project page", "Página del proyecto", "Page du projet", "Projektseite", "Pagina del progetto" } },
            { "problem", new[] { "Something went wrong", "Algo ha fallado", "Un problème est survenu", "Etwas ist schiefgelaufen", "Qualcosa è andato storto" } },
            { "adv_title", new[] { "Find the best settings for this PC?", "¿Buscar los mejores ajustes para este PC?", "Trouver les meilleurs réglages pour ce PC ?", "Die besten Einstellungen für diesen PC finden?", "Trovare le impostazioni migliori per questo PC?" } },
            { "adv_intro", new[] { "IronAdvisor plays the same few seconds of a fight with each graphics API and measures them. It takes 30 to 90 seconds, the game appears by itself, and nothing changes until you accept.", "IronAdvisor juega los mismos segundos de un combate con cada API gráfica y los mide. Tarda de 30 a 90 segundos, el juego aparece solo y nada cambia hasta que aceptes.", "IronAdvisor joue les mêmes secondes d'un combat avec chaque API graphique et les mesure. Cela prend de 30 à 90 secondes, le jeu apparaît tout seul et rien ne change sans votre accord.", "IronAdvisor spielt dieselben Sekunden eines Kampfes mit jeder Grafik-API und misst sie. Das dauert 30 bis 90 Sekunden, das Spiel erscheint von selbst, und nichts ändert sich ohne deine Zustimmung.", "IronAdvisor gioca gli stessi secondi di un incontro con ogni API grafica e li misura. Servono da 30 a 90 secondi, il gioco appare da solo e nulla cambia finché non accetti." } },
            { "adv_run", new[] { "Measure", "Medir", "Mesurer", "Messen", "Misura" } },
            { "adv_skip", new[] { "Skip", "Omitir", "Ignorer", "Überspringen", "Salta" } },
            { "adv_again", new[] { "Measure this PC", "Medir este PC", "Mesurer ce PC", "Diesen PC messen", "Misura questo PC" } },
            { "adv_again_help", new[] { "30 to 90 seconds. Your settings stay until you accept the result.", "De 30 a 90 segundos. Tus ajustes se quedan hasta que aceptes el resultado.", "De 30 à 90 secondes. Vos réglages restent jusqu'à votre accord.", "30 bis 90 Sekunden. Deine Einstellungen bleiben, bis du das Ergebnis annimmst.", "Da 30 a 90 secondi. Le tue impostazioni restano finché non accetti il risultato." } },
            { "adv_needs_disc", new[] { "Choose and check your disc first: the test plays the game itself.", "Antes elige y comprueba tu disco: la prueba usa el propio juego.", "Choisissez et vérifiez d'abord votre disque : le test utilise le jeu lui-même.", "Wähle und prüfe zuerst deine Disc: Der Test spielt das Spiel selbst.", "Prima scegli e verifica il tuo disco: la prova usa il gioco stesso." } },
            { "adv_changed", new[] { "The graphics card or its driver has changed since the last measurement.", "La tarjeta gráfica o su controlador ha cambiado desde la última medición.", "La carte graphique ou son pilote a changé depuis la dernière mesure.", "Grafikkarte oder Treiber haben sich seit der letzten Messung geändert.", "La scheda grafica o il suo driver è cambiato dall'ultima misura." } },
            { "adv_machine", new[] { "This PC", "Este PC", "Ce PC", "Dieser PC", "Questo PC" } },
            { "adv_results", new[] { "Last measurement", "Última medición", "Dernière mesure", "Letzte Messung", "Ultima misura" } },
            { "adv_cores", new[] { "{0} cores, {1} threads, {2}", "{0} núcleos, {1} hilos, {2}", "{0} cœurs, {1} threads, {2}", "{0} Kerne, {1} Threads, {2}", "{0} core, {1} thread, {2}" } },
            { "adv_ordered", new[] { "ordered pixel access", "acceso ordenado a píxeles", "accès ordonné aux pixels", "geordneter Pixelzugriff", "accesso ordinato ai pixel" } },
            { "adv_not_ordered", new[] { "no ordered pixel access", "sin acceso ordenado a píxeles", "sans accès ordonné aux pixels", "ohne geordneten Pixelzugriff", "senza accesso ordinato ai pixel" } },
            { "adv_unusable", new[] { "not usable: {0}", "no se puede usar: {0}", "inutilisable : {0}", "nicht nutzbar: {0}", "non utilizzabile: {0}" } },
            { "adv_recommended", new[] { "Recommended", "Recomendado", "Conseillé", "Empfohlen", "Consigliato" } },
            { "adv_measured", new[] { "Scenes {0} % heavier than the measured one would still keep 60 Hz.", "Escenas un {0} % más pesadas que la medida seguirían a 60 Hz.", "Des scènes {0} % plus lourdes que celle mesurée tiendraient encore 60 Hz.", "Um {0} % aufwendigere Szenen als die gemessene liefen noch mit 60 Hz.", "Scene più pesanti del {0} % di quella misurata terrebbero ancora i 60 Hz." } },
            { "adv_tight", new[] { "This PC is close to its limit even with the lightest picture: heavy scenes may slow down.", "Este PC va justo incluso con la imagen más ligera: las escenas cargadas pueden ir lentas.", "Ce PC est proche de sa limite même avec l'image la plus légère : les scènes chargées peuvent ralentir.", "Dieser PC ist selbst mit dem leichtesten Bild nahe am Limit: Aufwendige Szenen können langsamer laufen.", "Questo PC è vicino al limite anche con l'immagine più leggera: le scene pesanti possono rallentare." } },
            { "adv_unmeasured", new[] { "The tests could not be completed. This choice comes only from what the graphics card reports.", "Las pruebas no se pudieron completar. Esta elección sale solo de lo que declara la tarjeta gráfica.", "Les tests n'ont pas pu aboutir. Ce choix vient seulement de ce que déclare la carte graphique.", "Die Tests konnten nicht abgeschlossen werden. Diese Wahl beruht nur auf den Angaben der Grafikkarte.", "Le prove non sono state completate. Questa scelta viene solo da ciò che dichiara la scheda grafica." } },
            { "adv_disturbed", new[] { "Other programs were using the processor: measure again with them closed for a better answer.", "Otros programas estaban usando el procesador: repite la medición con ellos cerrados para afinar más.", "D'autres programmes utilisaient le processeur : mesurez à nouveau après les avoir fermés.", "Andere Programme haben den Prozessor benutzt: Miss noch einmal, wenn sie geschlossen sind.", "Altri programmi stavano usando il processore: ripeti la misura dopo averli chiusi." } },
            { "adv_apply", new[] { "Use these", "Usar estos", "Les utiliser", "Übernehmen", "Usa questi" } },
            { "adv_keep", new[] { "Keep mine", "Dejar los míos", "Garder les miens", "Meine behalten", "Tieni i miei" } },
            { "adv_crashed", new[] { "closed by itself ({0}): not recommended", "se cerró sola ({0}): no se recomienda", "s'est fermée toute seule ({0}) : déconseillée", "hat sich selbst beendet ({0}): nicht empfohlen", "si è chiusa da sola ({0}): sconsigliata" } },
            { "adv_timeout", new[] { "did not finish in time", "no terminó a tiempo", "n'a pas fini à temps", "nicht rechtzeitig fertig", "non ha finito in tempo" } },
            { "adv_failed", new[] { "could not be measured ({0})", "no se pudo medir ({0})", "n'a pas pu être mesurée ({0})", "nicht messbar ({0})", "non misurabile ({0})" } },
            { "adv_line", new[] { "P95 {0} ms · P99 {1} ms · GPU {2} ms · margin x{3}", "P95 {0} ms · P99 {1} ms · GPU {2} ms · margen x{3}", "P95 {0} ms · P99 {1} ms · GPU {2} ms · marge x{3}", "P95 {0} ms · P99 {1} ms · GPU {2} ms · Reserve x{3}", "P95 {0} ms · P99 {1} ms · GPU {2} ms · margine x{3}" } },
            { "adv_compiled", new[] { "{0} shaders compiled in {1} ms", "{0} shaders compilados en {1} ms", "{0} shaders compilés en {1} ms", "{0} Shader in {1} ms kompiliert", "{0} shader compilati in {1} ms" } },
            { "adv_late", new[] { "at game speed: {0} % late", "a la velocidad del juego: {0} % tarde", "à la vitesse du jeu : {0} % en retard", "bei Spieltempo: {0} % zu spät", "alla velocità del gioco: {0} % in ritardo" } },
            { "adv_first", new[] { "first time", "primera vez", "première fois", "erstes Mal", "prima volta" } },
            { "bench_prepare", new[] { "Getting to the fight ({0})", "Llegando al combate ({0})", "En route vers le combat ({0})", "Auf dem Weg zum Kampf ({0})", "Verso l'incontro ({0})" } },
            { "bench_cold", new[] { "{0}: first time", "{0}: primera vez", "{0} : première fois", "{0}: erstes Mal", "{0}: prima volta" } },
            { "bench_hot", new[] { "{0}: measuring", "{0}: midiendo", "{0} : mesure", "{0}: Messung", "{0}: misura" } },
            { "bench_scale", new[] { "Trying resolution x{1}", "Probando la resolución x{1}", "Essai de la résolution x{1}", "Auflösung x{1} wird getestet", "Prova della risoluzione x{1}" } },
            { "bench_filter", new[] { "Trying FSR 1", "Probando FSR 1", "Essai de FSR 1", "FSR 1 wird getestet", "Prova di FSR 1" } },
            { "bench_paced", new[] { "Playing at the game's speed", "Jugando a la velocidad del juego", "Jeu à vitesse normale", "Spiel in normalem Tempo", "Gioco alla sua velocità" } },
            { "bench_done", new[] { "Done", "Hecho", "Terminé", "Fertig", "Fatto" } },
        };
    }
}
