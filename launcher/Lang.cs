// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Every text of the launcher, in the five languages of Tekken 5 PAL. The same choice is the game's console language.
using System;
using System.Collections.Generic;
using System.Globalization;

namespace T5Launcher
{
    static class Lang
    {
        // Order of the columns below, and the code Tekken 5 gets in its console settings (host/play/game.cpp).
        public static readonly string[] Codes = { "en", "es", "fr", "de", "it" };
        public static readonly string[] Names = { "English", "Español", "Français", "Deutsch", "Italiano" };

        static int current;
        public static string Code { get { return Codes[current]; } }

        public static bool Set(string code)
        {
            int i = Array.IndexOf(Codes, code);
            if (i < 0) return false;
            current = i;
            return true;
        }

        // The language Windows shows its own menus in, when it is one of the five; English otherwise.
        public static string FromWindows()
        {
            string two = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName.ToLowerInvariant();
            return Array.IndexOf(Codes, two) >= 0 ? two : "en";
        }

        public static string T(string key, params object[] args)
        {
            string[] row;
            if (!Table.TryGetValue(key, out row)) return key;
            string text = row[current];
            return args.Length == 0 ? text : string.Format(CultureInfo.InvariantCulture, text, args);
        }

        public static IEnumerable<string> Keys { get { return Table.Keys; } }
        public static string[] Row(string key) { return Table[key]; }

