<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp: Ein Konsolenprogramm läuft durch die Engine und kommt als moderne native Anwendung heraus" width="100%"></p>

<div align="center">

### Rekompiliert. Optimiert. Bewahrt.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, Vorabversion 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (experimentell)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Preview 1 (experimentell)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Apache-Lizenz 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Version 1.0.1 (Vorabversion) für Windows x64 herunterladen" width="420"></a>

**[Version 1.0.1 herunterladen](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [So wird sie installiert](#installation-und-einrichtung) · [Versionshinweise](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**Version 1.0.1 für Windows x64 ist eine Vorabversion**: In unseren Tests läuft sie, aber sie wurde noch nicht auf einem frisch installierten Windows oder zwischen zwei getrennten PCs ausprobiert. Die letzte als stabil markierte Version ist [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), ohne Online-Spiel und ohne NTSC-U. Für die experimentellen Vorschauversionen für [Linux](#linux-preview-1-experimentell) und [Android](#android-arm64-preview-1-experimentell) gibt es derzeit keinen Download.

</div>

Tekken 5 Native Recomp macht aus dem PlayStation-2-Programm von Tekken 5 eine native Windows-Anwendung. **Zwei Ausgaben, eingebaute Cheats, Online-Spiel und ein Launcher für alles**, auf einer Engine, die für diese Aufgabe entstanden ist.

Es ist weder ein Emulator noch ein Remake: Dein PC übersetzt das Programm des Spiels selbst, einmal und vor dem Spielen, in Code, den dein Prozessor direkt ausführt.

> [!IMPORTANT]
> **Du brauchst deine eigene Kopie des Spiels.** Das Paket enthält den Launcher, die Engine und die Werkzeuge, um das Spiel vorzubereiten. Es enthält kein Programm des Spiels, kein Disc-Image, keine Modelle, Texturen, Klänge, Filme oder Arenen und kein BIOS: All das kommt aus deinem eigenen Disc-Image.

*Ein unabhängiges Projekt von Fans. Weder mit Bandai Namco Entertainment noch mit Sony Interactive Entertainment verbunden, von ihnen gebilligt oder unterstützt.*

## Inhalt

- **Was es bietet:** [Dual Edition](#dual-edition-zwei-versionen-ein-erlebnis) · [IronCheats](#ironcheats-spiel-wie-du-willst) · [IronNet](#ironnet-eine-neue-mehrspieler-dimension) · [So spielst du online](#so-spielst-du-online) · [Integrated Launcher](#integrated-launcher-alles-an-einem-ort) · [Originalinhalt](#originalinhalt-bewahrt) · [Neuheiten](#neu-in-101)
- **Installieren und spielen:** [Plattformen und Anforderungen](#plattformen-und-systemanforderungen) · [Linux Preview](#linux-preview-1-experimentell) · [Android Preview](#android-arm64-preview-1-experimentell) · [Installation](#installation-und-einrichtung) · [Update](#update-von-früheren-versionen) · [Bild und Steuerung](#bildeinstellungen-und-steuerung) · [Probleme lösen](#häufige-probleme-lösen) · [Bekannte Einschränkungen](#bekannte-einschränkungen)
- **Wie es gemacht ist:** [Technik](#die-technik-dahinter) · [Leistung](#leistung-und-kompatibilität) · [Bauen](#aus-dem-quellcode-bauen) · [Lizenzen und rechtliche Hinweise](#lizenzen-danksagung-und-rechtliche-hinweise)

## Dual Edition: zwei Versionen, ein Erlebnis

<p align="center"><img src="docs/assets/readme/dual-edition.svg" alt="Zwei Discs, PAL und NTSC-U, gehen jede ihren Weg und treffen sich auf einer gemeinsamen Native-Recomp-Plattform" width="100%"></p>

Die europäische und die amerikanische Ausgabe des Spiels, **beide in einem einzigen Download**. Mehr musst du weder auswählen noch besorgen: Gib dem Launcher deine Disc, und er weiß, welche es ist.

| | PAL (Europa) | NTSC-U (Amerika) |
|---|---|---|
| Disc | SCES-53202 | SLUS-21059 |
| Natives Programm | Erzeugt dein PC | Erzeugt dein PC |
| Videomodi | Progressiv 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressiv 60 Hz, NTSC 60 Hz |
| Deine Spielstände und Einstellungen | `user` | `user/ntsc-u` |

- **Ein natives Programm für jede Ausgabe**, nicht eines, das der anderen nur angeglichen wurde.
- **Getrennte Einstellungen und Memory Cards.** Du kannst beide Ausgaben in derselben Installation nutzen, und keine rührt die Spielstände der anderen an.
- **Standardmäßig progressives Bild** bei beiden. Die Originalmodi bleiben in den Einstellungen.

Die [genauen Disc-Images](#plattformen-und-systemanforderungen) stehen weiter unten. Andere Regionen und Versionen werden abgelehnt, und der Launcher sagt, warum.

## IronCheats: spiel, wie du willst

<p align="center"><img src="docs/assets/readme/ironcheats.svg" alt="Ein Bedienfeld, verbunden mit einem Schild, der eine Memory Card schützt" width="100%"></p>

Cheats, die für dieses Spiel gemacht und fest eingebaut sind, ohne fremde Werkzeuge. Du findest sie im Launcher und im Menü, das F1 während des Spiels öffnet.

- **Unendliche Energie**, für Spieler 1, Spieler 2 oder beide.
- **Schadensmultiplikator** für jeden Spieler, von einem Zehntel bis zum Zehnfachen.
- **KO mit einem Treffer** für jeden Spieler.
- **Unendliche Zeit**: Die Uhr der Runde bleibt stehen, die Geschwindigkeit des Spiels ändert sich nicht.
- **Alle Kämpfer**, auch Devil Jin, solange der Cheat an ist. Über das F1-Menü kannst du außerdem Geld und die versteckten Kämpfer dauerhaft in deinem Spielstand behalten, Devil Jin aber nicht: Ihn muss man sich noch im Spiel verdienen.

**Deine Spielstände sind geschützt.** Sobald ein Cheat wirkt, gelangt nichts, was das Spiel in dieser Sitzung speichert, auf deine Memory Card, und der Bildschirm zeigt es an. Beende das Spiel, und deine Karte ist wie zuvor. Willst du Geld oder Kämpfer behalten, wähle die dauerhafte Änderung: Sie ist nur in einer Sitzung ohne Kampf-Cheats erlaubt und legt zuerst eine geprüfte Kopie deiner Karte an. Du kannst zu jeder Kopie zurückkehren.

Alles ist aus, bis du es einschaltest. Cheats wirken nur in Tekken 5, nicht in Arcade History oder Devil Within, und niemals online.

## IronNet: eine neue Mehrspieler-Dimension

<p align="center"><img src="docs/assets/readme/ironnet.svg" alt="Zwei Computer tauschen die Tasten der Spieler aus und halten dieselbe Zeit" width="100%"></p>

Kämpfe gegen eine andere Person, jeder an seinem eigenen PC. **Du brauchst kein Konto.**

### So spielst du online

**Bevor es losgeht, braucht ihr beide:**

- Die Windows-Version **1.0.1, ihr beide**. Zwei verschiedene Versionen können nicht zusammen spielen, und die Vorschauversionen für Linux und Android haben kein Online-Spiel.
- Die **gleiche Ausgabe** des Spiels: beide PAL oder beide NTSC-U.
- Das Spiel läuft bei euch schon: Wenn du auf Spielen drücken und kämpfen kannst, bist du bereit.

**Im selben Haus oder im selben Netz**

1. Öffnet beide den Launcher und geht zu **Online**.
2. Beim ersten Mal steht dort, was der andere Spieler sehen wird. Wählt **Nur suchen**. Fragt Windows um Erlaubnis, erlaubt es nur für private Netze.
3. Drückt beide auf **Schnelles Spiel**. Der Kampf beginnt von selbst.

**Jeder bei sich zu Hause**

1. Ihr braucht einen *Treffdienst*: die Stelle im Internet, an der sich die beiden PCs finden. Das Projekt hat zurzeit keinen öffentlichen; eine Spieler-Community kann dir ihre Textzeile geben.
2. Öffnet beide **Online**, **Weitere Optionen**, **Treffdienst** und fügt dieselbe Zeile ein.
3. Drücke auf **Schnelles Spiel**, um gegen irgendjemanden zu spielen, oder folge den nächsten Schritten, um gegen einen Freund zu spielen.

**So lädst du einen Freund ein**

1. Drücke auf **Raum erstellen**.
2. Drücke bei **Einladungslink** auf **Kopieren** und schicke ihn deinem Freund in einer privaten Nachricht.
3. Dein Freund geht zu **Online**, **Mit Einladung beitreten** und fügt ihn ein. Beginnt der Kampf nicht von selbst, drücke auf **Kampf beginnen**.

**Während des Spiels**

- Wähle deinen Kämpfer wie immer. Online sind alle offen, auch die, die du nicht freigeschaltet hast.
- Niemand kann mitten im Kampf pausieren. Für eine Revanche macht ihr im Duell einfach weiter.
- Zum Verlassen drückst du zweimal Esc oder hältst am Controller Select und Start gedrückt.
- Dein Spielstand bleibt unberührt, und die Cheats sind aus.

> [!WARNING]
> **Das Online-Spiel wird noch getestet.** Wir haben es nur mit zwei Kopien des Spiels auf einem PC ausprobiert, nicht zwischen zwei Wohnungen. Es kann scheitern oder keine Verbindung finden.
>
> **Spiele mit Leuten, denen du vertraust.** Die beiden PCs verbinden sich meist direkt, dein Gegner kann also deine IP-Adresse sehen. Mit einem Treffdienst kannst du das unter Online, Weitere Optionen, **Meine IP-Adresse verbergen** vermeiden.

Möchtest du einen Treffdienst für deine Community betreiben? [So geht es](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

### Welchen Modus wählen

**Wenn du unsicher bist, ändere nichts:** Der Launcher nutzt schon den empfohlenen. Die anderen stehen unter Online, Weitere Optionen, und ihr müsst beide denselben wählen.

<p align="center"><img src="docs/assets/readme/ironnet-sync.svg" alt="Delay (Verzögerung) wartet auf jede Taste; Rollback geht zurück und wiederholt zwei Bilder, wenn eine zu spät kommt; Adaptive (Adaptiv) wechselt die Methode nur zwischen zwei Kämpfen" width="100%"></p>

- **Verzögerung, auch Delay (empfohlen).** Das ruhigste Bild. Sie passt sich von selbst an eure Verbindung an.
- **Rollback (experimentell).** Die Tasten reagieren schneller, aber das Bild kann ruckeln.
- **Adaptiv, auch Adaptive (experimentell).** Beginnt mit Verzögerung und kann zwischen zwei Kämpfen zu Rollback wechseln, nie während eines Kampfes.

## Integrated Launcher: alles an einem Ort

<p align="center"><img src="docs/assets/readme/integrated-launcher.svg" alt="Ein zentraler Startknopf, verbunden mit der Disc, dem Bild, dem Benchmark, dem Schutz, dem Netz, der Memory Card, den Updates und den Einstellungen" width="100%"></p>

Zum Spielen brauchst du kein technisches Wissen. Launcher und Spiel sind ein Programm und ein Fenster; es spricht **fünf Sprachen** und lässt sich mit **Controller, Tastatur oder Maus** bedienen.

- **Deine Disc**: Du wählst sie einmal; der Launcher erkennt die Ausgabe und bereitet das Spiel daraus vor.
- **Dein Bild**: Videomodus, Bildformat, Skalierung sowie interne und Ausgabeauflösung, jede für sich.
- **IronAdvisor**: Die Seite *Benchmark* misst deinen PC und empfiehlt Einstellungen.
- **IronCheats und IronNet**: Beide haben ihre eigene Seite.
- **Deine Spielstände**: Sie bleiben in deinem Ordner `user`, und jeder dauerhafte Cheat legt vorher eine Kopie der Memory Card an.
- **Updates**: Der Launcher fragt, bevor er sie installiert, und *Version wiederherstellen* bringt dich zu der zurück, die du hattest.
- **Wenn etwas schiefgeht**: Startet eine neue Version nicht, kommt die vorherige von selbst zurück.

Die **automatische Wahl** passt für fast alle: Du kannst spielen, ohne eine einzige Einstellung anzufassen.

## Originalinhalt, bewahrt

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Fünf Glaskapseln bewahren die Spiele der Disc: 1, 2, 3, 5 und DW" width="100%"></p>

Alles kommt von derselben Disc und läuft nativ: **Tekken 5**, **Devil Within** und **Arcade History** mit den Arcade-Fassungen von **Tekken 1, Tekken 2 und Tekken 3**.

Ziel ist es, das originale Erlebnis zu bewahren, nicht es durch unsere eigene Fassung der Regeln zu ersetzen. Die Kämpfer, das Timing, die Entscheidungen des Computers und die Musik sind das Werk des Originalprogramms.

Diese Modi wurden in unseren Tests geöffnet und gespielt, aber nicht jeder Weg wurde in jeder Ausgabe von Anfang bis Ende durchgespielt. **StarBlade** ist nicht verfügbar: Wählst du es, sagt das Spiel Bescheid, und Tekken 5 beginnt von vorn.

## Neu in 1.0.1

- **Dein PC erzeugt das Spiel** von deiner eigenen Disc. Der Download enthält kein Programm des Spiels mehr, und sonst muss nichts installiert werden.
- **Ein Fenster**: Launcher und Spiel sind jetzt ein Programm.
- **Neuer Launcher**, der sich auch mit dem Controller bedienen lässt.
- **Neuer Cheat: alle Kämpfer**, auch Devil Jin.
- **Updates fragen zuerst**, und nichts wird ohne deine Zustimmung installiert.
- **Die vorherige Version kommt von selbst zurück**, wenn die neue nicht startet.
- **Noch nicht dabei**: die Seite für Memory-Card-Kopien, der Diagnosebericht und RecompLauncher.

Die Hinweise zu dieser Version stehen auf ihrer [Downloadseite](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1).

## Plattformen und Systemanforderungen

**Windows x64** ist die Hauptplattform. Dazu gibt es eine erste [Linux Preview](#linux-preview-1-experimentell) und eine erste [Android Preview](#android-arm64-preview-1-experimentell), beide experimentell und derzeit ohne Download.

| | |
|---|---|
| System | Windows 10 (Version 1903 oder neuer) oder Windows 11, 64 Bit |
| Prozessor | 64 Bit mit SSE2; 4 Kerne oder mehr empfohlen. SSE4.1 und AVX2 werden genutzt, wenn vorhanden |
| Grafikkarte | Vulkan 1.2, DirectX 12 oder DirectX 11 (Stufe 11_0), mit aktuellem Treiber |
| Arbeitsspeicher | 8 GB empfohlen; in unseren Tests belegte das Spiel 440 bis 830 MB |
| Festplatte | Rund 380 MB für das Programm und 700 MB frei, um jede Ausgabe vorzubereiten, dazu dein Disc-Image (4,1 bis 4,5 GB) |
| Internet | Nur zum Herunterladen, für Updates und für das Spiel über das Internet |

Sonst muss nichts installiert werden, und Administratorrechte sind nicht nötig. Diese Anforderungen ergeben sich aus dem, was das Programm nutzt: Die Geschwindigkeit auf schwächeren PCs wurde nicht gemessen.

Dein Disc-Image muss vollständig und unverändert sein. Das ist der SHA-256-Wert jeder Ausgabe:

| Ausgabe | SHA-256 des Images |
|---|---|
| PAL, SCES-53202 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| NTSC-U, SLUS-21059 | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |

### Linux Preview 1 (experimentell)

> [!WARNING]
> **Experimentelle Vorschau, nicht zertifiziert.** Sie wurde unter Windows (WSL2) gebaut und **lief noch auf keinem echten Linux-PC und keinem Steam Deck**. Sie ersetzt nicht die Windows-Version, die der Hauptdownload ist.

**Für diese Vorschau gibt es derzeit keinen Download.** Sie besteht aus `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (empfohlen) oder `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, jeweils mit der zugehörigen `.sha256`. Es sind native Linux-Programme: kein Wine und kein Proton.

| | |
|---|---|
| System | Linux x86-64 mit glibc 2.38 oder neuer: SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Grafikkarte | Vulkan 1.2 mit Treiber (Mesa RADV oder ANV, NVIDIA). Unter Linux gibt es kein DirectX |
| Bibliotheken | X11 oder Wayland, PipeWire, PulseAudio oder ALSA. `libvulkan.so.1` und `libcrypto.so.3` (OpenSSL 3) kommen vom System; das AppImage enthält beide nur als Rückfall. FUSE ist optional: das AppImage läuft auch entpackt (`--appimage-extract`, oder `APPIMAGE_EXTRACT_AND_RUN=1`) |

1. AppImage: ausführbar machen (`chmod +x`) und dein eigenes Disc-Image daneben legen. tar.gz: entpacken, zum Beispiel nach `~/Games`, und dein eigenes Disc-Image in den Ordner `ISO` kopieren.
2. Starte das AppImage oder `./tekken5.sh`. Es erkennt die Edition der Disc und startet im Vollbild mit der Auflösung des Bildschirms (1280 x 800 auf dem Steam Deck). Ohne Disc öffnet sich das Spielmenü in der Dateiliste.
3. Auf dem Steam Deck: im Desktop-Modus Steam, *Ein Nicht-Steam-Spiel hinzufügen*, das AppImage (oder `tekken5.sh`). Kein Proton wählen. Die Datei `STEAM_DECK.md` im Paket erklärt die Einzelheiten.

**Nicht in dieser Vorschau:** der grafische Launcher (das Spielmenü ersetzt ihn, mit Controller), der Online-Raum, IronNet Rollback, automatische Updates und der Benchmark. Sie ist ohne PGO gebaut, ihre Geschwindigkeit wurde nicht gemessen.

**Diagnoseprotokolle und Tests der Community:** starte das AppImage mit `--diagnostics` oder führe `./tekken5.sh --diagnostics` im Spielordner aus. Es schreibt `registros/launcher.log` in den Datenordner (`~/.local/share/Tekken5NativeRecomp` beim AppImage, `user` neben `tekken5.sh`) und nennt das Protokoll des Spiels, `pal/registros/sistema.log` oder `ntsc-u/registros/sistema.log`. Eröffne ein [Issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) mit deiner Distribution oder SteamOS-Version, deiner Grafikkarte, dem verwendeten Format, was funktioniert hat (Start, Bild, Ton, Controller, Kämpfe, Speichern und Laden, Beenden) und diesen beiden Dateien. Berichte von einem **Steam Deck** werden am dringendsten gebraucht.

### Android ARM64 Preview 1 (experimentell)

> [!WARNING]
> **Experimentelle Vorabversion, nicht zertifiziert. Sie lief noch auf keinem Android-Gerät.** Sie wurde unter Windows (WSL2) gebaut und nur statisch geprüft: Architektur, Ausrichtung, Manifest, Signatur und Integrität des Archivs. Sie ersetzt nicht die Windows-Version, die der Hauptdownload ist.

**Für diese Vorschau gibt es derzeit keinen Download.** Sie besteht aus `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` und die zugehörige `.sha256`. Es ist eine App für beide Editionen, PAL und NTSC-U, mit dem Spiel als nativem ARM64-Code: kein PS2-Emulator, kein Wine, keine x86-Übersetzung.

| | |
|---|---|
| System | Android 10 (API 29) oder neuer, 64-Bit-ARM (arm64-v8a) |
| Grafik | **Vulkan 1.2** mit Timeline-Semaphoren und Dual-Source-Blending. Geräte, deren Treiber nur Vulkan 1.1 bietet (zum Beispiel einige ältere Adreno 6xx), können sie noch nicht starten; der Launcher warnt, wenn Vulkan 1.2 fehlt |
| Berechtigungen | Nur Vibration (Touch-Steuerung). Kein Internet, keine Speicherberechtigung, keine Konten, keine Werbung, keine Telemetrie |

1. Kopiere die APK auf das Gerät und öffne sie; erlaube deinem Dateimanager *unbekannte Apps zu installieren*, wenn Android danach fragt.
2. Im Launcher **Disc auswählen** und das Abbild deiner eigenen Disc mit der Dateiauswahl von Android wählen. Es kann im internen Speicher, auf einer **microSD-Karte** oder einem USB-Laufwerk liegen; es wird dort gelesen und nie kopiert. Die Edition wird selbst erkannt, und jede Edition behält ihre eigene Disc, Einstellungen und Memory Card.
3. **Spielen**. *Bild, Ton, Controller und Cheats* öffnet das Menü des Spiels selbst (IronGS-Bild, Audio, Tastenbelegung, IronCheats).

- **Controller:** USB, Bluetooth und eingebaute Controller (Xbox, DualShock 4, DualSense, Android-Handhelds) über SDL3, mit Wiederverbindung und zwei Spielern. Mit Controller muss der Bildschirm nie berührt werden. Spielmenü: Menü-/Guide-Taste, Zurück, L3 + R3 oder Select + Start eine Sekunde lang.
- **Touch-Steuerung (optional):** *Automatisch* (Standard: nur sichtbar, solange kein Controller verbunden ist), *Ein* oder *Aus*. Steuerkreuz oder Analogstick, vier Tasten, L1/R1, L2/R2, Select, Start und Menü; Deckkraft, Größe und Position lassen sich ändern und zurücksetzen. Sie wird getrennt vom Spielbild gezeichnet und kostet ausgeblendet nichts.
- **Nicht in dieser Vorabversion:** IronNet (braucht OpenSSL für Android; nur offline), ein Vulkan-1.1-Pfad, handgeschriebene NEON-Pfade (es wird der exakte portable Pfad verwendet; die x86-Varianten SSE4.1 und AVX2 gibt es auf ARM nicht) und PGO. Die EFU-Befehle der VU nutzen die Mathematikbibliothek von Android, daher können ihre Ergebnisse im letzten Bit von Windows abweichen.

**Bitte teste sie und schicke Diagnosen.** Im Launcher speichert **Diagnose exportieren** ein Zip, wo du willst (Gerät, Android- und Vulkan-Version, Einstellungen, erkannte Controller, die Protokolle des Spiels und etwaige Absturzberichte; nie die Memory Cards, die Disc oder persönliche Daten). Öffne ein [Issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) mit Gerätemodell, Android-Version, Edition, was funktioniert hat (Start, Bild, Ton, Controller, Touch, Kämpfe, Speichern und Laden) und diesem Zip.

**Quellcode:** der Branch [`android-preview.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-preview.1) (v1.0.0 plus die Linux- und Android-Portierung; wie man ihn baut, steht in [docs/ANDROID.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/android-preview.1/docs/ANDROID.md)). Die APK ist mit dem eigenen Schlüssel des Projekts signiert, der privat aufbewahrt wird; spätere Android-Versionen werden mit demselben Schlüssel signiert und lassen sich über diese installieren.

## Installation und Einrichtung

1. Lade `Tekken5NativeRecomp-v1.0.1-Windows-x64.zip` von [seiner GitHub-Seite](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1) herunter. Mit `SHA256SUMS.txt` kannst du die Datei prüfen.
2. Entpacke das ganze Zip in einen Ordner, in den du schreiben darfst, zum Beispiel `C:\Spiele\Tekken5NativeRecomp`. Nimm nicht `Programme`.
3. Öffne `Tekken5NativeRecomp.exe`.
4. Drücke **Disc wählen**, nimm dein Disc-Image und drücke dann **Spiel vorbereiten**. Dein PC übersetzt und kompiliert das Spiel; auf unserem Test-PC dauerte das 3 bis 6 Minuten. Das geschieht einmal pro Ausgabe.
5. Drücke **Spielen**. Wenn du magst, misst **Benchmark** deinen PC und empfiehlt Einstellungen.

Memory Card, Einstellungen, Bildschirmfotos und Protokolle liegen im Ordner `user` neben dem Launcher. Außerhalb des Spielordners wird nichts geschrieben, außer den Einladungslinks, wenn du sie einschaltest.

Windows zeigt möglicherweise eine Warnung, weil das Programm nicht mit einem kommerziellen Zertifikat signiert ist. Lade es nur von dieser Seite herunter und vergleiche den SHA-256.

[RecompLauncher](https://recomplauncher.com) kann diese Version noch nicht installieren oder starten.

## Update von früheren Versionen

<p align="center"><img src="docs/assets/readme/updates.svg" alt="Ein Updatepaket, eine Memory Card hinter einem Schild und ein Weg zurück zur vorigen Version" width="100%"></p>

- **Von jeder früheren Version:** Dein Launcher bietet dir diese nicht an. Lade das Zip herunter und **entpacke es über den Ordner, den du hast**. Dein Ordner `user` mit Spielständen und Einstellungen bleibt erhalten. Getestet haben wir das über der 1.0.0; kommst du von einer älteren, kopiere vorher deinen Ordner `user`.
- **Von da an** öffnest du `Tekken5NativeRecomp.exe`. Der alte `Tekken5Launcher.exe` bleibt im Ordner, startet das Spiel aber nicht mehr.
- **Spätere Vorabversionen:** Damit sie dir angeboten werden, wähle unter Updates, *Gewünschte Versionen* die Option *Auch Testversionen*.

**Jedes Update ist signiert.** Der Launcher prüft die Signatur und jede Datei, bevor er sie verwendet, und bis zum Schluss ändert sich nichts: Geht etwas schief, bleibt deine Version, wie sie war.

Braucht eine neue Version es, bereitet der Launcher das Spiel noch einmal von deiner Disc vor. Wer sichergehen will, kopiert vor dem Update den Ordner `user`.

## Bildeinstellungen und Steuerung

- **Interne Auflösung**: wie fein das Spiel gezeichnet wird, von x1 (wie auf der PlayStation 2) bis x8. Sie fordert die Grafikkarte am meisten.
- **Ausgabeauflösung**: die Größe des Bildschirms oder des Fensters. Sie ist von der internen unabhängig.
- **Skalierung**: Bilinear ist am leichtesten; FSR 1 und Lanczos ergeben schärfere Kanten.
- **Bildformat**: 4:3 wie im Original, 16:9 mit der breiten Ansicht des Spiels selbst, oder bildschirmfüllend.
- **Videomodus**: Progressiv mit 60 Hz wird empfohlen. Der Modus PAL 50 Hz läuft mit seiner originalen Geschwindigkeit, wie auf der Konsole.

Läuft das Spiel langsam, senke zuerst die interne Auflösung und nimm dann Bilinear. Burning Temple und Moonlit Wilderness sind die anspruchsvollsten Arenen. Grafiktechnik und Bildsynchronisation stehen unter Einstellungen, **Bild und Anzeige**, die Tonverzögerung unter Ton und Controller; die automatische Wahl passt für fast alle.

| Taste | Wirkung |
|---|---|
| W A S D, U I O, J K L, Enter | Richtungen, Tasten und START. Alles lässt sich ändern |
| F1, oder L3 + R3 am Controller | Einstellungsmenü des Spiels |
| F11 oder Alt + Enter | Fenster oder Vollbild |
| F12 | Bildschirmfoto, in `user/capturas` |
| START + SELECT, in Arcade History | Zurück zu Tekken 5 |

Controller werden beim Anstecken erkannt, mit Vibration und für zwei Spieler.

## Häufige Probleme lösen

- **Der Launcher nimmt deine Disc nicht an.** Das Image gehört zu einer anderen Region oder ist unvollständig. Erstelle es von deiner eigenen Disc neu und vergleiche den SHA-256 mit der Tabelle oben.
- **Das Spiel öffnet sich nicht.** Aktualisiere den Grafiktreiber. Hilft das nicht, wähle unter Einstellungen, Bild und Anzeige, Grafiktechnik DirectX 11.
- **„Ein anderes Programm belegt den Speicher, den das Spiel braucht“.** Schließe Overlays, Aufnahmeprogramme und ähnliche Werkzeuge und versuche es erneut.
- **„Eine Datei ist beschädigt oder verändert“.** Entpacke das Zip dieser Version noch einmal in ihren Ordner. Vielleicht hat ein Virenschutz eine Datei entfernt.
- **Das Spiel ist langsam oder ruckelt.** Senke die interne Auflösung, nimm Bilinear, schließe andere Programme und starte Benchmark noch einmal.
- **Der Ton setzt aus.** Erhöhe unter Einstellungen, Ton und Controller die Tonverzögerung ein wenig.
- **Das Bild wechselt nicht zu 16:9.** Starte das Spiel neu und prüfe das Bildformat im Menü des Spiels selbst.
- **Online erscheint niemand.** Prüft, ob ihr beide dieselbe Version, dieselbe Ausgabe und die Seite Online offen habt. Spielt jeder bei sich zu Hause, braucht ihr beide denselben Treffdienst. Erlaube das Spiel in der Windows-Firewall, nur für private Netze.
- **Die Memory Card.** Das Spiel behält eine eigene Sicherheitskopie. Im Spiel führt F1, IronCheats, *Sicherung zurück* zu einer Kopie, die vor einem dauerhaften Cheat angelegt wurde.

Um ein Problem zu melden, öffne ein [Issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) und schreibe, was du gerade getan hast, mit welcher Ausgabe und welcher Grafikkarte. Die Protokolle liegen in `user/registros`; lies sie, bevor du sie weitergibst, denn sie können die Namen deiner Ordner zeigen.

## Bekannte Einschränkungen

- Getestet auf einem Desktop-PC mit Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); frühere Versionen auch auf einem ROG Ally X. Nicht zertifiziert unter Windows 10, auf einem frisch installierten Windows, mit Intel-Grafik oder mit anderen AMD-Karten.
- Online-Spiel: nicht zwischen getrennten PCs oder über das echte Internet getestet, und es gibt keinen öffentlichen Server. Rollback und Adaptiv sind experimentell.
- Die dauerhafte Änderung, die die versteckten Kämpfer öffnet, öffnet Devil Jin nicht; der Cheat *Alle Kämpfer* schon, solange er an ist.
- Arcade History und Devil Within: Nicht jeder Weg wurde in jeder Ausgabe durchgespielt. StarBlade ist nicht verfügbar.
- Es gibt keinen progressiven Modus mit 50 Hz: Das Originalspiel hat keinen.
- Ein anderes Bildformat erfordert einen Neustart des Spiels.
- Version 1.0.1 gibt es nur für Windows, und sie ist eine Vorabversion. Linux Preview 1 lief noch nicht auf echter Hardware. Android ARM64 Preview 1 lief noch auf keinem Android-Gerät.

## Die Technik dahinter

Ab hier richtet sich die Seite an alle, die wissen wollen, wie es funktioniert.

### Native Recomp Engine

<p align="center"><img src="docs/assets/readme/native-recomp-engine.svg" alt="Schema: EE, VU0 und VU1 laufen über rekompilierten Code, die Systemdienste über HLE, der Interpreter ist die Reserve; alles trifft sich in einer Engine" width="100%"></p>

Mehrere Wege, dieselbe Konsole laufen zu lassen, die in einer einzigen Engine zusammenarbeiten:

- **Die exakte Rekompilierung** ist der wichtigste. Das Programm des Hauptprozessors, der Emotion Engine (EE), wird vorab übersetzt, ebenso die bekannten Programme seiner beiden Vektoreinheiten: die vier von VU0 und fast alle von VU1.
- **Selektives HLE** (High-Level-Emulation: tun, was eine Funktion tut, statt sie auszuführen) ist den Systemdiensten der Konsole vorbehalten. Es kommt nur dort zum Einsatz, wo das Verhalten verstanden und geprüft ist. **In 1.0.1 wird nichts von der Logik des Spiels selbst auf diese Weise ersetzt.**
- **Der Interpreter als Reserve** führt aus, wovon es keine native Fassung gibt: den Ein- und Ausgabeprozessor der Konsole und jedes Vektorprogramm, das nicht im Verzeichnis steht. Das betrifft zwei seltene Programme von VU1 in PAL. Das Ergebnis ist dasselbe, bei höherem Aufwand.

Jede Änderung an der Engine wird mit der exakten Fassung verglichen: Bild, Ton und Zustand der Konsole, Bild für Bild in den getesteten Szenen.

### IronGS

<p align="center"><img src="docs/assets/readme/irongs.svg" alt="Ein Grafikkern mit drei Zweigen: DirectX 11, DirectX 12 und Vulkan" width="100%"></p>

IronGS bildet den Graphics Synthesizer nach, den Grafikchip der PlayStation 2. Es ist **ein gemeinsamer Kern mit drei Ausgängen**, nicht drei verschiedene Engines: DirectX 11, DirectX 12 und Vulkan ergaben in unseren Vergleichen dasselbe Bild.

- Interne Auflösung von x1 bis x8, mit Zwischenstufen (x1,25, x1,5 und x1,75), und getrennte Ausgabeauflösung.
- Progressive Ausgabe, ohne den Kammeffekt von Zeilensprung-Video.
- Übertragungen zur Grafikkarte so geordnet, dass nicht auf sie gewartet werden muss, und ein begrenzter Speicher für Texturen.
- Die automatische Wahl nimmt die erste Technik, die deine Karte unterstützt.

### Bildskalierung

<p align="center"><img src="docs/assets/readme/image-scaling.svg" alt="Dasselbe Emblem, gezeichnet mit wenigen Pixeln, mit mehr Pixeln und mit sauberen Kanten" width="100%"></p>

| | Was es bewirkt |
|---|---|
| Interne Auflösung | Die Größe, in der das Spiel wirklich gezeichnet wird. Mehr Auflösung bedeutet mehr echte Details und mehr Arbeit |
| Ganze Stufen, x1 bis x8 | Aus jedem Originalpixel wird eine ganze Zahl von Pixeln |
| Zwischenstufen, x1,25 bis x1,75 | Schritte dazwischen, für Grafikkarten, die x2 nicht schaffen |
| Ausgabeauflösung | Die Größe deines Fensters oder Bildschirms |
| Skalierungsfilter | Führt von der einen zur anderen: Bilinear, FSR 1 (rekonstruiert Kanten) oder Lanczos |
| Schärfe und FXAA | Optional: Die eine hebt Details hervor, mit FSR 1 oder Lanczos; das andere glättet gezackte Kanten |

**IronScaler**, unser eigener Rekonstruktionsfilter, ist ein Laborexperiment. Er hat seine Qualitätsziele nicht erreicht und **ist nicht Teil von 1.0.1**.

### Multi-SIMD

<p align="center"><img src="docs/assets/readme/multi-simd.svg" alt="Ein Prozessor mit drei Arbeitsweisen: SSE2, SSE4.1 und AVX2, das doppelt so viele Daten auf einmal verarbeitet" width="100%"></p>

Vektorbefehle erledigen mehrere Rechnungen auf einmal. Die Engine ist für **SSE2, SSE4.1 und AVX2** gebaut und nimmt beim Start das Beste, was dein Prozessor und Windows erlauben; das Spiel selbst wird auf deinem PC nur dafür kompiliert. Alte Prozessoren können es ausführen, moderne nutzen, was sie haben. Alle drei liefern dasselbe Ergebnis; die Geschwindigkeit auf alten Prozessoren wurde nicht gemessen.

### PGO: profilgesteuerte Optimierung

<p align="center"><img src="docs/assets/readme/pgo.svg" alt="Von allen Wegen durch das Programm leuchtet der meistbenutzte und verläuft gerade" width="100%"></p>

Gespielt wird mit einem besonderen Build, der zählt, welche Wege das Programm nimmt. Mit diesem Profil legt der Compiler dann zusammen, was zusammen läuft, bevorzugt häufige Wege und spart unnötige Sprünge. Was berechnet wird, ändert sich nicht. Der Gewinn steht bei den [Messungen](#leistung-und-kompatibilität), das Verfahren in [docs/PGO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/PGO.md).

### IronAdvisor

<p align="center"><img src="docs/assets/readme/ironadvisor.svg" alt="Eine Anzeige misst den PC und weist auf eine von drei Möglichkeiten" width="100%"></p>

Er steckt hinter der Seite **Benchmark**. Er spielt dieselben Sekunden eines Kampfes mit jeder Grafiktechnik, misst deinen PC und empfiehlt Technik, Auflösung und Skalierung. Das dauert 30 bis 90 Sekunden und ändert nichts ohne deine Zustimmung. Es ist ein guter Ausgangspunkt, kein Versprechen: Eine anspruchsvollere Arena kann mehr verlangen, als gemessen wurde.

### Ton und Synchronisation

<p align="center"><img src="docs/assets/readme/audio-sync.svg" alt="Zwei Uhren, die übereinstimmen, mit einer ruhigen Tonwelle dazwischen" width="100%"></p>

Die Konsole und dein PC haben verschiedene Uhren. Die Engine hält das Spiel auf der Originalfrequenz jedes Modus und lässt den Ton folgen: Die Wiedergabegeschwindigkeit wird um höchstens ein halbes Prozent angepasst, die des Spiels nie. Das Bild kann auf den Bildschirm warten oder nicht, wie du willst, und eine kurze Warteschlange fängt die Pausen der Grafikkarte ab. Das senkt das Risiko von Aussetzern und ungleichmäßiger Bewegung; ganz ausschließen kann sie kein System auf jedem PC.

## Leistung und Kompatibilität

<p align="center"><img src="docs/assets/readme/performance.svg" alt="Arbeit des Hauptthreads pro Bild: 5,30, 5,53 und 3,86 Millisekunden von den 16,67, die bei 60 Hz zur Verfügung stehen" width="100%"></p>

Nativer Code, ein leichterer Renderer und begrenzter Speicher lassen auf unserem Test-PC reichlich Spielraum. Das Diagramm zeigt die Arbeit des Hauptthreads in einem typischen Bild (Median), in Millisekunden, gegenüber der Zeit bei 60 Hz. Weniger ist besser.

| Version 1.0.0, bei normaler Geschwindigkeit mit Ton | Grafik und Prozessor | Arbeit pro Bild | Verspätete Bilder |
|---|---|---|---|
| PAL, Survival | DirectX 12, AVX2 | 5,30 ms | 0 von 600 |
| PAL, Time Attack | DirectX 11, SSE2 | 5,53 ms | 0 von 600 |
| NTSC-U, Tekken 1 | Vulkan, AVX2 | 3,86 ms | 0 von 549 |

Was PGO allein brachte, als es hinzukam (Version 1.0.0-dev.2, Vulkan automatisch gewählt, AVX2, bei 60 Hz):

| Szene | Ohne PGO | Mit PGO |
|---|---|---|
| PAL, Survival | 6,45 ms | 5,62 ms |
| NTSC-U, ein Kampf | 6,31 ms | 5,41 ms |

**Bedingungen:** Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER, Windows 11, interne Auflösung x1, progressiv mit 60 Hz, im Fenster, in Szenen von rund zehn Sekunden. Die Threads, die das Bild vorbereiten und zeichnen, arbeiten getrennt und sind in diesen Werten nicht enthalten.

Diese Zahlen beschreiben nur diesen PC. Sie sagen nichts darüber, wie das Spiel auf Handhelds, alten PCs oder anderen Grafikkarten läuft, und wir behaupten nicht, dass es auf allen funktioniert. Hat deiner weniger Leistung, senke zuerst die interne Auflösung; **Benchmark** erledigt das für dich.

## Aus dem Quellcode bauen

Das Repository enthält keinen Code des Spiels. Der hier veröffentlichte Quellcode ist der von 1.0.0; der von 1.0.1 ist noch nicht veröffentlicht. Die Entwicklungsanleitung steht in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (auf Spanisch), und IronNet, die Online-Bibliothek, hat [eine eigene](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (auf Englisch).

## Lizenzen, Danksagung und rechtliche Hinweise

Der eigene Code des Projekts steht unter der Apache-Lizenz 2.0 ([LICENSE](LICENSE)). Er baut auf ps2-web-recomp (MIT), IronGS Core (Apache-2.0 und MIT) und SDL3 (Zlib) auf und enthält den DirectX Shader Compiler und die Visual-C++-Laufzeit von Microsoft sowie den Compiler von LLVM, um das Spiel vorzubereiten. Die `NOTICE` im Download führt alle Bestandteile auf, ihre Lizenzen liegen im Ordner `licenses` der Version. Die Bilder dieser Seite wurden für das Projekt gezeichnet und enthalten nichts aus dem Spiel.

Das übersetzte Programm, das dein PC erzeugt, ist vom Originalprogramm des Spiels abgeleitet. Dafür gilt weder die Lizenz dieses Projekts noch eine andere freie Lizenz: Behalte es für dich.

Der Launcher zeigt das Logo von Tekken 5, um das Spiel kenntlich zu machen. Das Logo gehört Bandai Namco Entertainment; seine Verwendung hier wurde weder lizenziert noch gebilligt, und keine Lizenz dieses Projekts gilt dafür.

Tekken ist eine Marke und ein geschütztes Werk von Bandai Namco Entertainment. PlayStation ist eine Marke von Sony Interactive Entertainment. Dieses Projekt ist mit keinem der beiden verbunden und wird von ihnen nicht unterstützt. Du brauchst deine eigene, rechtmäßig erworbene Kopie des Spiels.
