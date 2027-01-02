// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import java.util.HashMap;
import java.util.Locale;

/** The launcher's words in the game's five languages: es, en, fr, de, it (the same as the game's menu). */
final class Texts {
    static final String[] LANGUAGES = {"es", "en", "fr", "de", "it"};
    static final String[] LANGUAGE_NAMES = {"Español", "English", "Français", "Deutsch", "Italiano"};
    private static final HashMap<String, String[]> T = new HashMap<>();
    static String lang = "en";

    private static void t(String key, String es, String en, String fr, String de, String it) {
        T.put(key, new String[] {es, en, fr, de, it});
    }

    static String get(String key) {
        String[] v = T.get(key);
        if (v == null) return key;
        for (int i = 0; i < LANGUAGES.length; i++) if (LANGUAGES[i].equals(lang)) return v[i];
        return v[1];
    }

    static String systemLanguage() {
        String l = Locale.getDefault().getLanguage();
        for (String s : LANGUAGES) if (s.equals(l)) return s;
        return "en";
    }

    static {
        t("play", "Jugar", "Play", "Jouer", "Spielen", "Gioca");
        t("edition", "Edición", "Edition", "Édition", "Edition", "Edizione");
        t("choose_disc", "Seleccionar disco", "Choose disc", "Choisir le disque", "Disc auswählen", "Scegli il disco");
        t("settings", "Imagen, sonido, mandos y trucos", "Picture, sound, controllers and cheats", "Image, son, manettes et astuces", "Bild, Ton, Controller und Cheats", "Immagine, audio, controller e trucchi");
        t("settings_hint", "Se abre el menú del propio juego", "Opens the game's own menu", "Ouvre le menu du jeu", "Öffnet das Menü des Spiels", "Apre il menu del gioco");
        t("touch", "Controles táctiles", "Touch controls", "Commandes tactiles", "Touch-Steuerung", "Comandi touch");
        t("saves", "Partidas guardadas", "Saved games", "Sauvegardes", "Spielstände", "Salvataggi");
        t("diagnostics", "Exportar diagnóstico", "Export diagnostics", "Exporter le diagnostic", "Diagnose exportieren", "Esporta diagnostica");
        t("language", "Idioma", "Language", "Langue", "Sprache", "Lingua");
        t("about", "Información", "About", "À propos", "Info", "Informazioni");
        t("exit", "Salir", "Exit", "Quitter", "Beenden", "Esci");
        t("no_disc", "Sin disco. Elige la imagen ISO de tu propio disco.", "No disc. Choose the ISO image of your own disc.", "Aucun disque. Choisissez l'image ISO de votre propre disque.", "Kein Disc. Wähle das ISO-Abbild deiner eigenen Disc.", "Nessun disco. Scegli l'immagine ISO del tuo disco.");
        t("disc_ok", "Disco", "Disc", "Disque", "Disc", "Disco");
        t("disc_unknown", "No es Tekken 5 PAL (SCES-53202) ni NTSC-U (SLUS-21059).", "This is neither Tekken 5 PAL (SCES-53202) nor NTSC-U (SLUS-21059).", "Ce n'est ni Tekken 5 PAL (SCES-53202) ni NTSC-U (SLUS-21059).", "Das ist weder Tekken 5 PAL (SCES-53202) noch NTSC-U (SLUS-21059).", "Non è Tekken 5 PAL (SCES-53202) né NTSC-U (SLUS-21059).");
        t("disc_unreadable", "No se puede leer ese archivo.", "That file cannot be read.", "Impossible de lire ce fichier.", "Diese Datei kann nicht gelesen werden.", "Impossibile leggere il file.");
        t("disc_lost", "El permiso para leer el disco se ha perdido: vuelve a elegirlo.", "The permission to read the disc was lost: choose it again.", "L'autorisation de lire le disque a été perdue : choisissez-le à nouveau.", "Die Leseberechtigung für die Disc ist verloren: wähle sie erneut.", "Il permesso di leggere il disco è andato perso: sceglilo di nuovo.");
        t("touch_mode", "Modo", "Mode", "Mode", "Modus", "Modalità");
        t("touch_auto", "Automático (se ocultan con un mando)", "Automatic (hidden with a controller)", "Automatique (masquées avec une manette)", "Automatisch (mit Controller ausgeblendet)", "Automatico (nascosti con un controller)");
        t("touch_on", "Activados", "On", "Activées", "Ein", "Attivi");
        t("touch_off", "Desactivados", "Off", "Désactivées", "Aus", "Disattivati");
        t("opacity", "Transparencia", "Opacity", "Opacité", "Deckkraft", "Opacità");
        t("size", "Tamaño", "Size", "Taille", "Größe", "Dimensione");
        t("stick", "Stick analógico en lugar de cruceta", "Analog stick instead of D-pad", "Stick analogique au lieu de la croix", "Analogstick statt Steuerkreuz", "Stick analogico al posto della croce");
        t("edit_layout", "Mover botones", "Move buttons", "Déplacer les boutons", "Tasten verschieben", "Sposta i pulsanti");
        t("reset_layout", "Restaurar distribución", "Restore default layout", "Disposition par défaut", "Standardlayout", "Ripristina disposizione");
        t("save", "Guardar", "Save", "Enregistrer", "Speichern", "Salva");
        t("cancel", "Cancelar", "Cancel", "Annuler", "Abbrechen", "Annulla");
        t("close", "Cerrar", "Close", "Fermer", "Schließen", "Chiudi");
        t("edit_hint", "Arrastra cada botón a su sitio.", "Drag each button where you want it.", "Faites glisser chaque bouton.", "Ziehe jede Taste an ihren Platz.", "Trascina ogni pulsante al suo posto.");
        t("export_card", "Exportar la tarjeta de memoria", "Export the memory card", "Exporter la carte mémoire", "Memory Card exportieren", "Esporta la memory card");
        t("import_card", "Importar una tarjeta de memoria", "Import a memory card", "Importer une carte mémoire", "Memory Card importieren", "Importa una memory card");
        t("import_confirm", "La tarjeta actual se guarda antes como copia (memcard1.ps2.bak). ¿Seguir?", "The current card is kept first as a copy (memcard1.ps2.bak). Continue?", "La carte actuelle est d'abord copiée (memcard1.ps2.bak). Continuer ?", "Die aktuelle Karte wird zuerst gesichert (memcard1.ps2.bak). Fortfahren?", "La scheda attuale viene prima copiata (memcard1.ps2.bak). Continuare?");
        t("no_card", "Esta edición aún no tiene tarjeta de memoria.", "This edition has no memory card yet.", "Cette édition n'a pas encore de carte mémoire.", "Diese Edition hat noch keine Memory Card.", "Questa edizione non ha ancora una memory card.");
        t("bad_card", "No es una tarjeta de memoria de PS2 de 8 MB.", "This is not an 8 MB PS2 memory card.", "Ce n'est pas une carte mémoire PS2 de 8 Mo.", "Das ist keine 8-MB-PS2-Memory-Card.", "Non è una memory card PS2 da 8 MB.");
        t("done", "Hecho.", "Done.", "Terminé.", "Erledigt.", "Fatto.");
        t("failed", "No se pudo completar.", "It could not be completed.", "Impossible de terminer.", "Konnte nicht abgeschlossen werden.", "Impossibile completare.");
        t("yes", "Sí", "Yes", "Oui", "Ja", "Sì");
        t("no", "No", "No", "Non", "Nein", "No");
        t("crashed", "La última partida se cerró por un error. Puedes exportar el diagnóstico y enviarlo.", "The last session closed because of an error. You can export the diagnostics and send them.", "La dernière session s'est fermée à cause d'une erreur. Vous pouvez exporter le diagnostic.", "Die letzte Sitzung wurde durch einen Fehler beendet. Du kannst die Diagnose exportieren.", "L'ultima sessione si è chiusa per un errore. Puoi esportare la diagnostica.");
        t("gen_title", "Generar el juego", "Build the game", "Générer le jeu", "Spiel erzeugen", "Generare il gioco");
        t("gen_needed", "El juego todavía no está generado para esta edición: Jugar lo genera desde tu disco.", "The game has not been built for this edition yet: Play builds it from your disc.", "Le jeu n'est pas encore généré pour cette édition : Jouer le génère à partir de ton disque.", "Das Spiel wurde für diese Edition noch nicht erzeugt: Spielen erzeugt es aus deiner Disc.", "Il gioco non è ancora stato generato per questa edizione: Gioca lo genera dal tuo disco.");
        t("gen_explain", "La primera vez, el juego se traduce y se compila en este dispositivo a partir de tu disco. Puede tardar de 20 a 60 minutos: mejor con el dispositivo cargando. Puedes usar otras apps mientras tanto.", "The first time, the game is translated and compiled on this device from your disc. It can take 20 to 60 minutes: best with the device charging. You can use other apps meanwhile.", "La première fois, le jeu est traduit et compilé sur cet appareil à partir de ton disque. Cela peut prendre de 20 à 60 minutes : de préférence en charge. Tu peux utiliser d'autres applis pendant ce temps.", "Beim ersten Mal wird das Spiel auf diesem Gerät aus deiner Disc übersetzt und kompiliert. Das kann 20 bis 60 Minuten dauern: am besten beim Laden. Du kannst währenddessen andere Apps nutzen.", "La prima volta il gioco viene tradotto e compilato su questo dispositivo dal tuo disco. Può richiedere da 20 a 60 minuti: meglio con il dispositivo in carica. Nel frattempo puoi usare altre app.");
        t("gen_normal", "Normal", "Normal", "Normal", "Normal", "Normale");
        t("gen_fast", "Rápido (se calienta más)", "Fast (gets hotter)", "Rapide (chauffe plus)", "Schnell (wird wärmer)", "Veloce (si scalda di più)");
        t("gen_gentle", "Suave", "Gentle", "Doux", "Sanft", "Leggero");
        t("gen_start", "Generar", "Build", "Générer", "Erzeugen", "Genera");
        t("gen_background", "Segundo plano", "Background", "Arrière-plan", "Hintergrund", "In background");
        t("gen_done", "Juego generado y comprobado.", "Game built and checked.", "Jeu généré et vérifié.", "Spiel erzeugt und geprüft.", "Gioco generato e verificato.");
        t("gen_failed", "No se pudo generar el juego.", "The game could not be built.", "Le jeu n'a pas pu être généré.", "Das Spiel konnte nicht erzeugt werden.", "Non è stato possibile generare il gioco.");
        t("gen_step_kit", "Preparando las herramientas", "Preparing the tools", "Préparation des outils", "Werkzeuge werden vorbereitet", "Preparazione degli strumenti");
        t("gen_step_disc", "Leyendo el disco", "Reading the disc", "Lecture du disque", "Disc wird gelesen", "Lettura del disco");
        t("gen_step_translate", "Traduciendo el juego", "Translating the game", "Traduction du jeu", "Spiel wird übersetzt", "Traduzione del gioco");
        t("gen_step_check", "Comprobando el código traducido", "Checking the translated code", "Vérification du code traduit", "Übersetzter Code wird geprüft", "Verifica del codice tradotto");
        t("gen_step_compile", "Compilando", "Compiling", "Compilation", "Kompilieren", "Compilazione");
        t("gen_step_link", "Enlazando y comprobando", "Linking and checking", "Édition des liens et vérification", "Linken und Prüfen", "Collegamento e verifica");
        t("vulkan_missing", "Este dispositivo no declara Vulkan 1.1. IronGS lo necesita: puede que el juego no arranque.", "This device does not report Vulkan 1.1. IronGS needs it: the game may not start.", "Cet appareil n'indique pas Vulkan 1.1. IronGS en a besoin : le jeu peut ne pas démarrer.", "Dieses Gerät meldet kein Vulkan 1.1. IronGS braucht es: das Spiel startet eventuell nicht.", "Questo dispositivo non dichiara Vulkan 1.1. IronGS ne ha bisogno: il gioco potrebbe non avviarsi.");
        t("about_text", "Recompilación nativa de Tekken 5 para Android ARM64: el juego se ejecuta como código ARM64, sin emulador de PS2, sin Wine ni traducción x86. IronGS dibuja con Vulkan. La aplicación no incluye ningún archivo del juego: necesita la imagen de tu propio disco. Sin anuncios, sin telemetría, sin cuentas y sin conexión a Internet.\n\nBeta 1 experimental: el rendimiento todavía no está optimizado y la compatibilidad depende de cada dispositivo. No está certificada en ningún dispositivo.",
          "Native recompilation of Tekken 5 for Android ARM64: the game runs as ARM64 code, with no PS2 emulator, no Wine and no x86 translation. IronGS draws with Vulkan. The app contains no game files: it needs the image of your own disc. No ads, no telemetry, no accounts and no Internet connection.\n\nExperimental Beta 1: performance is not optimised yet and compatibility depends on each device. Not certified on any device.",
          "Recompilation native de Tekken 5 pour Android ARM64 : le jeu s'exécute en code ARM64, sans émulateur PS2, sans Wine ni traduction x86. IronGS dessine avec Vulkan. L'application ne contient aucun fichier du jeu : elle a besoin de l'image de votre propre disque. Sans publicité, sans télémétrie, sans compte et sans connexion Internet.\n\nBêta 1 expérimentale : les performances ne sont pas encore optimisées et la compatibilité dépend de chaque appareil. Certifiée sur aucun appareil.",
          "Native Rekompilierung von Tekken 5 für Android ARM64: Das Spiel läuft als ARM64-Code, ohne PS2-Emulator, ohne Wine und ohne x86-Übersetzung. IronGS zeichnet mit Vulkan. Die App enthält keine Spieldateien: Sie braucht das Abbild deiner eigenen Disc. Keine Werbung, keine Telemetrie, keine Konten, keine Internetverbindung.\n\nExperimentelle Beta 1: Die Leistung ist noch nicht optimiert, die Kompatibilität hängt vom Gerät ab. Auf keinem Gerät zertifiziert.",
          "Ricompilazione nativa di Tekken 5 per Android ARM64: il gioco gira come codice ARM64, senza emulatore PS2, senza Wine e senza traduzione x86. IronGS disegna con Vulkan. L'app non contiene file del gioco: serve l'immagine del tuo disco. Niente pubblicità, telemetria, account o connessione Internet.\n\nBeta 1 sperimentale: le prestazioni non sono ancora ottimizzate e la compatibilità dipende dal dispositivo. Non certificata su alcun dispositivo.");
        t("licenses", "Licencias", "Licences", "Licences", "Lizenzen", "Licenze");
        t("controls_help", "Menú del juego: botón Menú, Atrás, o Select + Start durante 1 s (también L3 + R3 con mando).", "Game menu: Menu button, Back, or Select + Start for 1 s (also L3 + R3 with a controller).", "Menu du jeu : bouton Menu, Retour, ou Select + Start pendant 1 s (aussi L3 + R3 avec une manette).", "Spielmenü: Menü-Taste, Zurück oder Select + Start 1 s lang (auch L3 + R3 mit Controller).", "Menu del gioco: pulsante Menu, Indietro, o Select + Start per 1 s (anche L3 + R3 con un controller).");
        t("controllers_seen", "Mandos conectados", "Connected controllers", "Manettes connectées", "Verbundene Controller", "Controller collegati");
        t("none", "ninguno", "none", "aucune", "keiner", "nessuno");
    }
}
