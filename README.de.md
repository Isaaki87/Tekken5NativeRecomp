# TEKKEN 5 — NATIVE RECOMP

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![License](https://img.shields.io/badge/license-Apache--2.0-green)

**Tekken 5 für PlayStation 2, europäische (PAL) und amerikanische (NTSC-U) Edition, als natives Windows-Programm.**

*Ein unabhängiges Projekt von Fans. Kein offizielles Produkt: weder mit Bandai Namco Entertainment noch mit Sony Interactive Entertainment verbunden, von ihnen gebilligt oder unterstützt.*

## Über das Projekt

Tekken 5 Native Recomp nimmt das Originalprogramm des Spiels und übersetzt es im Voraus in Code, den dein Prozessor direkt ausführt. Es ist weder ein Emulator noch ein Remake: Es ist dasselbe Spiel, mit seinen Kämpfern, seinen Regeln, seiner Musik und seinem Tempo, dargestellt von einem neuen Renderer, IronGS Core.

**Du brauchst deine eigene Disc.** Das Paket enthält den Launcher, die Engine und die bereits übersetzten Spielprogramme. Es enthält kein Disc-Image, keine Modelle, Texturen, Klänge, Filme oder Arenen und kein BIOS: All das liest das Spiel während des Betriebs von deiner eigenen Kopie der Disc.

Enthalten, alles nativ und von derselben Disc: **Tekken 5**, **Devil Within** und die Arcade-Fassungen von **Tekken 1, 2 und 3** (Arcade History).

## Neu in 1.0.0

- **Die amerikanische Edition.** NTSC-U (SLUS-21059) hat neben PAL ein eigenes natives Programm. Der Launcher erkennt deine Disc selbst.
- **Online spielen mit IronNet.** Duelle zwischen zwei PCs, verschlüsselt und ohne Konto: schnelles Spiel, Räume und Einladungen. Bitte lies zuerst, [was getestet wurde und was nicht](#online-spielen-ironnet).
- **Progressives Bild ab Werk.** Beide Editionen starten progressiv mit 60 Hz. Die Originalmodi, auch PAL 50 Hz, stehen weiterhin in den Einstellungen.
- **Neuer Launcher** mit Hauptmenü, Seiten für alles und voller Bedienung mit Maus, Tastatur oder Controller. Technische Einstellungen bleiben im Hintergrund, bis du sie anforderst.
- **Weniger Arbeit für den Prozessor**: im Hauptthread rund ein Zehntel weniger, gemessen auf dem Test-PC, bei gleichem Bild und Ton.
- **Burning Temple**: Das Hitzeflimmern bedeckt das ganze Bild, ohne Schnitt in der Mitte.
- **Zuverlässigerer Start**: Hat ein anderes Programm den Speicher belegt, den das Spiel braucht, versucht es das Spiel von selbst noch einmal und sagt dir, woran es liegt, falls es nicht starten kann.

Alles steht in der [vollständigen Liste der Änderungen](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md) (auf Englisch).

## Kompatibilität: PAL und NTSC-U

| | PAL (Europa) | NTSC-U (Amerika) |
|---|---|---|
| Disc | SCES-53202 | SLUS-21059 |
| SHA-256 des Images | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| Bildmodi | Progressiv 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressiv 60 Hz, NTSC 60 Hz |
| Deine Spielstände und Einstellungen | `user` | `user/ntsc-u` |

Das Image muss vollständig und unverändert sein. Andere Regionen und Versionen werden abgelehnt, und der Launcher nennt den Grund. Du kannst beide Editionen in derselben Installation nutzen; jede hat ihre eigene Memory Card. Online brauchen beide Spieler dieselbe Edition.

## Systemanforderungen

| | |
|---|---|
| System | Windows 10 (Version 1903 oder neuer) oder Windows 11, 64 Bit |
| Prozessor | 64 Bit mit SSE2; 4 Kerne oder mehr empfohlen. SSE4.1 und AVX2 werden genutzt, wenn vorhanden |
| Grafikkarte | Vulkan 1.2, DirectX 12 oder DirectX 11 (Stufe 11_0), mit aktuellem Treiber |
| Arbeitsspeicher | 8 GB empfohlen; in unseren Tests belegte das Spiel 440 bis 830 MB |
| Festplatte | Rund 1,5 GB frei für zwei installierte Versionen, dazu dein Disc-Image (4,1 bis 4,5 GB) |
| Internet | Nur zum Herunterladen, für Updates und für das Spiel über das Internet |

Sonst muss nichts installiert werden, und Administratorrechte sind nicht nötig. Diese Anforderungen ergeben sich aus dem, was das Programm nutzt: Die Geschwindigkeit auf schwächeren PCs wurde nicht gemessen.

## Installation und Einrichtung

1. Lade `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` von [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases) herunter. Mit `SHA256SUMS.txt` kannst du die Datei prüfen.
2. Entpacke das ganze Zip in einen Ordner, in den du schreiben darfst, zum Beispiel `C:\Spiele\Tekken5NativeRecomp`. Nimm nicht `Programme`.
3. Öffne `Tekken5Launcher.exe`.
4. Wähle dein Disc-Image, oder lass den Launcher danach suchen. Beim ersten Mal prüft er das ganze Image, was einige Sekunden dauert.
5. Drücke **Spielen**. Vor dem ersten Spiel bietet **Benchmark** an, deinen PC zu messen und Einstellungen zu empfehlen. Du kannst das überspringen.

Memory Card, Einstellungen, Bildschirmfotos und Protokolle liegen im Ordner `user` neben dem Launcher. Außerhalb des Spielordners wird nichts geschrieben, außer den Einladungslinks, wenn du sie einschaltest.

Windows zeigt möglicherweise eine Warnung, weil das Programm nicht mit einem kommerziellen Zertifikat signiert ist. Lade es nur von dieser Seite herunter und vergleiche den SHA-256.

Mit [RecompLauncher](https://recomplauncher.com) kannst du die PAL-Edition installieren und starten; dort kümmert sich RecompLauncher um die Updates.

## Update von früheren Versionen

- **Von 0.2.0, 0.1.0 oder 0.0.2:** Öffne den Launcher. Er findet diese Version, prüft sie und installiert sie. Spielstände, Einstellungen, Sprache und Disc bleiben erhalten.
- **Von 0.0.1:** Lade das Zip herunter und **entpacke es über deinen Ordner der 0.0.1**. Dein Ordner `user` bleibt erhalten.
- **Zurück:** Unter Updates führt *Version wiederherstellen* zu der Version zurück, die du hattest. Sie bleibt neben der neuen installiert.

Beim Update ändern sich zwei Dinge: Das Bild startet progressiv mit 60 Hz, und die technischen Einstellungen sind ausgeblendet. Beides lässt sich in den Einstellungen ändern. Wer sichergehen will, legt vorher unter Einstellungen, Memory Card eine Kopie an.

Jedes Update ist signiert. Der Launcher prüft die Signatur und jede Datei, bevor er sie verwendet, und bis zum Schluss ändert sich nichts: Geht etwas schief, bleibt deine Version, wie sie war.

## Bildeinstellungen und Leistung

- **Interne Auflösung**: wie fein das Spiel gezeichnet wird, von x1 (wie auf der PlayStation 2) bis x8. Sie fordert die Grafikkarte am meisten.
- **Ausgabeauflösung**: die Größe des Bildschirms oder des Fensters. Sie ist von der internen unabhängig.
- **Skalierung**: Bilinear ist am leichtesten; FSR 1 und Lanczos ergeben schärfere Kanten.
- **Bildformat**: 4:3 wie im Original, 16:9 mit der breiten Ansicht des Spiels selbst, oder bildschirmfüllend.
- **Videomodus**: Progressiv mit 60 Hz wird empfohlen. Der Modus PAL 50 Hz läuft mit seiner originalen Geschwindigkeit, wie auf der Konsole.

Läuft das Spiel langsam, senke zuerst die interne Auflösung und nimm dann Bilinear. **Benchmark** erledigt das in 30 bis 90 Sekunden für dich und ändert nichts ohne deine Zustimmung. Burning Temple und Moonlit Wilderness sind die anspruchsvollsten Arenen.

Unter Einstellungen, System zeigen die **Erweiterten Optionen** die technischen Einstellungen: Grafiktechnik (Vulkan, DirectX 12 oder 11), Bildsynchronisation, Tonverzögerung und Prozessormodus. Die automatische Wahl passt für fast alle, und alle drei Grafiktechniken zeigen dasselbe Bild.

## Online spielen: IronNet

IronNet trägt Duelle zwischen zwei Spielern aus, die dieselbe Edition und dieselbe Programmversion haben. Der Kampf ist verschlüsselt, läuft nach Möglichkeit direkt von PC zu PC und braucht kein Konto. Online stehen alle Kämpfer bereit, egal was du freigeschaltet hast. Deine Memory Card bleibt unberührt, und Cheats sind aus.

- **Schnelles Spiel** sucht einen Gegner, und der Kampf beginnt von selbst.
- **Raum erstellen** öffnet einen Raum, den andere in deinem Netz sehen und mit einem Klick betreten, oder einen privaten mit Einladung.
- **Mit Einladung beitreten** nimmt den Link oder den Code an, den dir dein Gegner schickt. Ein Link betritt nie einen Raum, ohne dich zu fragen.

**Diese Version hat keinen öffentlichen Server.** Ohne ihn findet IronNet Spieler in deinem eigenen Netz. Um sie über das Internet zu finden, braucht es einen *Treffdienst*, den jede Community betreiben kann: Füge seine Zeile unter Online, Weitere Optionen ein. [So betreibst du einen](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md) (auf Englisch).

**Was getestet wurde:** vollständige Kämpfe zwischen zwei Kopien des Spiels auf einem PC, mit simulierten guten, langsamen und verlustreichen Leitungen. **Was nicht:** zwei getrennte PCs und das echte Internet. Das Online-Spiel ist deshalb nicht für das Internet zertifiziert, und wir freuen uns über deine Erfahrungen.

Dein Gegner kann deine IP-Adresse sehen, weil sich die beiden PCs direkt verbinden. Mit einem Treffdienst kannst du sie unter Weitere Optionen verbergen; der Kampf läuft dann über diesen Dienst.

## Rollback und Adaptiv: Grenzen

**Verzögerung** ist die normale und empfohlene Spielweise: Beide PCs warten auf die Tasten des anderen, und das Bild ist am ruhigsten. Die Verzögerung wird von selbst gemessen und gewählt.

Zwei weitere Methoden stehen unter Online, Weitere Optionen und sind **experimentell**:

- **Rollback**: weniger Verzögerung, aber wenn eine Taste zu spät kommt, korrigiert das Spiel, was schon zu sehen war, und das Bild kann ruckeln.
- **Adaptiv**: beginnt mit Verzögerung und kann zwischen zwei Kämpfen, nie während eines Kampfes, zu Rollback wechseln, wenn es auf keinem der beiden PCs ruckeln würde. In unseren Tests blieb es fast immer bei Verzögerung.

Sie werden nur verwendet, wenn beide Spieler dieselbe wählen; sonst nutzt der Kampf Verzögerung. Sie fordern den Prozessor stärker als Verzögerung. Getestet wurden sie nur mit simulierten Leitungen auf einem einzigen PC.

## Häufige Probleme lösen

- **„Das ist keine unterstützte Disc“.** Das Image gehört zu einer anderen Region oder ist unvollständig. Erstelle es von deiner eigenen Disc neu und vergleiche den SHA-256 mit der Tabelle oben.
- **Das Spiel öffnet sich nicht.** Aktualisiere den Grafiktreiber. Hilft das nicht, wähle unter Erweiterte Optionen, Grafiktechnik DirectX 11.
- **„Ein anderes Programm belegt den Speicher, den das Spiel braucht“.** Schließe Overlays, Aufnahmeprogramme und ähnliche Werkzeuge und versuche es erneut.
- **„Eine Datei ist beschädigt oder verändert“.** Entpacke das Zip dieser Version noch einmal in ihren Ordner. Vielleicht hat ein Virenschutz eine Datei entfernt.
- **Das Spiel ist langsam oder ruckelt.** Senke die interne Auflösung, nimm Bilinear, schließe andere Programme und starte Benchmark noch einmal.
- **Der Ton setzt aus.** Erhöhe unter Erweiterte Optionen die Tonverzögerung ein wenig.
- **Das Bild wechselt nicht zu 16:9.** Starte das Spiel neu und prüfe das Bildformat im Menü des Spiels selbst.
- **Online erscheint niemand.** Beide Spieler brauchen dieselbe Version, dieselbe Edition und die geöffnete Seite Online. Erlaube das Spiel in der Windows-Firewall, nur für private Netze.
- **Die Memory Card.** Das Spiel behält eine eigene Sicherheitskopie. Unter Einstellungen, Memory Card kannst du zu einer früheren Kopie zurückkehren.

Um ein Problem zu melden, öffne ein [Issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) mit der Datei, die Einstellungen, System, *Diagnosebericht* erstellt. Sie enthält weder deinen Namen noch den deines PCs noch deine Spielstände.

## Steuerung

| Taste | Wirkung |
|---|---|
| W A S D, U I O, J K L, Enter | Richtungen, Tasten und START. Alles lässt sich ändern |
| F1, oder L3 + R3 am Controller | Einstellungsmenü des Spiels |
| F11 oder Alt + Enter | Fenster oder Vollbild |
| F12 | Bildschirmfoto, in `user/capturas` |
| START + SELECT, in Arcade History | Zurück zu Tekken 5 |

Controller werden beim Anstecken erkannt, mit Vibration und für zwei Spieler.

## Bekannte Einschränkungen

- Getestet auf einem Desktop-PC mit Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); frühere Versionen auch auf einem ROG Ally X. Nicht zertifiziert unter Windows 10, auf einem frisch installierten Windows, mit Intel-Grafik oder mit anderen AMD-Karten.
- Online-Spiel: siehe oben. Nicht zwischen getrennten PCs und nicht über das echte Internet getestet.
- **StarBlade** ist nicht verfügbar. Wählst du es, sagt das Spiel Bescheid, und Tekken 5 beginnt von vorn.
- Cheats wirken nur in Tekken 5, nicht in Devil Within oder den Arcade-Spielen. Solange sie benutzt werden, wird nichts auf der Memory Card gespeichert.
- Es gibt keinen progressiven Modus mit 50 Hz: Das Originalspiel hat keinen.
- Ein anderes Bildformat erfordert einen Neustart des Spiels.
- Nur für Windows.

## Aus dem Quellcode bauen

Das Repository enthält keinen Code des Spiels. Die veröffentlichten Programme baut der Projektverantwortliche von den eigenen Discs. Die Entwicklungsanleitung steht in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (auf Spanisch), und IronNet, die Online-Bibliothek, hat [eine eigene](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (auf Englisch).

## Lizenzen, Danksagung und rechtliche Hinweise

Der eigene Code des Projekts steht unter der Apache-Lizenz 2.0 ([LICENSE](LICENSE)). Er baut auf ps2-web-recomp (MIT), IronGS Core (Apache-2.0 und MIT) und SDL3 (Zlib) auf und enthält den DirectX Shader Compiler und die Visual-C++-Laufzeit von Microsoft. [NOTICE](NOTICE) nennt alle Bestandteile, und ihre Lizenzen liegen im Ordner `licenses` der Version.

Die übersetzten Spielprogramme (`tekken5.exe` und `tekken5us.exe`) sind von den Originalprogrammen abgeleitet. Für sie gilt weder die Lizenz dieses Projekts noch eine andere freie Lizenz.

Der Launcher zeigt das Logo von Tekken 5, um das Spiel kenntlich zu machen. Das Logo gehört Bandai Namco Entertainment; seine Verwendung hier wurde weder lizenziert noch gebilligt, und keine Lizenz dieses Projekts gilt dafür.

Tekken ist eine Marke und ein geschütztes Werk von Bandai Namco Entertainment. PlayStation ist eine Marke von Sony Interactive Entertainment. Dieses Projekt ist mit keinem der beiden verbunden und wird von ihnen nicht unterstützt. Du brauchst deine eigene, rechtmäßig erworbene Kopie des Spiels.