        static readonly Dictionary<string, string[]> Table = new Dictionary<string, string[]>
        {
            // en, es, fr, de, it
            { "subtitle", new[] { "Version {0} · Technical Preview", "Versión {0} · Technical Preview", "Version {0} · Technical Preview", "Version {0} · Technical Preview", "Versione {0} · Technical Preview" } },
            { "play", new[] { "PLAY", "JUGAR", "JOUER", "SPIELEN", "GIOCA" } },
            { "game_settings", new[] { "Game settings", "Ajustes del juego", "Paramètres du jeu", "Spieleinstellungen", "Impostazioni di gioco" } },
            { "user_folder", new[] { "User folder", "Carpeta de usuario", "Dossier utilisateur", "Benutzerordner", "Cartella utente" } },
            { "licenses", new[] { "Licences", "Licencias", "Licences", "Lizenzen", "Licenze" } },
            { "disc", new[] { "Disc image", "Imagen de disco", "Image disque", "Disc-Image", "Immagine disco" } },
            { "browse", new[] { "Browse…", "Examinar…", "Parcourir…", "Durchsuchen…", "Sfoglia…" } },
            { "disc_filter", new[] { "Disc images", "Imágenes de disco", "Images disque", "Disc-Images", "Immagini disco" } },
            { "disc_none", new[] {
                "No disc image selected. You need your own copy of Tekken 5 PAL (SCES-53202).",
                "No hay imagen de disco. Necesitas tu propia copia de Tekken 5 PAL (SCES-53202).",
                "Aucune image disque sélectionnée. Il vous faut votre propre copie de Tekken 5 PAL (SCES-53202).",
                "Kein Disc-Image ausgewählt. Du brauchst deine eigene Kopie von Tekken 5 PAL (SCES-53202).",
                "Nessuna immagine disco selezionata. Serve una tua copia di Tekken 5 PAL (SCES-53202)." } },
            { "disc_missing", new[] {
                "The disc image cannot be found: {0}",
                "No se encuentra la imagen de disco: {0}",
                "L'image disque est introuvable : {0}",
                "Das Disc-Image wurde nicht gefunden: {0}",
                "Impossibile trovare l'immagine disco: {0}" } },
            { "disc_checking", new[] { "Checking the disc image…", "Comprobando la imagen de disco…", "Vérification de l'image disque…", "Disc-Image wird geprüft…", "Verifica dell'immagine disco…" } },
            { "disc_ok", new[] {
                "Tekken 5 PAL (SCES-53202): supported disc.",
                "Tekken 5 PAL (SCES-53202): disco compatible.",
                "Tekken 5 PAL (SCES-53202) : disque compatible.",
                "Tekken 5 PAL (SCES-53202): unterstützte Disc.",
                "Tekken 5 PAL (SCES-53202): disco compatibile." } },
            { "disc_bad", new[] {
                "This is not the supported disc (Tekken 5 PAL, SCES-53202).",
                "No es el disco compatible (Tekken 5 PAL, SCES-53202).",
                "Ce n'est pas le disque compatible (Tekken 5 PAL, SCES-53202).",
                "Das ist nicht die unterstützte Disc (Tekken 5 PAL, SCES-53202).",
                "Non è il disco compatibile (Tekken 5 PAL, SCES-53202)." } },
            { "language", new[] { "Language", "Idioma", "Langue", "Sprache", "Lingua" } },
            { "language_note", new[] {
                "The launcher and Tekken 5 (menus, texts and subtitles) use this language. Your saved progress is not changed.",
                "El launcher y Tekken 5 (menús, textos y subtítulos) usan este idioma. Tu progreso guardado no cambia.",
                "Le lanceur et Tekken 5 (menus, textes et sous-titres) utilisent cette langue. Votre progression sauvegardée n'est pas modifiée.",
                "Der Launcher und Tekken 5 (Menüs, Texte und Untertitel) verwenden diese Sprache. Dein gespeicherter Fortschritt bleibt unverändert.",
                "Il launcher e Tekken 5 (menu, testi e sottotitoli) usano questa lingua. I progressi salvati non cambiano." } },
            { "updates", new[] { "Updates", "Actualizaciones", "Mises à jour", "Updates", "Aggiornamenti" } },
            { "auto_update", new[] {
                "Check for updates and install them at start-up",
                "Buscar e instalar actualizaciones al iniciar",
                "Rechercher et installer les mises à jour au démarrage",
                "Beim Start nach Updates suchen und sie installieren",
                "Cerca e installa gli aggiornamenti all'avvio" } },
            { "channel", new[] { "Channel", "Canal", "Canal", "Kanal", "Canale" } },
            { "channel_stable", new[] { "Stable", "Estable", "Stable", "Stabil", "Stabile" } },
            { "channel_preview", new[] { "Preview", "Preliminar", "Préversion", "Vorschau", "Anteprima" } },
            { "check_now", new[] { "Check now", "Buscar ahora", "Vérifier maintenant", "Jetzt suchen", "Controlla ora" } },
            { "installed_version", new[] { "Installed version: {0}", "Versión instalada: {0}", "Version installée : {0}", "Installierte Version: {0}", "Versione installata: {0}" } },
            { "checking", new[] { "Looking for updates on GitHub…", "Buscando actualizaciones en GitHub…", "Recherche de mises à jour sur GitHub…", "Suche nach Updates auf GitHub…", "Ricerca di aggiornamenti su GitHub…" } },
            { "up_to_date", new[] { "You have the latest version.", "Tienes la última versión.", "Vous avez la dernière version.", "Du hast die neueste Version.", "Hai l'ultima versione." } },
            { "offline", new[] {
                "GitHub could not be reached ({0}). You can keep playing offline.",
                "No se pudo contactar con GitHub ({0}). Puedes seguir jugando sin conexión.",
                "Impossible de joindre GitHub ({0}). Vous pouvez continuer à jouer hors ligne.",
                "GitHub ist nicht erreichbar ({0}). Du kannst offline weiterspielen.",
                "Impossibile raggiungere GitHub ({0}). Puoi continuare a giocare offline." } },
            { "updates_off", new[] {
                "Automatic update checks are off.",
                "La búsqueda automática de actualizaciones está desactivada.",
                "La recherche automatique de mises à jour est désactivée.",
                "Die automatische Update-Suche ist ausgeschaltet.",
                "La ricerca automatica degli aggiornamenti è disattivata." } },
            { "available", new[] { "Version {0} is available.", "La versión {0} está disponible.", "La version {0} est disponible.", "Version {0} ist verfügbar.", "La versione {0} è disponibile." } },
            { "install", new[] { "Install update", "Instalar actualización", "Installer la mise à jour", "Update installieren", "Installa aggiornamento" } },
            { "whats_new", new[] { "What's new in {0}", "Novedades de la {0}", "Nouveautés de la {0}", "Neu in {0}", "Novità della {0}" } },
            { "downloading", new[] { "Downloading {0}: {1:0.0} of {2:0.0} MB", "Descargando {0}: {1:0.0} de {2:0.0} MB", "Téléchargement de {0} : {1:0.0} sur {2:0.0} Mo", "{0} wird heruntergeladen: {1:0.0} von {2:0.0} MB", "Download di {0}: {1:0.0} di {2:0.0} MB" } },
            { "resuming", new[] { "Resuming the interrupted download…", "Reanudando la descarga interrumpida…", "Reprise du téléchargement interrompu…", "Unterbrochener Download wird fortgesetzt…", "Ripresa del download interrotto…" } },
            { "verifying", new[] { "Verifying signature and SHA-256…", "Verificando firma y SHA-256…", "Vérification de la signature et du SHA-256…", "Signatur und SHA-256 werden geprüft…", "Verifica di firma e SHA-256…" } },
            { "installing", new[] { "Installing version {0}…", "Instalando la versión {0}…", "Installation de la version {0}…", "Version {0} wird installiert…", "Installazione della versione {0}…" } },
            { "installed_ok", new[] {
                "Version {0} installed. Saves, settings, language, disc path and graphics options were kept.",
                "Versión {0} instalada. Se han conservado partidas, ajustes, idioma, ruta del disco y opciones gráficas.",
                "Version {0} installée. Sauvegardes, paramètres, langue, chemin du disque et options graphiques sont conservés.",
                "Version {0} installiert. Spielstände, Einstellungen, Sprache, Disc-Pfad und Grafikoptionen wurden beibehalten.",
                "Versione {0} installata. Salvataggi, impostazioni, lingua, percorso del disco e opzioni grafiche sono stati mantenuti." } },
            { "install_failed", new[] {
                "The update could not be installed: {0}. Version {1} is still in use; nothing was lost.",
                "No se pudo instalar la actualización: {0}. Se sigue usando la versión {1}; no se ha perdido nada.",
                "La mise à jour n'a pas pu être installée : {0}. La version {1} reste utilisée ; rien n'a été perdu.",
                "Das Update konnte nicht installiert werden: {0}. Version {1} bleibt in Verwendung; nichts ging verloren.",
                "Impossibile installare l'aggiornamento: {0}. Resta in uso la versione {1}; non è andato perso nulla." } },
            { "rollback", new[] { "Restore version {0}", "Restaurar la versión {0}", "Restaurer la version {0}", "Version {0} wiederherstellen", "Ripristina la versione {0}" } },
            { "rollback_ask", new[] {
                "Go back to version {0}? Your saves and settings are kept.",
                "¿Volver a la versión {0}? Se conservan tus partidas y ajustes.",
                "Revenir à la version {0} ? Vos sauvegardes et paramètres sont conservés.",
                "Zu Version {0} zurückkehren? Spielstände und Einstellungen bleiben erhalten.",
                "Tornare alla versione {0}? Salvataggi e impostazioni vengono mantenuti." } },
            { "rollback_done", new[] { "Version {0} restored.", "Versión {0} restaurada.", "Version {0} restaurée.", "Version {0} wiederhergestellt.", "Versione {0} ripristinata." } },
            { "restarting", new[] {
                "The launcher restarts to finish the update.",
                "El launcher se reinicia para terminar la actualización.",
                "Le lanceur redémarre pour terminer la mise à jour.",
                "Der Launcher startet neu, um das Update abzuschließen.",
                "Il launcher si riavvia per completare l'aggiornamento." } },
            { "gen_needed", new[] {
                "The game is built on this PC from your own disc: nothing of the game is downloaded. This is needed once per version.",
                "El juego se genera en este PC a partir de tu propio disco: no se descarga nada del juego. Hace falta una vez por versión.",
                "Le jeu est généré sur ce PC à partir de votre propre disque : rien du jeu n'est téléchargé. Nécessaire une fois par version.",
                "Das Spiel wird auf diesem PC aus deiner eigenen Disc erzeugt: Nichts vom Spiel wird heruntergeladen. Einmal pro Version nötig.",
                "Il gioco viene generato su questo PC dal tuo disco: nulla del gioco viene scaricato. Serve una volta per versione." } },
            { "gen_button", new[] { "Generate the game", "Generar el juego", "Générer le jeu", "Spiel erzeugen", "Genera il gioco" } },
            { "gen_ready", new[] { "Game generated for version {0}.", "Juego generado para la versión {0}.", "Jeu généré pour la version {0}.", "Spiel für Version {0} erzeugt.", "Gioco generato per la versione {0}." } },
            { "gen_tools", new[] { "Checking the build tools…", "Comprobando las herramientas de compilación…", "Vérification des outils de compilation…", "Build-Werkzeuge werden geprüft…", "Verifica degli strumenti di compilazione…" } },
            { "gen_disc", new[] { "Verifying the whole disc image…", "Verificando la imagen de disco completa…", "Vérification de l'image disque complète…", "Das gesamte Disc-Image wird geprüft…", "Verifica dell'intera immagine disco…" } },
            { "gen_extract", new[] { "Reading the game program from your disc…", "Leyendo el programa del juego de tu disco…", "Lecture du programme du jeu sur votre disque…", "Das Spielprogramm wird von deiner Disc gelesen…", "Lettura del programma di gioco dal tuo disco…" } },
            { "gen_translate", new[] { "Translating the game code (EE and VU1)…", "Traduciendo el código del juego (EE y VU1)…", "Traduction du code du jeu (EE et VU1)…", "Der Spielcode wird übersetzt (EE und VU1)…", "Traduzione del codice di gioco (EE e VU1)…" } },
            { "gen_check", new[] { "Checking the translated code against this release…", "Comprobando el código traducido con esta versión…", "Vérification du code traduit pour cette version…", "Übersetzter Code wird mit dieser Version abgeglichen…", "Verifica del codice tradotto con questa versione…" } },
            { "gen_compile", new[] {
                "Compiling ({0}). The first time takes several minutes…",
                "Compilando ({0}). La primera vez tarda varios minutos…",
                "Compilation ({0}). La première fois prend plusieurs minutes…",
                "Kompilieren ({0}). Beim ersten Mal dauert es einige Minuten…",
                "Compilazione ({0}). La prima volta richiede alcuni minuti…" } },
            { "gen_failed", new[] {
                "Generation failed: {0}. Log: {1}",
                "La generación falló: {0}. Registro: {1}",
                "La génération a échoué : {0}. Journal : {1}",
                "Erzeugung fehlgeschlagen: {0}. Protokoll: {1}",
                "Generazione non riuscita: {0}. Registro: {1}" } },
            { "tool_missing", new[] {
                "Missing build tool: {0}. Install it (README, Requirements) and try again.",
                "Falta una herramienta de compilación: {0}. Instálala (README, Requirements) y vuelve a intentarlo.",
                "Outil de compilation manquant : {0}. Installez-le (README, Requirements) puis réessayez.",
                "Build-Werkzeug fehlt: {0}. Installiere es (README, Requirements) und versuche es erneut.",
                "Manca uno strumento di compilazione: {0}. Installalo (README, Requirements) e riprova." } },
            { "busy", new[] { "Please wait until the current task has finished.", "Espera a que termine la tarea en curso.", "Veuillez attendre la fin de la tâche en cours.", "Bitte warte, bis die laufende Aufgabe beendet ist.", "Attendi il termine dell'operazione in corso." } },
            { "game_running", new[] { "Tekken 5 is running…", "Tekken 5 está en marcha…", "Tekken 5 est en cours d'exécution…", "Tekken 5 läuft…", "Tekken 5 è in esecuzione…" } },
            { "game_exited", new[] { "Tekken 5 closed (code {0}).", "Tekken 5 se ha cerrado (código {0}).", "Tekken 5 s'est fermé (code {0}).", "Tekken 5 wurde beendet (Code {0}).", "Tekken 5 si è chiuso (codice {0})." } },
            { "not_verified", new[] {
                "{0} does not match its verified SHA-256 and will not be run.",
                "{0} no coincide con su SHA-256 verificado y no se ejecutará.",
                "{0} ne correspond pas à son SHA-256 vérifié et ne sera pas exécuté.",
                "{0} stimmt nicht mit seinem geprüften SHA-256 überein und wird nicht ausgeführt.",
                "{0} non corrisponde al suo SHA-256 verificato e non verrà eseguito." } },
            { "err_signature", new[] { "the release signature is not valid", "la firma de la versión no es válida", "la signature de la version n'est pas valide", "die Signatur der Version ist ungültig", "la firma della versione non è valida" } },
            { "err_hash", new[] { "{0} does not match its SHA-256", "{0} no coincide con su SHA-256", "{0} ne correspond pas à son SHA-256", "{0} stimmt nicht mit seinem SHA-256 überein", "{0} non corrisponde al suo SHA-256" } },
            { "err_package", new[] { "the package contains an unexpected entry: {0}", "el paquete contiene una entrada inesperada: {0}", "le paquet contient une entrée inattendue : {0}", "das Paket enthält einen unerwarteten Eintrag: {0}", "il pacchetto contiene una voce inattesa: {0}" } },
            { "err_download", new[] { "the download did not finish ({0})", "la descarga no terminó ({0})", "le téléchargement n'a pas abouti ({0})", "der Download wurde nicht abgeschlossen ({0})", "il download non è stato completato ({0})" } },
            { "err_incompatible", new[] { "version {0} cannot be installed over {1}", "la versión {0} no se puede instalar sobre la {1}", "la version {0} ne peut pas être installée sur la {1}", "Version {0} kann nicht über {1} installiert werden", "la versione {0} non può essere installata sulla {1}" } },
            { "confirm_install", new[] {
                "Install version {0} now? The game is generated again from your disc; saves and settings are kept.",
                "¿Instalar ahora la versión {0}? El juego se vuelve a generar desde tu disco; se conservan partidas y ajustes.",
                "Installer la version {0} maintenant ? Le jeu est régénéré depuis votre disque ; sauvegardes et paramètres sont conservés.",
                "Version {0} jetzt installieren? Das Spiel wird aus deiner Disc neu erzeugt; Spielstände und Einstellungen bleiben erhalten.",
                "Installare ora la versione {0}? Il gioco viene rigenerato dal tuo disco; salvataggi e impostazioni vengono mantenuti." } },
            { "no_disc_for_update", new[] {
                "Version {0} was downloaded and verified. Choose your disc image to finish installing it.",
                "La versión {0} se ha descargado y verificado. Elige tu imagen de disco para terminar de instalarla.",
                "La version {0} a été téléchargée et vérifiée. Choisissez votre image disque pour terminer l'installation.",
                "Version {0} wurde heruntergeladen und geprüft. Wähle dein Disc-Image, um die Installation abzuschließen.",
                "La versione {0} è stata scaricata e verificata. Scegli la tua immagine disco per completare l'installazione." } },
            { "cancel", new[] { "Cancel", "Cancelar", "Annuler", "Abbrechen", "Annulla" } },
        };
    }
}
