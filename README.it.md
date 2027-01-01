# TEKKEN 5 — NATIVE RECOMP

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![License](https://img.shields.io/badge/license-Apache--2.0-green)

**Tekken 5 per PlayStation 2, edizioni europea (PAL) e americana (NTSC-U), come programma nativo per Windows.**

*Un progetto indipendente realizzato da appassionati. Non è un prodotto ufficiale: non è affiliato a Bandai Namco Entertainment né a Sony Interactive Entertainment, e non ne ha l'approvazione o il supporto.*

## Presentazione del progetto

Tekken 5 Native Recomp prende il programma originale del gioco e lo traduce, in anticipo, in codice che il tuo processore esegue direttamente. Non è un emulatore né un remake: è lo stesso gioco, con i suoi lottatori, le sue regole, la sua musica e il suo ritmo, disegnato da un nuovo motore grafico, IronGS Core.

**Ti serve il tuo disco.** Il pacchetto contiene il launcher, il motore e i programmi del gioco già tradotti. Non contiene immagini disco, modelli, texture, suoni, filmati o scenari, né il BIOS: il gioco legge tutto questo dalla tua copia del disco mentre funziona.

Sono inclusi, tutti nativi e dallo stesso disco: **Tekken 5**, **Devil Within** e le versioni arcade di **Tekken 1, 2 e 3** (Arcade History).

## Novità della 1.0.0

- **L'edizione americana.** NTSC-U (SLUS-21059) ha il proprio programma nativo accanto a quello PAL. Il launcher riconosce il tuo disco da solo.
- **Gioco online con IronNet.** Duelli tra due PC, cifrati e senza account: partita veloce, stanze e inviti. Leggi prima [che cosa è stato provato e che cosa no](#gioco-online-ironnet).
- **Immagine progressiva di serie.** Le due edizioni partono in progressivo a 60 Hz. Le modalità originali, PAL a 50 Hz compresa, restano nelle impostazioni.
- **Nuovo launcher**, con un menu principale, pagine per tutto e uso completo con mouse, tastiera o controller. Le impostazioni tecniche restano in disparte finché non le chiedi.
- **Meno lavoro per il processore**: circa un decimo in meno nel thread principale, misurato sul PC di prova, con la stessa immagine e lo stesso audio.
- **Burning Temple**: la foschia di calore copre tutta l'immagine, senza il taglio al centro.
- **Avvio più affidabile**: se un altro programma ha occupato la memoria che serve al gioco, questo riprova da solo e, se non può partire, ti dice perché.

Tutto è nell'[elenco completo delle modifiche](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md) (in inglese).

## Compatibilità PAL e NTSC-U

| | PAL (Europa) | NTSC-U (America) |
|---|---|---|
| Disco | SCES-53202 | SLUS-21059 |
| SHA-256 dell'immagine | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| Modalità video | Progressivo 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressivo 60 Hz, NTSC 60 Hz |
| I tuoi salvataggi e impostazioni | `user` | `user/ntsc-u` |

L'immagine deve essere completa e non modificata. Le altre regioni e versioni vengono rifiutate, e il launcher spiega il motivo. Puoi usare le due edizioni nella stessa installazione; ognuna ha la propria memory card. Online, i due giocatori hanno bisogno della stessa edizione.

## Requisiti di sistema

| | |
|---|---|
| Sistema | Windows 10 (versione 1903 o successiva) o Windows 11, a 64 bit |
| Processore | A 64 bit con SSE2; consigliati 4 core o più. Usa SSE4.1 e AVX2 se ci sono |
| Scheda grafica | Vulkan 1.2, DirectX 12 o DirectX 11 (livello 11_0), con driver aggiornato |
| Memoria | 8 GB consigliati; nelle nostre prove il gioco ha usato tra 440 e 830 MB |
| Disco | Circa 1,5 GB liberi per due versioni installate, più la tua immagine disco (da 4,1 a 4,5 GB) |
| Internet | Solo per scaricare il gioco, aggiornarlo e giocare via Internet |

Non c'è altro da installare e non servono permessi di amministratore. Questi requisiti derivano da ciò che usa il programma: la velocità sui PC più modesti non è stata misurata.

## Installazione e configurazione

1. Scarica `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` da [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases). Puoi verificarlo con `SHA256SUMS.txt`.
2. Estrai tutto lo zip in una cartella in cui puoi scrivere, per esempio `C:\Giochi\Tekken5NativeRecomp`. Non usare `Programmi`.
3. Apri `Tekken5Launcher.exe`.
4. Scegli la tua immagine disco, o lascia che il launcher la cerchi. La prima volta controlla l'immagine intera, e ci mette qualche secondo.
5. Premi **Gioca**. Prima della prima partita, **Benchmark** si offre di misurare il tuo PC e consigliarti le impostazioni. Puoi saltarlo.

La memory card, le impostazioni, le catture e i registri sono nella cartella `user`, accanto al launcher. Non viene scritto nulla fuori dalla cartella del gioco, tranne i link di invito se li attivi.

Windows può mostrare un avviso perché il programma non è firmato con un certificato commerciale. Scaricalo solo da questa pagina e confronta il suo SHA-256.

Con [RecompLauncher](https://recomplauncher.com) puoi installare e avviare l'edizione PAL; in quel caso, è RecompLauncher a occuparsi degli aggiornamenti.

## Aggiornamento dalle versioni precedenti

- **Dalla 0.2.0, dalla 0.1.0 o dalla 0.0.2:** apri il launcher. Trova questa versione, la controlla e la installa. Salvataggi, impostazioni, lingua e disco restano.
- **Dalla 0.0.1:** scarica lo zip ed **estrailo sopra la tua cartella della 0.0.1**. La tua cartella `user` resta.
- **Tornare indietro:** in Aggiornamenti, *Ripristina la versione* torna a quella che avevi, che resta installata accanto alla nuova.

Con l'aggiornamento cambiano due cose: l'immagine parte in progressivo a 60 Hz e le impostazioni tecniche sono nascoste. Entrambe si possono cambiare nelle impostazioni. Per maggiore tranquillità, fai prima una copia in Impostazioni, Memory card.

Ogni aggiornamento è firmato. Il launcher controlla la firma e ogni file prima di usarlo, e nulla cambia fino alla fine: se qualcosa va storto, la tua versione resta com'era.

## Impostazioni grafiche e prestazioni

- **Risoluzione interna**: la finezza con cui viene disegnato il gioco, da x1 (quella della PlayStation 2) a x8. È ciò che più impegna la scheda grafica.
- **Risoluzione di uscita**: la dimensione dello schermo o della finestra. È indipendente da quella interna.
- **Scalatura allo schermo**: Bilineare è la più leggera; FSR 1 e Lanczos danno bordi più nitidi.
- **Formato immagine**: 4:3, come l'originale; 16:9, con la vista larga del gioco stesso; oppure a tutto schermo.
- **Modalità video**: è consigliato il progressivo a 60 Hz. La modalità PAL a 50 Hz va alla velocità originale di quella modalità, come sulla console.

Se il gioco è lento, abbassa prima la risoluzione interna e poi usa Bilineare. **Benchmark** lo fa per te in 30-90 secondi e non cambia nulla senza il tuo permesso. Burning Temple e Moonlit Wilderness sono gli scenari più pesanti.

In Impostazioni, Sistema, le **Opzioni avanzate** mostrano le impostazioni tecniche: tecnologia grafica (Vulkan, DirectX 12 o 11), sincronia dell'immagine, ritardo dell'audio e modalità del processore. La scelta automatica va bene per quasi tutti, e le tre tecnologie grafiche danno la stessa immagine.

## Gioco online: IronNet

IronNet propone duelli tra due giocatori con la stessa edizione e la stessa versione del programma. L'incontro è cifrato, va direttamente da un PC all'altro quando è possibile e non richiede un account. Online ci sono tutti i lottatori, qualunque cosa tu abbia sbloccato. La tua memory card non viene toccata e i trucchi sono disattivati.

- **Partita veloce** cerca un avversario, e l'incontro comincia da solo.
- **Crea una stanza** ne apre una che gli altri vedono nella tua rete e in cui entrano con un clic, oppure una privata su invito.
- **Entra con un invito** accetta il link o il codice che ti manda il tuo avversario. Un link non entra mai in una stanza senza chiedertelo.

**Questa versione non ha un server pubblico.** Senza, IronNet trova giocatori nella tua rete. Per trovarli via Internet serve un *servizio d'incontro*, che qualunque comunità può ospitare: incolla la sua riga in Online, Altre opzioni. [Come ospitarne uno](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md) (in inglese).

**Che cosa è stato provato:** incontri completi tra due copie del gioco sullo stesso PC, simulando linee buone, lente e con perdite. **Che cosa no:** due PC distinti e Internet reale. Per questo il gioco online non è certificato via Internet, e ci farebbe piacere sapere come va.

Il tuo avversario può vedere il tuo indirizzo IP, perché i due PC si collegano direttamente. Con un servizio d'incontro puoi nasconderlo in Altre opzioni; allora l'incontro passa da quel servizio.

## Rollback e Adattivo: limiti

**Ritardo** è il modo normale di giocare e quello consigliato: i due PC aspettano i pulsanti dell'altro e l'immagine è la più stabile. Il ritardo viene misurato e scelto da solo.

Ci sono altri due metodi in Online, Altre opzioni, e sono **sperimentali**:

- **Rollback**: meno ritardo, ma quando un pulsante arriva tardi il gioco corregge ciò che si era già visto, e l'immagine può andare a scatti.
- **Adattivo**: inizia con Ritardo e può passare a Rollback tra un incontro e l'altro, mai durante un incontro, se su nessuno dei due PC si vedrebbero scatti. Nelle nostre prove è rimasto quasi sempre su Ritardo.

Si usano solo se i due giocatori scelgono lo stesso; altrimenti l'incontro usa Ritardo. Impegnano il processore più di Ritardo. Sono stati provati solo con linee simulate su un unico PC.

## Soluzione dei problemi più comuni

- **«Non è un disco compatibile».** L'immagine è di un'altra regione o è incompleta. Rifalla dal tuo disco e confronta il suo SHA-256 con la tabella qui sopra.
- **Il gioco non si apre.** Aggiorna il driver della scheda grafica. Se continua, scegli DirectX 11 in Opzioni avanzate, Tecnologia grafica.
- **«Un altro programma occupa la memoria che serve al gioco».** Chiudi overlay, registratori e strumenti simili, e riprova.
- **«Un file è danneggiato o modificato».** Estrai di nuovo lo zip di questa versione nella sua cartella. Un antivirus potrebbe aver rimosso un file.
- **Il gioco è lento o va a scatti.** Abbassa la risoluzione interna, usa Bilineare, chiudi gli altri programmi e ripeti il Benchmark.
- **L'audio si interrompe.** Aumenta un po' il ritardo dell'audio in Opzioni avanzate.
- **L'immagine non passa a 16:9.** Riavvia il gioco e controlla il formato nelle opzioni video del gioco stesso.
- **Online non appare nessuno.** Entrambi i giocatori devono avere la stessa versione, la stessa edizione e la pagina Online aperta. Consenti il gioco nel firewall di Windows, solo per le reti private.
- **La memory card.** Il gioco tiene una propria copia di sicurezza. In Impostazioni, Memory card, puoi tornare a una copia precedente.

Per segnalare un problema, apri una [segnalazione](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) con il file creato da Impostazioni, Sistema, *Rapporto diagnostico*. Non include il tuo nome, quello del tuo PC o i tuoi salvataggi.

## Comandi

| Tasto o pulsante | Azione |
|---|---|
| W A S D, U I O, J K L, Invio | Direzioni, pulsanti e START. Si può cambiare tutto |
| F1, oppure L3 + R3 sul controller | Menu delle impostazioni del gioco |
| F11 o Alt + Invio | Finestra o schermo intero |
| F12 | Cattura dello schermo, in `user/capturas` |
| START + SELECT, in Arcade History | Torna a Tekken 5 |

I controller vengono riconosciuti quando li colleghi, con la vibrazione e per due giocatori.

## Limiti noti

- Provato su un PC fisso con Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); le versioni precedenti, anche su una ROG Ally X. Non certificato su Windows 10, su un Windows appena installato, con grafica Intel o con altre schede AMD.
- Gioco online: vedi sopra. Non provato tra PC distinti né su Internet reale.
- **StarBlade** non è disponibile. Se lo scegli, il gioco lo segnala e Tekken 5 ricomincia.
- I trucchi agiscono solo in Tekken 5, non in Devil Within né nei giochi arcade. Mentre li usi, non viene salvato nulla sulla memory card.
- Non c'è una modalità progressiva a 50 Hz: il gioco originale non ce l'ha.
- Per cambiare il formato immagine bisogna riavviare il gioco.
- Solo per Windows.

## Compilare dal codice sorgente

Il repository non contiene codice del gioco. I programmi pubblicati li compila il responsabile del progetto a partire dai propri dischi. La guida allo sviluppo è in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (in spagnolo), e IronNet, la libreria del gioco online, ha [la sua](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (in inglese).

## Licenze, crediti e avviso legale

Il codice proprio del progetto è pubblicato con licenza Apache 2.0 ([LICENSE](LICENSE)). Si basa su ps2-web-recomp (MIT), IronGS Core (Apache-2.0 e MIT) e SDL3 (Zlib), e include il compilatore di shader DirectX e le librerie Visual C++ di Microsoft. [NOTICE](NOTICE) elenca tutti i componenti, e le loro licenze sono nella cartella `licenses` della versione.

I programmi del gioco tradotti (`tekken5.exe` e `tekken5us.exe`) derivano dagli eseguibili originali. Non li copre la licenza di questo progetto né alcuna licenza libera.

Il launcher mostra il logo di Tekken 5 per indicare di quale gioco si tratta. Il logo appartiene a Bandai Namco Entertainment, che non ne ha autorizzato né approvato l'uso qui, e nessuna licenza di questo progetto lo copre.

Tekken è un marchio e un'opera protetta di Bandai Namco Entertainment. PlayStation è un marchio di Sony Interactive Entertainment. Questo progetto non è affiliato a nessuna delle due e non ne ha l'approvazione. Ti serve la tua copia del gioco, ottenuta legalmente.
