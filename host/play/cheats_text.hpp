// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The IronCheats page in the menu's five languages, in the menu's own way (menu_text.hpp): Spanish is the source.
// Labels under 27 characters, help texts under two lines of 76, messages under 78.
#pragma once

#include <array>
#include <string>
#include <unordered_map>

namespace t5::play {

inline const std::unordered_map<std::string, std::array<const char *, 4>> &cheats_table() {
    // es -> en, fr, de, it
    static const std::unordered_map<std::string, std::array<const char *, 4>> table = {
        {"IronCheats / Trucos", {"IronCheats / Cheats", "IronCheats / Codes", "IronCheats / Cheats", "IronCheats / Trucchi"}},
        {"IRONCHEATS / TRUCOS", {"IRONCHEATS / CHEATS", "IRONCHEATS / CODES", "IRONCHEATS / CHEATS", "IRONCHEATS / TRUCCHI"}},
        {"CAMBIO PERMANENTE", {"PERMANENT CHANGE", "CHANGEMENT PERMANENT", "DAUERHAFTE ÄNDERUNG", "MODIFICA PERMANENTE"}},
        {"RESTAURAR UNA COPIA", {"RESTORE A BACKUP", "RESTAURER UNE COPIE", "SICHERUNG WIEDERHERSTELLEN", "RIPRISTINA UNA COPIA"}},
        {"Daño, vida, tiempo, personajes y dinero. Todo apagado por defecto.", {"Damage, health, time, fighters and money. Everything off by default.", "Dégâts, vie, temps, personnages et argent. Tout est désactivé par défaut.", "Schaden, Leben, Zeit, Kämpfer und Geld. Standardmäßig alles aus.", "Danni, vita, tempo, personaggi e denaro. Tutto spento di serie."}},
        {"apagados", {"off", "désactivés", "aus", "spenti"}},
        {"Trucos activados", {"Cheats on", "Codes activés", "Cheats an", "Trucchi attivi"}},
        {"Interruptor general. Apagado, el juego es exactamente el original. Al usar un truco, la sesión deja de guardarse en la tarjeta.", {"Main switch. Off, the game is exactly the original. Once a cheat is used, the session is no longer saved to the card.", "Interrupteur général. Désactivé, le jeu est l'original. Dès qu'un code sert, la session n'est plus sauvegardée sur la carte.", "Hauptschalter. Aus ist das Spiel das Original. Sobald ein Cheat wirkt, wird die Sitzung nicht mehr auf die Karte gespeichert.", "Interruttore generale. Spento, il gioco è l'originale. Usato un trucco, la sessione non si salva più sulla card."}},
        {"Guardado de la partida", {"Game saving", "Sauvegarde de la partie", "Spielstand speichern", "Salvataggio della partita"}},
        {"Con un truco activo, nada de lo que guarde el juego en esta sesión llega a la tarjeta, hasta reiniciar sin trucos. Guarda antes tu partida.", {"With a cheat on, nothing the game saves this session reaches the card, until a restart without cheats. Save your game first.", "Avec un code actif, rien de ce que le jeu sauvegarde cette session n'atteint la carte, jusqu'au redémarrage sans codes. Sauvegardez avant.", "Mit einem Cheat erreicht nichts, was das Spiel in dieser Sitzung speichert, die Karte, bis zum Neustart ohne Cheats. Vorher speichern.", "Con un trucco attivo, nulla di ciò che il gioco salva in questa sessione arriva alla card, fino al riavvio senza trucchi. Salva prima."}},
        {"se restaurará una copia al reiniciar", {"a backup is restored at restart", "une copie sera restaurée au redémarrage", "beim Neustart wird eine Sicherung zurückgeholt", "una copia sarà ripristinata al riavvio"}},
        {"NO en esta sesión", {"NOT this session", "NON cette session", "NICHT in dieser Sitzung", "NO in questa sessione"}},
        {"NO SE GUARDA EN LA TARJETA", {"NOT SAVED TO THE CARD", "PAS SAUVEGARDÉ SUR LA CARTE", "NICHT AUF DIE KARTE GESPEICHERT", "NON SALVATO SULLA CARD"}},
        {"guardados retenidos: ", {"saves held: ", "sauvegardes retenues : ", "zurückgehaltene Speicherungen: ", "salvataggi trattenuti: "}},
        {"En esta sesión se usaron trucos. Guardados retenidos desde entonces: ", {"Cheats were used this session. Saves held back since then: ", "Des codes ont servi cette session. Sauvegardes retenues depuis : ", "In dieser Sitzung wurden Cheats benutzt. Seitdem zurückgehaltene Speicherungen: ", "In questa sessione sono stati usati trucchi. Salvataggi trattenuti da allora: "}},
        {". No han llegado a tu tarjeta de memoria, que conserva lo último que guardaste sin trucos.", {". They did not reach your memory card, which keeps what you last saved without cheats.", ". Elles n'ont pas atteint votre carte mémoire, qui garde votre dernière sauvegarde faite sans codes.", ". Sie haben deine Memory Card nicht erreicht; dort bleibt, was du zuletzt ohne Cheats gespeichert hast.", ". Non sono arrivati alla tua memory card, che conserva l'ultimo salvataggio fatto senza trucchi."}},
        {"Daño de P1", {"P1 damage", "Dégâts de J1", "Schaden von S1", "Danni di G1"}},
        {"Daño de P2", {"P2 damage", "Dégâts de J2", "Schaden von S2", "Danni di G2"}},
        {"Multiplica el daño que hace el jugador 1. Se aplica al golpe siguiente.", {"Multiplies the damage player 1 deals. Applies from the next hit.", "Multiplie les dégâts du joueur 1. S'applique au coup suivant.", "Vervielfacht den Schaden von Spieler 1. Gilt ab dem nächsten Treffer.", "Moltiplica i danni del giocatore 1. Vale dal colpo successivo."}},
        {"Multiplica el daño que hace el jugador 2. Se aplica al golpe siguiente.", {"Multiplies the damage player 2 deals. Applies from the next hit.", "Multiplie les dégâts du joueur 2. S'applique au coup suivant.", "Vervielfacht den Schaden von Spieler 2. Gilt ab dem nächsten Treffer.", "Moltiplica i danni del giocatore 2. Vale dal colpo successivo."}},
        {"Vida infinita P1", {"Infinite health P1", "Vie infinie J1", "Unendlich Leben S1", "Vita infinita G1"}},
        {"Vida infinita P2", {"Infinite health P2", "Vie infinie J2", "Unendlich Leben S2", "Vita infinita G2"}},
        {"El jugador 1 no pierde vida. Los golpes y sus efectos se ven igual.", {"Player 1 loses no health. Hits and their effects look the same.", "Le joueur 1 ne perd pas de vie. Les coups et leurs effets restent visibles.", "Spieler 1 verliert kein Leben. Treffer und Effekte sehen gleich aus.", "Il giocatore 1 non perde vita. Colpi ed effetti si vedono uguali."}},
        {"El jugador 2 no pierde vida. Los golpes y sus efectos se ven igual.", {"Player 2 loses no health. Hits and their effects look the same.", "Le joueur 2 ne perd pas de vie. Les coups et leurs effets restent visibles.", "Spieler 2 verliert kein Leben. Treffer und Effekte sehen gleich aus.", "Il giocatore 2 non perde vita. Colpi ed effetti si vedono uguali."}},
        {"KO de un golpe P1", {"One-hit KO P1", "KO en un coup J1", "K.o. mit 1 Treffer S1", "KO in un colpo G1"}},
        {"KO de un golpe P2", {"One-hit KO P2", "KO en un coup J2", "K.o. mit 1 Treffer S2", "KO in un colpo G2"}},
        {"Cualquier daño que haga el jugador 1 deja al rival sin vida.", {"Any damage player 1 deals leaves the opponent with no health.", "Tout dégât du joueur 1 vide la vie de l'adversaire.", "Jeder Schaden von Spieler 1 nimmt dem Gegner das ganze Leben.", "Qualsiasi danno del giocatore 1 lascia l'avversario senza vita."}},
        {"Cualquier daño que haga el jugador 2 deja al rival sin vida.", {"Any damage player 2 deals leaves the opponent with no health.", "Tout dégât du joueur 2 vide la vie de l'adversaire.", "Jeder Schaden von Spieler 2 nimmt dem Gegner das ganze Leben.", "Qualsiasi danno del giocatore 2 lascia l'avversario senza vita."}},
        {"Tiempo infinito", {"Infinite time", "Temps infini", "Unendlich Zeit", "Tempo infinito"}},
        {"El reloj del asalto no avanza. El ritmo del juego no cambia.", {"The round clock does not run. The game's pace does not change.", "Le chrono du round s'arrête. Le rythme du jeu ne change pas.", "Die Rundenuhr läuft nicht. Das Spieltempo ändert sich nicht.", "Il cronometro del round non scorre. Il ritmo del gioco non cambia."}},
        {"   ajuste fino", {"   fine tuning", "   réglage fin", "   Feineinstellung", "   regolazione fine"}},
        {"De 0,05 en 0,05, entre x0,1 y x10. Se aplica al golpe siguiente.", {"In steps of 0.05, from x0.1 to x10. Applies from the next hit.", "Par pas de 0,05, de x0,1 à x10. S'applique au coup suivant.", "In Schritten von 0,05, von x0,1 bis x10. Gilt ab dem nächsten Treffer.", "A passi di 0,05, da x0,1 a x10. Vale dal colpo successivo."}},
        {"Desbloquear personajes", {"Unlock fighters", "Débloquer personnages", "Kämpfer freischalten", "Sblocca personaggi"}},
        {"Solo esta sesión: se ven al volver a la selección de personaje. La tarjeta no cambia.", {"This session only: seen at the next character select. The card does not change.", "Cette session : visibles au prochain choix de personnage. La carte ne change pas.", "Nur diese Sitzung: bei der nächsten Kämpferwahl sichtbar. Die Karte bleibt gleich.", "Solo questa sessione: visibili alla prossima scelta del personaggio. La card non cambia."}},
        {"ya desbloqueados", {"already unlocked", "déjà débloqués", "schon frei", "già sbloccati"}},
        {"temporal", {"temporary", "temporaire", "vorübergehend", "temporaneo"}},
        {"con el juego en marcha", {"while the game runs", "jeu en cours", "bei laufendem Spiel", "a gioco avviato"}},
        {"Disponible con el juego en marcha (F1 durante la partida).", {"Available while the game runs (F1 during play).", "Disponible avec le jeu lancé (F1 pendant la partie).", "Verfügbar bei laufendem Spiel (F1 während des Spiels).", "Disponibile a gioco avviato (F1 durante la partita)."}},
        {"Dinero", {"Money", "Argent", "Geld", "Denaro"}},
        {"Izquierda y derecha: cantidad. Intro: aplicarla solo en esta sesión. La tarjeta no cambia.", {"Left and right: amount. Enter: apply it for this session only. The card does not change.", "Gauche et droite : montant. Entrée : l'appliquer pour cette session. La carte ne change pas.", "Links und rechts: Betrag. Enter: nur für diese Sitzung. Die Karte bleibt gleich.", "Sinistra e destra: importo. Invio: solo per questa sessione. La card non cambia."}},
        {"Hacer permanente...", {"Make permanent...", "Rendre permanent...", "Dauerhaft machen...", "Rendi permanente..."}},
        {"Guardar personajes y dinero en tu partida, con copia de seguridad antes.", {"Keep fighters and money in your save, with a backup first.", "Garder personnages et argent dans ta sauvegarde, après une copie.", "Kämpfer und Geld im Spielstand behalten, vorher mit Sicherung.", "Tenere personaggi e denaro nel salvataggio, con copia prima."}},
        {"Restaurar una copia...", {"Restore a backup...", "Restaurer une copie...", "Sicherung zurück...", "Ripristina una copia..."}},
        {"Devolver la tarjeta de memoria a una copia anterior. Se aplica al reiniciar el juego.", {"Return the memory card to an earlier backup. Done when the game restarts.", "Remettre la carte mémoire à une copie antérieure. Appliqué au redémarrage.", "Die Memory Card auf eine frühere Sicherung setzen. Beim Neustart.", "Riportare la memory card a una copia precedente. Al riavvio del gioco."}},
        {"Restablecer trucos", {"Reset cheats", "Réinitialiser codes", "Cheats zurücksetzen", "Ripristina trucchi"}},
        {"Todos los trucos a sus valores originales (x1, no). El interruptor no cambia.", {"Every cheat to its original value (x1, no). The main switch stays.", "Tous les codes à leur valeur d'origine (x1, non). L'interrupteur reste.", "Alle Cheats auf Ursprungswert (x1, nein). Der Hauptschalter bleibt.", "Tutti i trucchi al valore originale (x1, no). L'interruttore resta."}},
        {"Trucos restablecidos.", {"Cheats reset.", "Codes réinitialisés.", "Cheats zurückgesetzt.", "Trucchi ripristinati."}},
        {"Con trucos en la sesión, lo que guarde el juego se queda fuera de tu tarjeta hasta reiniciar.", {"With cheats in the session, what the game saves stays off your card until restart.", "Avec des codes dans la session, les sauvegardes restent hors de ta carte jusqu'au redémarrage.", "Mit Cheats in der Sitzung bleibt Gespeichertes bis zum Neustart von der Karte fern.", "Con trucchi nella sessione, i salvataggi restano fuori dalla card fino al riavvio."}},
        {"se restaurará al reiniciar", {"restored at restart", "restaurée au redémarrage", "beim Neustart zurück", "ripristino al riavvio"}},
        {"protegida en esta sesión", {"protected this session", "protégée cette session", "diese Sitzung geschützt", "protetta in questa sessione"}},
        {"normal", {"normal", "normale", "normal", "normale"}},
        {"Los personajes ocultos del juego original, como al completar sus modos.", {"The original game's hidden fighters, as when its modes are completed.", "Les personnages cachés du jeu d'origine, comme en finissant ses modes.", "Die versteckten Kämpfer des Originals, wie nach Abschluss seiner Modi.", "I personaggi nascosti del gioco originale, come completandone le modalità."}},
        {"La cantidad que quedará en la partida.", {"The amount your save will keep.", "Le montant que gardera la sauvegarde.", "Der Betrag, der im Spielstand bleibt.", "L'importo che resterà nel salvataggio."}},
        {"CONFIRMAR Y COPIAR", {"CONFIRM AND BACK UP", "CONFIRMER ET COPIER", "BESTÄTIGEN UND SICHERN", "CONFERMA E COPIA"}},
        {"Copia la tarjeta y cambia la partida. Luego guarda en el juego: OPCIONES, TARJETA DE MEMORIA.", {"Backs up the card and changes the save. Then save in the game: OPTIONS, MEMORY CARD.", "Copie la carte et change la sauvegarde. Puis sauvegarde en jeu : OPTIONS, CARTE MÉMOIRE.", "Sichert die Karte und ändert den Spielstand. Dann im Spiel speichern: OPTIONEN, MEMORY CARD.", "Copia la card e cambia il salvataggio. Poi salva nel gioco: OPZIONI, MEMORY CARD."}},
        {"Cancelar", {"Cancel", "Annuler", "Abbrechen", "Annulla"}},
        {"No cambia nada.", {"Changes nothing.", "Ne change rien.", "Ändert nichts.", "Non cambia nulla."}},
        {"Anular la restauración", {"Cancel the restore", "Annuler la restauration", "Wiederherstellen abbrechen", "Annulla il ripristino"}},
        {"La tarjeta se queda como está.", {"The card stays as it is.", "La carte reste telle quelle.", "Die Karte bleibt, wie sie ist.", "La card resta com'è."}},
        {"Restauración anulada.", {"Restore cancelled.", "Restauration annulée.", "Wiederherstellen abgebrochen.", "Ripristino annullato."}},
        {"Intro: restaurar esta copia al reiniciar el juego. La tarjeta actual se copia antes.", {"Enter: restore this backup when the game restarts. The current card is backed up first.", "Entrée : restaurer cette copie au redémarrage. La carte actuelle est copiée avant.", "Enter: diese Sicherung beim Neustart zurückholen. Die aktuelle Karte wird vorher gesichert.", "Invio: ripristina questa copia al riavvio. La card attuale viene copiata prima."}},
        {"Se restaurará al reiniciar el juego (REINICIAR EL JUEGO).", {"It will be restored when the game restarts (RESTART THE GAME).", "Restaurée au redémarrage du jeu (REDÉMARRER LE JEU).", "Wird beim Neustart zurückgeholt (SPIEL NEU STARTEN).", "Ripristino al riavvio del gioco (RIAVVIA IL GIOCO)."}},
        {"No hay copias todavía", {"No backups yet", "Pas encore de copies", "Noch keine Sicherungen", "Ancora nessuna copia"}},
        {"Las crea IronCheats antes de cada cambio permanente.", {"IronCheats makes one before every permanent change.", "IronCheats en fait une avant chaque changement permanent.", "IronCheats legt vor jeder dauerhaften Änderung eine an.", "IronCheats ne crea una prima di ogni modifica permanente."}},
        {"Hecho solo en esta sesión: lo que guarde el juego no llegará a la tarjeta.", {"Done for this session only: what the game saves will not reach the card.", "Fait pour cette session : les sauvegardes n'atteindront pas la carte.", "Nur für diese Sitzung: Gespeichertes erreicht die Karte nicht.", "Fatto solo per questa sessione: i salvataggi non arriveranno alla card."}},
        {"Hace falta la tarjeta de memoria (Sistema y diagnóstico).", {"The memory card is needed (System and diagnostics).", "Il faut la carte mémoire (Système et diagnostic).", "Die Memory Card wird gebraucht (System und Diagnose).", "Serve la memory card (Sistema e diagnostica)."}},
        {"Ya se usaron trucos en esta sesión: apágalos, reinicia el juego y vuelve.", {"Cheats were used this session: turn them off, restart the game, come back.", "Codes déjà utilisés : désactive-les, redémarre le jeu et reviens.", "Cheats wurden genutzt: ausschalten, Spiel neu starten, zurückkommen.", "Trucchi già usati: spegnili, riavvia il gioco e torna qui."}},
        {"Hecho, con copia. Guárdalo en el juego: OPCIONES, TARJETA DE MEMORIA.", {"Done, backed up. Save it in the game: OPTIONS, MEMORY CARD.", "Fait, avec copie. Sauvegarde en jeu : OPTIONS, CARTE MÉMOIRE.", "Erledigt, gesichert. Im Spiel speichern: OPTIONEN, MEMORY CARD.", "Fatto, con copia. Salva nel gioco: OPZIONI, MEMORY CARD."}},
        {"No se hizo nada: valor fuera de los límites.", {"Nothing done: value out of range.", "Rien fait : valeur hors limites.", "Nichts getan: Wert außerhalb der Grenzen.", "Nulla fatto: valore fuori dai limiti."}},
        {"Tarjeta protegida", {"Card protected", "Carte protégée", "Karte geschützt", "Card protetta"}},
        {"IronCheats: la copia que se iba a restaurar ya no es válida. La tarjeta no se ha tocado.", {"IronCheats: the backup to restore is no longer valid. The card was not touched.", "IronCheats : la copie à restaurer n'est plus valide. La carte n'a pas été touchée.", "IronCheats: Die Sicherung ist nicht mehr gültig. Die Karte wurde nicht verändert.", "IronCheats: la copia da ripristinare non è più valida. La card non è stata toccata."}},
        {"IronCheats: no se pudo guardar la tarjeta actual antes de restaurar. No se ha tocado.", {"IronCheats: the current card could not be backed up before restoring. Not touched.", "IronCheats : impossible de copier la carte actuelle avant restauration. Non touchée.", "IronCheats: Die aktuelle Karte ließ sich nicht sichern. Nicht verändert.", "IronCheats: impossibile copiare la card attuale prima del ripristino. Non toccata."}},
        {"IronCheats: no se pudo preparar la restauración. La tarjeta no se ha tocado.", {"IronCheats: the restore could not be prepared. The card was not touched.", "IronCheats : la restauration n'a pas pu être préparée. Carte non touchée.", "IronCheats: Wiederherstellen nicht vorbereitet. Die Karte wurde nicht verändert.", "IronCheats: ripristino non preparato. La card non è stata toccata."}},
        {"IronCheats: no se pudo restaurar la tarjeta. No se ha tocado.", {"IronCheats: the card could not be restored. It was not touched.", "IronCheats : la carte n'a pas pu être restaurée. Non touchée.", "IronCheats: Die Karte ließ sich nicht zurückholen. Nicht verändert.", "IronCheats: impossibile ripristinare la card. Non toccata."}},
    };
    return table;
}

// Pieces of longer texts (a number, a file name, an error after them): each one found is translated where it is.
inline const std::array<std::array<const char *, 5>, 12> &cheats_pieces() {
    static const std::array<std::array<const char *, 5>, 12> pieces = {{
        {"NO: ", "NO: ", "NON : ", "NEIN: ", "NO: "},
        {" retenidos", " held", " retenues", " zurückgehalten", " trattenuti"},
        {"activos: ", "on: ", "actifs : ", "an: ", "attivi: "},
        {"No se puede: ", "Not possible: ", "Impossible : ", "Nicht möglich: ", "Non possibile: "},
        {"No se hizo nada: ", "Nothing done: ", "Rien fait : ", "Nichts getan: ", "Nulla fatto: "},
        {"no hay una tarjeta de memoria válida que copiar", "there is no valid memory card to back up", "pas de carte mémoire valide à copier", "keine gültige Memory Card zum Sichern", "nessuna memory card valida da copiare"},
        {"la copia no es una tarjeta completa", "the backup is not a whole card", "la copie n'est pas une carte complète", "die Sicherung ist keine ganze Karte", "la copia non è una card completa"},
        {"esa copia no es una tarjeta completa", "that backup is not a whole card", "cette copie n'est pas une carte complète", "diese Sicherung ist keine ganze Karte", "quella copia non è una card completa"},
        {"no se pudo anotar la restauración", "the restore could not be noted", "la restauration n'a pas pu être notée", "das Wiederherstellen ließ sich nicht vormerken", "impossibile annotare il ripristino"},
        {"no se pudo copiar ", "could not copy ", "copie impossible de ", "nicht kopierbar: ", "impossibile copiare "},
        {"no se pudo crear ", "could not create ", "création impossible de ", "nicht erstellbar: ", "impossibile creare "},
        {"IronCheats: tarjeta restaurada desde la copia ", "IronCheats: card restored from the backup ", "IronCheats : carte restaurée depuis la copie ", "IronCheats: Karte zurückgeholt aus der Sicherung ", "IronCheats: card ripristinata dalla copia "},
    }};
    return pieces;
}

// false when the text is not one of IronCheats'.
inline bool cheats_text(const std::string &es, int lang, std::string &out) {
    const auto &t = cheats_table();
    if (const auto it = t.find(es); it != t.end()) {
        out = it->second[static_cast<std::size_t>(lang)];
        return true;
    }
    bool found = false;
    out = es;
    for (const auto &p : cheats_pieces()) {
        const std::string from = p[0];
        if (const auto at = out.find(from); at != std::string::npos) out.replace(at, from.size(), p[static_cast<std::size_t>(lang) + 1]), found = true;
    }
    // A cheat's name and its factor, as the badge writes them.
    for (const auto &[from, to] : t)
        if (!found && es.size() > from.size() && es.compare(0, from.size(), from) == 0 && es[from.size()] == ' ') out = std::string(to[static_cast<std::size_t>(lang)]) + es.substr(from.size()), found = true;
    return found;
}

}  // namespace t5::play
