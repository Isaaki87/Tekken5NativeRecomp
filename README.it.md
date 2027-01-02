<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp: un programma per console attraversa il motore e ne esce come applicazione nativa moderna" width="100%"></p>

<div align="center">

### Ricompilato. Ottimizzato. Preservato.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, versione preliminare 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (sperimentale)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Preview 1 (sperimentale)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Licenza Apache 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Scarica la versione 1.0.1 (preliminare) per Windows x64" width="420"></a>

**[Scarica la versione 1.0.1](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [Come si installa](#installazione-e-configurazione) · [Note di versione](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**La versione 1.0.1 per Windows x64 è una versione preliminare**: funziona nelle nostre prove, ma non è ancora stata provata su un Windows appena installato né tra due PC separati. L'ultima indicata come stabile è la [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), senza online né NTSC-U. Le anteprime sperimentali per [Linux](#linux-preview-1-sperimentale) e [Android](#android-arm64-preview-1-sperimentale) al momento non hanno un download.

</div>

Tekken 5 Native Recomp trasforma il programma di Tekken 5 per PlayStation 2 in un'applicazione nativa di Windows. **Due edizioni, trucchi integrati, gioco online e un launcher per tutto**, su un motore fatto per questo lavoro.

Non è un emulatore e non è un remake: il tuo PC traduce il programma stesso del gioco, una sola volta e prima di giocare, in codice che il tuo processore esegue direttamente.

> [!IMPORTANT]
> **Ti serve la tua copia del gioco.** Il pacchetto contiene il launcher, il motore e gli strumenti per preparare il gioco. Non contiene programmi del gioco, immagini disco, modelli, texture, suoni, filmati, scenari o BIOS: tutto questo viene dalla tua immagine disco.

*Un progetto indipendente realizzato da appassionati. Non è affiliato a Bandai Namco Entertainment né a Sony Interactive Entertainment, e non ne ha l'approvazione o il supporto.*

## Indice

- **Che cosa offre:** [Dual Edition](#dual-edition-due-versioni-unesperienza) · [IronCheats](#ironcheats-gioca-a-modo-tuo) · [IronNet](#ironnet-una-nuova-dimensione-multigiocatore) · [Come giocare online](#come-giocare-online) · [Integrated Launcher](#integrated-launcher-tutto-in-un-unico-posto) · [Contenuto originale](#contenuto-originale-preservato) · [Novità](#novità-della-101)
- **Installare e giocare:** [Piattaforme e requisiti](#piattaforme-e-requisiti) · [Linux Preview](#linux-preview-1-sperimentale) · [Android Preview](#android-arm64-preview-1-sperimentale) · [Installazione](#installazione-e-configurazione) · [Aggiornamento](#aggiornamento-dalle-versioni-precedenti) · [Immagine e comandi](#impostazioni-dellimmagine-e-comandi) · [Soluzione dei problemi](#soluzione-dei-problemi-più-comuni) · [Limiti noti](#limiti-noti)
- **Com'è fatto:** [Ingegneria](#sotto-il-cofano) · [Prestazioni](#prestazioni-e-compatibilità) · [Compilare](#compilare-dal-codice-sorgente) · [Licenze e avviso legale](#licenze-crediti-e-avviso-legale)

## Dual Edition: due versioni, un'esperienza

<p align="center"><img src="docs/assets/readme/dual-edition.svg" alt="Due dischi, PAL e NTSC-U, seguono ciascuno la propria strada e si incontrano su un'unica piattaforma Native Recomp" width="100%"></p>

L'edizione europea e quella americana del gioco, **entrambe in un solo download**. Non c'è altro da scegliere né da scaricare: dai il tuo disco al launcher e lui sa qual è.

| | PAL (Europa) | NTSC-U (America) |
|---|---|---|
| Disco | SCES-53202 | SLUS-21059 |
| Programma nativo | Lo crea il tuo PC | Lo crea il tuo PC |
| Modalità video | Progressivo 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressivo 60 Hz, NTSC 60 Hz |
| I tuoi salvataggi e impostazioni | `user` | `user/ntsc-u` |

- **Un programma nativo per ogni edizione**, non uno ritoccato per somigliare all'altro.
- **Impostazioni e memory card separate.** Puoi usare le due edizioni nella stessa installazione, e nessuna tocca i salvataggi dell'altra.
- **Immagine progressiva predefinita** in entrambe. Le modalità originali restano nelle impostazioni.

Le [immagini disco esatte](#piattaforme-e-requisiti) sono più sotto. Le altre regioni e versioni vengono rifiutate, e il launcher spiega perché.

## IronCheats: gioca a modo tuo

<p align="center"><img src="docs/assets/readme/ironcheats.svg" alt="Un pannello di controllo collegato a uno scudo che protegge una memory card" width="100%"></p>

Trucchi fatti per questo gioco e integrati nel prodotto, senza strumenti esterni. Sono nel launcher e nel menu che F1 apre mentre giochi.

- **Vita infinita**, per il giocatore 1, il giocatore 2 o entrambi.
- **Moltiplicatore dei danni** per ogni giocatore, da un decimo a dieci volte.
- **KO con un colpo** per ogni giocatore.
- **Tempo infinito**: l'orologio del round si ferma e la velocità del gioco non cambia.
- **Tutti i personaggi**, Devil Jin compreso, finché il trucco è attivo. Dal menu F1 puoi anche tenere per sempre nel tuo salvataggio il denaro e i personaggi nascosti, ma non Devil Jin: lui va ancora ottenuto nel gioco.

**I tuoi salvataggi sono protetti.** Da quando un trucco agisce, ciò che il gioco salva in quella sessione non arriva alla tua memory card, e lo schermo te lo segnala. Chiudi il gioco e la tua scheda è com'era. Se vuoi conservare denaro o personaggi, scegli la modifica permanente: è consentita solo in una sessione senza trucchi di combattimento, e prima fa una copia verificata della tua scheda. Puoi tornare a qualsiasi copia.

Tutto è spento finché non lo accendi tu. I trucchi agiscono solo in Tekken 5, non in Arcade History né in Devil Within, e mai online.

## IronNet: una nuova dimensione multigiocatore

<p align="center"><img src="docs/assets/readme/ironnet.svg" alt="Due computer si scambiano i pulsanti dei giocatori e tengono la stessa ora" width="100%"></p>

Combatti contro un'altra persona, ognuno sul proprio PC. **Non serve nessun account.**

### Come giocare online

**Prima di cominciare, servono a entrambi:**

- La versione per Windows **1.0.1, tutti e due**. Due versioni diverse non possono giocare insieme, e le anteprime per Linux e Android non hanno l'online.
- La **stessa edizione** del gioco: entrambi PAL o entrambi NTSC-U.
- Il gioco già funzionante: se puoi premere Gioca e combattere, sei pronto.

**Nella stessa casa o nella stessa rete**

1. Aprite entrambi il launcher e andate in **Online**.
2. La prima volta spiega che cosa vedrà l'altro giocatore. Scegliete **Solo cercare**. Se Windows chiede il permesso, accettatelo solo per le reti private.
3. Premete entrambi **Partita veloce**. L'incontro comincia da solo.

**Ognuno a casa propria**

1. Serve un *servizio d'incontro*: il posto su Internet dove i due PC si trovano. Oggi il progetto non ne ha uno pubblico; una comunità di giocatori può darti la sua riga di testo.
2. Aprite entrambi **Online**, **Altre opzioni**, **Servizio d'incontro**, e incollate la stessa riga.
3. Premi **Partita veloce** per giocare contro chiunque, o segui i passi qui sotto per giocare contro un amico.

**Per invitare un amico**

1. Premi **Crea una stanza**.
2. Premi **Copia** accanto a **Link d'invito** e mandalo al tuo amico in un messaggio privato.
3. Il tuo amico va in **Online**, **Entra con un invito**, e lo incolla. Se l'incontro non comincia da solo, premi **Inizia l'incontro**.

**Durante la partita**

- Scegli il personaggio come sempre. Online sono tutti aperti, anche quelli che non hai sbloccato.
- Nessuno può mettere in pausa nel mezzo di un incontro. Per la rivincita, basta continuare in modalità VS.
- Per uscire, premi Esc due volte, o tieni premuti Select e Start sul controller.
- I tuoi salvataggi non vengono toccati e i trucchi sono spenti.

> [!WARNING]
> **L'online è ancora in prova.** L'abbiamo provato solo con due copie del gioco su un solo PC, non tra due case. Può non funzionare o non collegarsi.
>
> **Gioca con persone di cui ti fidi.** I due PC di solito si collegano direttamente, quindi il tuo avversario può vedere il tuo indirizzo IP. Con un servizio d'incontro puoi evitarlo in Online, Altre opzioni, **Nascondi il mio indirizzo IP**.

Vuoi ospitare un servizio d'incontro per la tua comunità? [Ecco come si fa](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

### Quale modalità scegliere

**Se hai dubbi, non cambiare niente:** il launcher usa già quella consigliata. Le altre sono in Online, Altre opzioni, e dovete scegliere entrambi la stessa.

<p align="center"><img src="docs/assets/readme/ironnet-sync.svg" alt="Delay (Ritardo) aspetta ogni pulsante; Rollback torna indietro e ripete due fotogrammi quando uno arriva tardi; Adaptive (Adattivo) cambia metodo solo tra due incontri" width="100%"></p>

- **Ritardo, o Delay (consigliato).** L'immagine più stabile. Si adatta da solo alla vostra connessione.
- **Rollback (sperimentale).** I pulsanti rispondono prima, ma l'immagine può andare a scatti.
- **Adattivo, o Adaptive (sperimentale).** Comincia con Ritardo e può passare a Rollback tra due incontri, mai durante uno.

## Integrated Launcher: tutto in un unico posto

<p align="center"><img src="docs/assets/readme/integrated-launcher.svg" alt="Un pulsante centrale per giocare, collegato al disco, all'immagine, al benchmark, alla protezione, alla rete, alla memory card, agli aggiornamenti e alle impostazioni" width="100%"></p>

Per giocare non servono conoscenze tecniche. Il launcher e il gioco sono un solo programma e una sola finestra; parla **cinque lingue** e si usa con **controller, tastiera o mouse**.

- **Il tuo disco**: lo scegli una volta; il launcher riconosce l'edizione e da lì prepara il gioco.
- **La tua immagine**: modalità video, formato, scalatura, risoluzione interna e di uscita, ognuna per conto suo.
- **IronAdvisor**: la pagina *Benchmark* misura il tuo PC e consiglia le impostazioni.
- **IronCheats e IronNet**: ognuno ha la sua pagina.
- **I tuoi salvataggi**: restano nella tua cartella `user`, e ogni trucco permanente fa prima una copia della memory card.
- **Aggiornamenti**: il launcher chiede prima di installarli, e *Ripristina la versione* ti riporta a quella che avevi.
- **Se qualcosa va storto**: se una versione nuova non si avvia, torna da sola quella precedente.

Le **scelte automatiche** vanno bene per quasi tutti: puoi giocare senza toccare nessuna impostazione.

## Contenuto originale, preservato

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Cinque capsule di vetro conservano i giochi del disco: 1, 2, 3, 5 e DW" width="100%"></p>

Tutto viene dallo stesso disco e funziona in modo nativo: **Tekken 5**, **Devil Within** e **Arcade History**, con le versioni arcade di **Tekken 1, Tekken 2 e Tekken 3**.

Lo scopo è conservare l'esperienza originale, non sostituirla con una nostra versione delle regole. I personaggi, i tempi, le decisioni del computer e la musica sono opera del programma originale.

Queste modalità sono state aperte e giocate nelle nostre prove, ma non tutti i percorsi sono stati completati dall'inizio alla fine in ogni edizione. **StarBlade** non è disponibile: se lo scegli, il gioco lo segnala e Tekken 5 ricomincia.

## Novità della 1.0.1

- **Il tuo PC crea il gioco** dal tuo disco. Il download non contiene più nessun programma del gioco, e non c'è altro da installare.
- **Una sola finestra**: il launcher e il gioco sono ora un solo programma.
- **Nuovo launcher**, fatto per essere usato anche con il controller.
- **Nuovo trucco: tutti i personaggi**, Devil Jin compreso.
- **Gli aggiornamenti chiedono prima**, e non si installa nulla senza il tuo permesso.
- **La versione precedente torna da sola** se la nuova non si avvia.
- **Non c'è ancora**: la pagina delle copie della memory card, il rapporto diagnostico e RecompLauncher.

Le note di questa versione sono nella sua [pagina di download](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1).

## Piattaforme e requisiti

**Windows x64** è la piattaforma principale. Ci sono anche una prima [Linux Preview](#linux-preview-1-sperimentale) e una prima [Android Preview](#android-arm64-preview-1-sperimentale), entrambe sperimentali e al momento senza download.

| | |
|---|---|
| Sistema | Windows 10 (versione 1903 o successiva) o Windows 11, a 64 bit |
| Processore | A 64 bit con SSE2; consigliati 4 core o più. Usa SSE4.1 e AVX2 se ci sono |
| Scheda grafica | Vulkan 1.2, DirectX 12 o DirectX 11 (livello 11_0), con driver aggiornato |
| Memoria | 8 GB consigliati; nelle nostre prove il gioco ha usato tra 440 e 830 MB |
| Disco | Circa 380 MB per il programma e 700 MB liberi per preparare ogni edizione, più la tua immagine disco (da 4,1 a 4,5 GB) |
| Internet | Solo per scaricare il gioco, aggiornarlo e giocare via Internet |

Non c'è altro da installare e non servono permessi di amministratore. Questi requisiti derivano da ciò che usa il programma: la velocità sui PC più modesti non è stata misurata.

La tua immagine disco dev'essere completa e non modificata. Questo è lo SHA-256 di ogni edizione:

| Edizione | SHA-256 dell'immagine |
|---|---|
| PAL, SCES-53202 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| NTSC-U, SLUS-21059 | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |

### Linux Preview 1 (sperimentale)

> [!WARNING]
> **Anteprima sperimentale, non certificata.** È stata compilata su Windows (WSL2) e **non è ancora stata avviata su un vero PC Linux né su uno Steam Deck**. Non sostituisce la versione per Windows, che è il download principale.

**Questa anteprima al momento non ha un download.** Si presenta come `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (consigliato) o `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, ciascuno con il suo `.sha256`. Sono programmi Linux nativi: niente Wine e niente Proton.

| | |
|---|---|
| Sistema | Linux x86-64 con glibc 2.38 o successiva: SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Scheda grafica | Vulkan 1.2 con il suo driver (Mesa RADV o ANV, NVIDIA). Su Linux non c'è DirectX |
| Librerie | X11 o Wayland, PipeWire, PulseAudio o ALSA. `libvulkan.so.1` e `libcrypto.so.3` (OpenSSL 3) sono quelle del sistema; l'AppImage le contiene entrambe solo come riserva. FUSE è facoltativo: l'AppImage funziona anche estratto (`--appimage-extract`, o `APPIMAGE_EXTRACT_AND_RUN=1`) |

1. AppImage: rendilo eseguibile (`chmod +x`) e metti accanto la tua immagine del disco. tar.gz: estrailo, per esempio in `~/Games`, e copia la tua immagine del disco nella sua cartella `ISO`.
2. Avvia l'AppImage, o `./tekken5.sh`. Riconosce l'edizione del disco e parte a schermo intero alla risoluzione dello schermo (1280 x 800 su Steam Deck). Senza disco, si apre il menu del gioco sull'elenco dei file.
3. Su Steam Deck: in modalità Desktop, Steam, *Aggiungi un gioco non di Steam*, l'AppImage (o `tekken5.sh`). Non scegliere Proton. Il file `STEAM_DECK.md` del pacchetto spiega i dettagli.

**Non inclusi in questa anteprima:** il launcher grafico (lo sostituisce il menu del gioco, con il controller), la stanza online, IronNet Rollback, gli aggiornamenti automatici e il Benchmark. È compilata senza PGO e la sua velocità non è stata misurata.

**Log di diagnostica e prove della community:** avvia l'AppImage con `--diagnostics`, o esegui `./tekken5.sh --diagnostics` nella cartella del gioco. Scrive `registros/launcher.log` nella cartella dei dati (`~/.local/share/Tekken5NativeRecomp` con l'AppImage, `user` accanto a `tekken5.sh`) e indica il log del gioco stesso, `pal/registros/sistema.log` o `ntsc-u/registros/sistema.log`. Apri una [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con la tua distribuzione o versione di SteamOS, la tua scheda grafica, il formato usato, cosa ha funzionato (avvio, immagine, audio, controller, combattimenti, salvataggio e caricamento, uscita) e quei due file. Le segnalazioni da uno **Steam Deck** sono le più necessarie.

### Android ARM64 Preview 1 (sperimentale)

> [!WARNING]
> **Versione preliminare sperimentale, non certificata. Non è ancora stata avviata su alcun dispositivo Android.** È stata compilata su Windows (WSL2) e verificata solo in modo statico: architettura, allineamento, manifest, firma e integrità dell'archivio. Non sostituisce la versione per Windows, che è il download principale.

**Questa anteprima al momento non ha un download.** Si presenta come `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` e il suo `.sha256`. È un'unica app per le due edizioni, PAL e NTSC-U, con il gioco tradotto in codice ARM64 nativo: niente emulatore PS2, niente Wine, nessuna traduzione x86.

| | |
|---|---|
| Sistema | Android 10 (API 29) o successivo, ARM a 64 bit (arm64-v8a) |
| Grafica | **Vulkan 1.2** con semafori timeline e blending a doppia sorgente. I dispositivi il cui driver offre solo Vulkan 1.1 (per esempio alcuni Adreno 6xx meno recenti) non possono ancora avviarla; il launcher avvisa se manca Vulkan 1.2 |
| Permessi | Solo vibrazione (comandi touch). Niente Internet, nessun permesso di archiviazione, nessun account, niente pubblicità, nessuna telemetria |

1. Copia l'APK sul dispositivo e aprilo; consenti *l'installazione di app sconosciute* al tuo gestore file quando Android lo chiede.
2. Nel launcher, **Scegli il disco** e seleziona l'immagine del tuo disco con il selettore di file di Android. Può stare nella memoria interna, su una **scheda microSD** o su una chiavetta USB; viene letta dov'è e mai copiata. L'edizione si riconosce da sola, e ogni edizione tiene il proprio disco, le impostazioni e la memory card.
3. **Gioca**. *Immagine, audio, controller e trucchi* apre il menu del gioco stesso (immagine IronGS, audio, assegnazione dei tasti, IronCheats).

- **Controller:** USB, Bluetooth e integrati (Xbox, DualShock 4, DualSense, console Android) tramite SDL3, con riconnessione e due giocatori. Con un controller non serve mai toccare lo schermo. Menu del gioco: tasto Menu/Guide, Indietro, L3 + R3, oppure Select + Start per un secondo.
- **Comandi touch (facoltativi):** *Automatico* (predefinito: visibili solo finché non c'è un controller), *Attivi* o *Disattivati*. Croce o stick analogico, quattro tasti, L1/R1, L2/R2, Select, Start e Menu; opacità, dimensione e posizione si possono cambiare e ripristinare. Sono disegnati a parte dall'immagine del gioco e, nascosti, non costano nulla.
- **Non presente in questa versione preliminare:** IronNet (serve OpenSSL per Android; solo offline), un percorso Vulkan 1.1, percorsi NEON scritti a mano (si usa il percorso portabile esatto; le varianti x86 SSE4.1 e AVX2 non esistono su ARM) e PGO. Le istruzioni EFU della VU usano la libreria matematica di Android, quindi i risultati possono differire da Windows nell'ultimo bit.

**Provala e invia le diagnostiche, per favore.** Nel launcher, **Esporta diagnostica** salva uno zip dove vuoi (dispositivo, versioni di Android e Vulkan, impostazioni, controller rilevati, i registri del gioco ed eventuali rapporti di crash; mai le memory card, il disco o dati personali). Apri una [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con il modello del dispositivo, la versione di Android, l'edizione, cosa ha funzionato (avvio, immagine, audio, controller, touch, combattimenti, salvataggio e caricamento) e quello zip.

**Codice sorgente:** il branch [`android-preview.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-preview.1) (la v1.0.0 più i port Linux e Android; come compilarlo in [docs/ANDROID.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/android-preview.1/docs/ANDROID.md)). L'APK è firmato con la chiave propria del progetto, conservata in privato; le prossime versioni Android saranno firmate con la stessa chiave e si installeranno sopra questa.

## Installazione e configurazione

1. Scarica `Tekken5NativeRecomp-v1.0.1-Windows-x64.zip` dalla [sua pagina GitHub](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1). Puoi verificarlo con `SHA256SUMS.txt`.
2. Estrai tutto lo zip in una cartella in cui puoi scrivere, per esempio `C:\Giochi\Tekken5NativeRecomp`. Non usare `Programmi`.
3. Apri `Tekken5NativeRecomp.exe`.
4. Premi **Scegli il disco**, prendi la tua immagine disco e poi premi **Prepara il gioco**. Il tuo PC traduce e compila il gioco; sul nostro PC di prova ci sono voluti da 3 a 6 minuti. Si fa una sola volta per edizione.
5. Premi **Gioca**. Se vuoi, **Benchmark** misura il tuo PC e ti consiglia le impostazioni.

La memory card, le impostazioni, le catture e i registri sono nella cartella `user`, accanto al launcher. Non viene scritto nulla fuori dalla cartella del gioco, tranne i link di invito se li attivi.

Windows può mostrare un avviso perché il programma non è firmato con un certificato commerciale. Scaricalo solo da questa pagina e confronta il suo SHA-256.

[RecompLauncher](https://recomplauncher.com) non può ancora installare né avviare questa versione.

## Aggiornamento dalle versioni precedenti

<p align="center"><img src="docs/assets/readme/updates.svg" alt="Un pacchetto di aggiornamento, una memory card dietro uno scudo e una strada per tornare alla versione precedente" width="100%"></p>

- **Da qualsiasi versione precedente:** il tuo launcher non ti proporrà questa. Scarica lo zip ed **estrailo sopra la cartella che hai già**. La tua cartella `user`, con salvataggi e impostazioni, resta. Lo abbiamo provato sopra la 1.0.0; se vieni da una più vecchia, copia prima la tua cartella `user`.
- **Da quel momento** apri `Tekken5NativeRecomp.exe`. Il vecchio `Tekken5Launcher.exe` resta nella cartella, ma non avvia più il gioco.
- **Prossime versioni preliminari:** perché ti vengano proposte, scegli *Anche quelle di prova* in Aggiornamenti, *Versioni da ricevere*.

**Ogni aggiornamento è firmato.** Il launcher controlla la firma e ogni file prima di usarlo, e non cambia nulla fino alla fine: se qualcosa non riesce, la tua versione resta com'era.

Se una versione nuova ne ha bisogno, il launcher prepara di nuovo il gioco dal tuo disco. Per maggiore tranquillità, copia la tua cartella `user` prima di aggiornare.

## Impostazioni dell'immagine e comandi

- **Risoluzione interna**: la finezza con cui viene disegnato il gioco, da x1 (quella della PlayStation 2) a x8. È ciò che più impegna la scheda grafica.
- **Risoluzione di uscita**: la dimensione dello schermo o della finestra. È indipendente da quella interna.
- **Scalatura allo schermo**: Bilineare è la più leggera; FSR 1 e Lanczos danno bordi più nitidi.
- **Formato immagine**: 4:3, come l'originale; 16:9, con la vista larga del gioco stesso; oppure a tutto schermo.
- **Modalità video**: è consigliato il progressivo a 60 Hz. La modalità PAL a 50 Hz va alla velocità originale di quella modalità, come sulla console.

Se il gioco è lento, abbassa prima la risoluzione interna e poi usa Bilineare. Burning Temple e Moonlit Wilderness sono gli scenari più pesanti. Tecnologia grafica e sincronia dell'immagine sono in Impostazioni, **Immagine e schermo**, e il ritardo dell'audio in Audio e controller; la scelta automatica va bene per quasi tutti.

| Tasto o pulsante | Azione |
|---|---|
| W A S D, U I O, J K L, Invio | Direzioni, pulsanti e START. Si può cambiare tutto |
| F1, oppure L3 + R3 sul controller | Menu delle impostazioni del gioco |
| F11 o Alt + Invio | Finestra o schermo intero |
| F12 | Cattura dello schermo, in `user/capturas` |
| START + SELECT, in Arcade History | Torna a Tekken 5 |

I controller vengono riconosciuti quando li colleghi, con la vibrazione e per due giocatori.

## Soluzione dei problemi più comuni

- **Il launcher non accetta il tuo disco.** L'immagine è di un'altra regione o è incompleta. Rifalla dal tuo disco e confronta il suo SHA-256 con la tabella qui sopra.
- **Il gioco non si apre.** Aggiorna il driver della scheda grafica. Se continua, scegli DirectX 11 in Impostazioni, Immagine e schermo, Tecnologia grafica.
- **«Un altro programma occupa la memoria che serve al gioco».** Chiudi overlay, registratori e strumenti simili, e riprova.
- **«Un file è danneggiato o modificato».** Estrai di nuovo lo zip di questa versione nella sua cartella. Un antivirus potrebbe aver rimosso un file.
- **Il gioco è lento o va a scatti.** Abbassa la risoluzione interna, usa Bilineare, chiudi gli altri programmi e ripeti il Benchmark.
- **L'audio si interrompe.** Aumenta un po' il ritardo dell'audio in Impostazioni, Audio e controller.
- **L'immagine non passa a 16:9.** Riavvia il gioco e controlla il formato nelle opzioni video del gioco stesso.
- **Online non appare nessuno.** Controllate di avere entrambi la stessa versione, la stessa edizione e la pagina Online aperta. In case diverse, serve a entrambi lo stesso servizio d'incontro. Consenti il gioco nel firewall di Windows, solo per le reti private.
- **La memory card.** Il gioco tiene una propria copia di sicurezza. Mentre giochi, F1, IronCheats, *Ripristina una copia* torna a una copia fatta prima di un trucco permanente.

Per segnalare un problema, apri una [segnalazione](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) e racconta che cosa stavi facendo, con quale edizione e con quale scheda grafica. I registri sono in `user/registros`; leggili prima di condividerli, perché possono mostrare i nomi delle tue cartelle.

## Limiti noti

- Provato su un PC fisso con Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); le versioni precedenti, anche su una ROG Ally X. Non certificato su Windows 10, su un Windows appena installato, con grafica Intel o con altre schede AMD.
- Gioco online: non provato tra PC separati né su Internet reale, e non c'è un server pubblico. Rollback e Adattivo sono sperimentali.
- La modifica permanente che apre i personaggi nascosti non apre Devil Jin; il trucco *Tutti i personaggi* sì, finché è attivo.
- Arcade History e Devil Within: non tutti i percorsi sono stati completati in ogni edizione. StarBlade non è disponibile.
- Non c'è una modalità progressiva a 50 Hz: il gioco originale non ce l'ha.
- Per cambiare il formato immagine bisogna riavviare il gioco.
- La versione 1.0.1 è solo per Windows, ed è una versione preliminare. Linux Preview 1 non è ancora stata avviata su hardware reale. Android ARM64 Preview 1 non è ancora stata avviata su alcun dispositivo Android.

## Sotto il cofano

Da qui in poi, questa pagina è per chi vuole sapere come funziona.

### Native Recomp Engine

<p align="center"><img src="docs/assets/readme/native-recomp-engine.svg" alt="Schema: EE, VU0 e VU1 passano per il codice ricompilato; i servizi di sistema per l'HLE; l'interprete è la riserva; tutto si unisce in un solo motore" width="100%"></p>

Diversi modi di far funzionare la stessa console, che collaborano in un unico motore:

- **La ricompilazione esatta** è il modo principale. Il programma del processore centrale, l'Emotion Engine (EE), viene tradotto in anticipo, insieme ai programmi noti delle sue due unità vettoriali: i quattro di VU0 e quasi tutti quelli di VU1.
- **L'HLE selettivo** (emulazione di alto livello: fare ciò che fa una funzione invece di eseguirla) è riservato ai servizi di sistema della console. Si usa solo dove il comportamento è compreso e verificato. **Nella 1.0.1 nulla della logica del gioco viene sostituito in questo modo.**
- **L'interprete di riserva** esegue ciò che non ha una versione nativa: il processore di ingresso e uscita della console e qualsiasi programma vettoriale assente dall'inventario. È il caso di due programmi rari di VU1 in PAL. Il risultato è lo stesso, a un costo maggiore.

Ogni modifica del motore viene confrontata con la versione esatta: immagine, audio e stato della console, fotogramma per fotogramma nelle scene provate.

### IronGS

<p align="center"><img src="docs/assets/readme/irongs.svg" alt="Un nucleo grafico con tre rami: DirectX 11, DirectX 12 e Vulkan" width="100%"></p>

IronGS riproduce il Graphics Synthesizer, il chip grafico di PlayStation 2. È **un unico nucleo condiviso con tre uscite**, non tre motori diversi: DirectX 11, DirectX 12 e Vulkan hanno dato la stessa immagine nei nostri confronti.

- Risoluzione interna da x1 a x8, con passi frazionari (x1,25, x1,5 e x1,75), e risoluzione di uscita a parte.
- Uscita progressiva, senza l'effetto pettine del video interlacciato.
- Trasferimenti verso la scheda grafica ordinati in modo da non doverla aspettare, e memoria delle texture limitata.
- La scelta automatica prende la prima tecnologia che la tua scheda supporta.

### Scalatura dell'immagine

<p align="center"><img src="docs/assets/readme/image-scaling.svg" alt="Lo stesso emblema disegnato con pochi pixel, con più pixel e con bordi puliti" width="100%"></p>

| | Che cosa fa |
|---|---|
| Risoluzione interna | La dimensione a cui il gioco viene davvero disegnato. Più risoluzione significa più dettaglio reale, e più lavoro |
| Passi interi, da x1 a x8 | Ogni pixel originale diventa un numero intero di pixel |
| Passi frazionari, da x1,25 a x1,75 | Passi intermedi, per le schede grafiche che non reggono x2 |
| Risoluzione di uscita | La dimensione della tua finestra o del tuo schermo |
| Filtro di scalatura | Passa dall'una all'altra: Bilineare, FSR 1 (ricostruisce i bordi) o Lanczos |
| Nitidezza e FXAA | Facoltativi: l'una fa risaltare il dettaglio, con FSR 1 o Lanczos; l'altro ammorbidisce i bordi seghettati |

**IronScaler**, il nostro filtro di ricostruzione, è un esperimento di laboratorio. Non ha raggiunto i suoi obiettivi di qualità e **non fa parte della 1.0.1**.

### Multi-SIMD

<p align="center"><img src="docs/assets/readme/multi-simd.svg" alt="Un processore con tre modi di eseguire: SSE2, SSE4.1 e AVX2, che lavora con il doppio dei dati alla volta" width="100%"></p>

Le istruzioni vettoriali fanno più calcoli insieme. Il motore è compilato per **SSE2, SSE4.1 e AVX2** e all'avvio prende la migliore che il tuo processore e Windows consentono; il gioco viene compilato sul tuo PC solo per quella. I processori vecchi possono eseguirlo e quelli moderni sfruttano ciò che hanno. Le tre danno lo stesso risultato; la velocità sui processori vecchi non è stata misurata.

### PGO: ottimizzazione guidata dal profilo

<p align="center"><img src="docs/assets/readme/pgo.svg" alt="Di tutte le strade del programma, la più usata è illuminata e va dritta" width="100%"></p>

Si gioca con una compilazione speciale che conta quali strade prende il programma. Il compilatore usa poi quel profilo per tenere insieme il codice che si esegue insieme, favorire le strade frequenti e risparmiare salti inutili. Ciò che viene calcolato non cambia. Il guadagno è nelle [misurazioni](#prestazioni-e-compatibilità), e il metodo in [docs/PGO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/PGO.md).

### IronAdvisor

<p align="center"><img src="docs/assets/readme/ironadvisor.svg" alt="Un indicatore misura il PC e segnala una di tre opzioni" width="100%"></p>

È dietro la pagina **Benchmark**. Gioca gli stessi secondi di un incontro con ogni tecnologia grafica, misura il tuo PC e consiglia tecnologia, risoluzione e scalatura. Impiega da 30 a 90 secondi e non cambia nulla senza il tuo permesso. È un buon punto di partenza, non una promessa: uno scenario più pesante può chiedere più di quanto misurato.

### Audio e sincronizzazione

<p align="center"><img src="docs/assets/readme/audio-sync.svg" alt="Due orologi che concordano, con un'onda sonora stabile tra loro" width="100%"></p>

La console e il tuo PC hanno orologi diversi. Il motore mantiene il gioco alla frequenza originale di ogni modalità e fa in modo che l'audio lo segua: la velocità di riproduzione si regola al massimo di mezzo per cento, e quella del gioco mai. L'immagine può aspettare lo schermo oppure no, come preferisci, e una breve coda assorbe le pause della scheda grafica. Questo riduce il rischio di interruzioni e di movimento irregolare; nessun sistema può escluderli su tutti i PC.

## Prestazioni e compatibilità

<p align="center"><img src="docs/assets/readme/performance.svg" alt="Lavoro del thread principale per fotogramma: 5,30, 5,53 e 3,86 millisecondi, dei 16,67 disponibili a 60 Hz" width="100%"></p>

Il codice nativo, un renderer più leggero e una memoria limitata lasciano ampio margine sul nostro PC di prova. Il grafico mostra il lavoro del thread principale in un fotogramma tipico (mediana), in millisecondi, rispetto al tempo che c'è a 60 Hz. Meno è meglio.

| Versione 1.0.0, a velocità normale e con audio | Grafica e processore | Lavoro per fotogramma | Fotogrammi in ritardo |
|---|---|---|---|
| PAL, Survival | DirectX 12, AVX2 | 5,30 ms | 0 su 600 |
| PAL, Time Attack | DirectX 11, SSE2 | 5,53 ms | 0 su 600 |
| NTSC-U, Tekken 1 | Vulkan, AVX2 | 3,86 ms | 0 su 549 |

Quanto ha guadagnato il PGO da solo quando è stato aggiunto (versione 1.0.0-dev.2, Vulkan scelto automaticamente, AVX2, a 60 Hz):

| Scena | Senza PGO | Con PGO |
|---|---|---|
| PAL, Survival | 6,45 ms | 5,62 ms |
| NTSC-U, un incontro | 6,31 ms | 5,41 ms |

**Condizioni:** Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER, Windows 11, risoluzione interna x1, progressivo a 60 Hz, in finestra, in scene di circa dieci secondi. I thread che preparano e disegnano l'immagine lavorano a parte e non sono in queste cifre.

Questi numeri descrivono solo quel PC. Non dicono come funziona il gioco su console portatili, PC vecchi o altre schede grafiche, e non affermiamo che funzioni su tutti. Se il tuo ha meno potenza, la risoluzione interna è la prima cosa da abbassare, e **Benchmark** lo fa per te.

## Compilare dal codice sorgente

Il repository non contiene codice del gioco. Il codice pubblicato qui è quello della 1.0.0; quello della 1.0.1 non è ancora pubblicato. La guida allo sviluppo è in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (in spagnolo), e IronNet, la libreria del gioco online, ha [la sua](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (in inglese).

## Licenze, crediti e avviso legale

Il codice proprio del progetto è sotto la licenza Apache 2.0 ([LICENSE](LICENSE)). Si basa su ps2-web-recomp (MIT), IronGS Core (Apache-2.0 e MIT) e SDL3 (Zlib), e include il DirectX Shader Compiler e il runtime di Visual C++ di Microsoft, e il compilatore di LLVM per preparare il gioco. Il `NOTICE` del download elenca tutti i componenti, e le loro licenze sono nella cartella `licenses` della versione. Le illustrazioni di questa pagina sono state disegnate per il progetto e non contengono nulla del gioco.

Il programma tradotto che crea il tuo PC deriva dal programma originale del gioco. Non lo copre la licenza di questo progetto né alcuna licenza libera: tienilo per te.

Il launcher mostra il logo di Tekken 5 per indicare di quale gioco si tratta. Il logo appartiene a Bandai Namco Entertainment, che non ne ha autorizzato né approvato l'uso qui, e nessuna licenza di questo progetto lo copre.

Tekken è un marchio e un'opera protetta di Bandai Namco Entertainment. PlayStation è un marchio di Sony Interactive Entertainment. Questo progetto non è affiliato a nessuna delle due e non ne ha l'approvazione. Ti serve la tua copia del gioco, ottenuta legalmente.
