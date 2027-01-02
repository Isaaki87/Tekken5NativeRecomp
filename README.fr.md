<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp : un programme de console traverse le moteur et devient une application native moderne" width="100%"></p>

<div align="center">

### Recompilé. Optimisé. Préservé.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, préversion 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (expérimentale)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Preview 1 (expérimentale)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Licence Apache 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Télécharger la version 1.0.1 (préversion) pour Windows x64" width="420"></a>

**[Télécharger la version 1.0.1](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [Comment l'installer](#installation-et-réglages) · [Notes de version](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**La version 1.0.1 pour Windows x64 est une préversion** : elle fonctionne dans nos tests, mais elle n'a pas encore été essayée sur un Windows fraîchement installé ni entre deux PC séparés. La dernière version marquée comme stable est la [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), sans jeu en ligne ni NTSC-U. Les préversions expérimentales [Linux](#linux-preview-1-expérimentale) et [Android](#android-arm64-preview-1-expérimentale) n'ont pas de téléchargement pour le moment.

</div>

Tekken 5 Native Recomp transforme le programme de Tekken 5 pour PlayStation 2 en application Windows native. **Deux éditions, des triches intégrées, le jeu en ligne et un launcher pour tout**, sur un moteur conçu pour ce travail.

Ce n'est ni un émulateur ni un remake : votre PC traduit le programme même du jeu, une seule fois et avant de jouer, en code que votre processeur exécute directement.

> [!IMPORTANT]
> **Il vous faut votre propre copie du jeu.** Le paquet contient le launcher, le moteur et les outils pour préparer le jeu. Il ne contient ni programme du jeu, ni image disque, modèles, textures, sons, films, décors ou BIOS : tout cela vient de votre propre image disque.

*Un projet indépendant réalisé par des fans. Il n'est ni affilié à Bandai Namco Entertainment ou à Sony Interactive Entertainment, ni approuvé ou pris en charge par elles.*

## Sommaire

- **Ce qu'il propose :** [Dual Edition](#dual-edition--deux-versions-une-expérience) · [IronCheats](#ironcheats--jouez-à-votre-façon) · [IronNet](#ironnet--une-nouvelle-dimension-multijoueur) · [Comment jouer en ligne](#comment-jouer-en-ligne) · [Integrated Launcher](#integrated-launcher--tout-au-même-endroit) · [Contenu d'origine](#contenu-dorigine-préservé) · [Nouveautés](#nouveautés-de-la-101)
- **Installer et jouer :** [Plateformes et configuration](#plateformes-et-configuration-requise) · [Linux Preview](#linux-preview-1-expérimentale) · [Android Preview](#android-arm64-preview-1-expérimentale) · [Installation](#installation-et-réglages) · [Mise à jour](#mise-à-jour-depuis-les-versions-précédentes) · [Image et commandes](#réglages-de-limage-et-commandes) · [Problèmes courants](#résolution-des-problèmes-courants) · [Limites connues](#limites-connues)
- **Comment c'est fait :** [Ingénierie](#sous-le-capot) · [Performances](#performances-et-compatibilité) · [Compiler](#compiler-depuis-les-sources) · [Licences et mentions légales](#licences-crédits-et-mentions-légales)

## Dual Edition : deux versions, une expérience

<p align="center"><img src="docs/assets/readme/dual-edition.svg" alt="Deux disques, PAL et NTSC-U, suivent chacun leur route et se rejoignent sur une même plateforme Native Recomp" width="100%"></p>

L'édition européenne et l'édition américaine du jeu, **toutes deux dans un seul téléchargement**. Rien d'autre à choisir ni à récupérer : donnez votre disque au launcher, il sait lequel c'est.

| | PAL (Europe) | NTSC-U (Amérique) |
|---|---|---|
| Disque | SCES-53202 | SLUS-21059 |
| Programme natif | Créé par votre PC | Créé par votre PC |
| Modes vidéo | Progressif 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressif 60 Hz, NTSC 60 Hz |
| Vos sauvegardes et réglages | `user` | `user/ntsc-u` |

- **Un programme natif pour chaque édition**, et non un seul retouché pour ressembler à l'autre.
- **Réglages et cartes mémoire séparés.** Vous pouvez utiliser les deux éditions dans la même installation, et aucune ne touche aux sauvegardes de l'autre.
- **Image progressive par défaut** dans les deux. Les modes d'origine restent dans les paramètres.

Les [images disque exactes](#plateformes-et-configuration-requise) sont indiquées plus bas. Les autres régions et versions sont refusées, et le launcher explique pourquoi.

## IronCheats : jouez à votre façon

<p align="center"><img src="docs/assets/readme/ironcheats.svg" alt="Un panneau de commande relié à un bouclier qui protège une carte mémoire" width="100%"></p>

Des triches conçues pour ce jeu et intégrées au produit, sans outil externe. Elles sont dans le launcher et dans le menu que F1 ouvre pendant la partie.

- **Vie infinie**, pour le joueur 1, le joueur 2 ou les deux.
- **Multiplicateur de dégâts** pour chaque joueur, d'un dixième à dix fois.
- **KO en un coup** pour chaque joueur.
- **Temps infini** : le chronomètre du round s'arrête, et la vitesse du jeu ne change pas.
- **Tous les personnages**, Devil Jin compris, tant que la triche est active. Depuis le menu F1, vous pouvez aussi garder définitivement l'argent et les personnages cachés dans votre sauvegarde, mais pas Devil Jin : il faut encore l'obtenir dans le jeu.

**Vos sauvegardes sont protégées.** Dès qu'une triche agit, ce que le jeu enregistre pendant cette session n'atteint pas votre carte mémoire, et l'écran le signale. Fermez le jeu : votre carte est restée telle quelle. Pour garder de l'argent ou des personnages, choisissez le changement permanent : il n'est permis que dans une session sans triches de combat, et il fait d'abord une copie vérifiée de votre carte. Vous pouvez revenir à n'importe quelle copie.

Tout est désactivé tant que vous ne l'activez pas. Les triches n'agissent que dans Tekken 5, pas dans Arcade History ni dans Devil Within, et jamais en ligne.

## IronNet : une nouvelle dimension multijoueur

<p align="center"><img src="docs/assets/readme/ironnet.svg" alt="Deux ordinateurs échangent les boutons des joueurs et gardent la même heure" width="100%"></p>

Affrontez une autre personne, chacun sur son PC. **Aucun compte n'est nécessaire.**

### Comment jouer en ligne

**Avant de commencer, il vous faut à tous les deux :**

- La version Windows **1.0.1, tous les deux**. Deux versions différentes ne peuvent pas jouer ensemble, et les préversions Linux et Android n'ont pas de jeu en ligne.
- La **même édition** du jeu : tous les deux PAL ou tous les deux NTSC-U.
- Le jeu qui fonctionne déjà chez vous : si vous pouvez appuyer sur Jouer et combattre, vous êtes prêt.

**Dans la même maison ou sur le même réseau**

1. Ouvrez tous les deux le launcher et allez dans **Online**.
2. La première fois, il explique ce que verra l'autre joueur. Choisissez **Chercher seulement**. Si Windows demande une autorisation, acceptez-la pour les réseaux privés seulement.
3. Appuyez tous les deux sur **Partie rapide**. Le combat commence tout seul.

**Chacun chez soi**

1. Il faut un *service de rencontre* : l'endroit sur Internet où les deux PC se retrouvent. Le projet n'en a pas de public à ce jour ; une communauté de joueurs peut vous donner sa ligne de texte.
2. Ouvrez tous les deux **Online**, **Plus d'options**, **Service de rencontre**, et collez la même ligne.
3. Appuyez sur **Partie rapide** pour jouer contre n'importe qui, ou suivez les étapes ci-dessous pour jouer contre un ami.

**Pour inviter un ami**

1. Appuyez sur **Créer un salon**.
2. Appuyez sur **Copier** à côté de **Lien d'invitation** et envoyez-le à votre ami dans un message privé.
3. Votre ami va dans **Online**, **Rejoindre avec une invitation**, et le colle. Si le combat ne commence pas tout seul, appuyez sur **Commencer le match**.

**Pendant la partie**

- Choisissez votre personnage comme d'habitude. En ligne, ils sont tous ouverts, même ceux que vous n'avez pas débloqués.
- Personne ne peut mettre en pause au milieu d'un combat. Pour la revanche, continuez simplement en mode Duel.
- Pour quitter, appuyez deux fois sur Échap, ou maintenez Select et Start sur la manette.
- Votre sauvegarde n'est pas touchée et les triches sont désactivées.

> [!WARNING]
> **Le jeu en ligne est encore en test.** Nous ne l'avons essayé qu'avec deux copies du jeu sur un seul PC, pas entre deux maisons. Il peut échouer ou ne pas se connecter.
>
> **Jouez avec des personnes de confiance.** Les deux PC se connectent en général directement : votre adversaire peut donc voir votre adresse IP. Avec un service de rencontre, vous pouvez l'éviter dans Online, Plus d'options, **Masquer mon adresse IP**.

Vous voulez héberger un service de rencontre pour votre communauté ? [Voici comment faire](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

### Quel mode choisir

**Dans le doute, ne changez rien :** le launcher utilise déjà le mode recommandé. Les autres sont dans Online, Plus d'options, et vous devez choisir le même tous les deux.

<p align="center"><img src="docs/assets/readme/ironnet-sync.svg" alt="Delay (Retard) attend chaque bouton ; Rollback revient en arrière et répète deux images quand l'un d'eux arrive tard ; Adaptive (Adaptatif) ne change de méthode qu'entre deux combats" width="100%"></p>

- **Retard, ou Delay (recommandé).** L'image la plus stable. Il s'adapte tout seul à votre connexion.
- **Rollback (expérimental).** Les boutons répondent plus vite, mais l'image peut saccader.
- **Adaptatif, ou Adaptive (expérimental).** Commence avec Retard et peut passer à Rollback entre deux combats, jamais pendant.

## Integrated Launcher : tout au même endroit

<p align="center"><img src="docs/assets/readme/integrated-launcher.svg" alt="Un bouton central pour jouer, relié au disque, à l'image, au benchmark, à la protection, au réseau, à la carte mémoire, aux mises à jour et aux réglages" width="100%"></p>

Aucune connaissance technique n'est nécessaire pour jouer. Le launcher et le jeu ne font qu'un programme et une fenêtre ; il parle **cinq langues** et s'utilise à la **manette, au clavier ou à la souris**.

- **Votre disque** : vous le choisissez une fois ; le launcher reconnaît l'édition et prépare le jeu à partir de lui.
- **Votre image** : mode vidéo, format, mise à l'échelle, résolution interne et résolution de sortie, chacun séparément.
- **IronAdvisor** : la page *Benchmark* mesure votre PC et conseille des réglages.
- **IronCheats et IronNet** : chacun a sa page.
- **Vos sauvegardes** : elles restent dans votre dossier `user`, et chaque triche permanente fait d'abord une copie de la carte mémoire.
- **Mises à jour** : le launcher demande avant de les installer, et *Restaurer la version* revient à celle que vous aviez.
- **En cas de problème** : si une nouvelle version ne démarre pas, la précédente revient toute seule.

Les **choix automatiques** conviennent à presque tout le monde : vous pouvez jouer sans toucher à un seul réglage.

## Contenu d'origine, préservé

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Cinq capsules de verre conservent les jeux du disque : 1, 2, 3, 5 et DW" width="100%"></p>

Tout vient du même disque et fonctionne en natif : **Tekken 5**, **Devil Within** et **Arcade History**, avec les versions arcade de **Tekken 1, Tekken 2 et Tekken 3**.

Le but est de conserver l'expérience d'origine, pas de la remplacer par notre propre version des règles. Les personnages, les temps, les décisions de l'ordinateur et la musique sont l'œuvre du programme d'origine.

Ces modes ont été ouverts et joués dans nos tests, mais tous les parcours n'ont pas été terminés du début à la fin dans chaque édition. **StarBlade** n'est pas disponible : si vous le choisissez, le jeu le signale et Tekken 5 redémarre.

## Nouveautés de la 1.0.1

- **Votre PC crée le jeu** à partir de votre propre disque. Le téléchargement ne contient plus aucun programme du jeu, et il n'y a rien d'autre à installer.
- **Une seule fenêtre** : le launcher et le jeu ne font plus qu'un programme.
- **Nouveau launcher**, conçu pour servir aussi à la manette.
- **Nouvelle triche : tous les personnages**, Devil Jin compris.
- **Les mises à jour demandent d'abord**, et rien ne s'installe sans votre accord.
- **La version précédente revient toute seule** si la nouvelle ne démarre pas.
- **Pas encore là** : la page des copies de la carte mémoire, le rapport de diagnostic et RecompLauncher.

Les notes de cette version sont sur sa [page de téléchargement](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1).

## Plateformes et configuration requise

**Windows x64** est la plateforme principale. Il existe aussi une première [Linux Preview](#linux-preview-1-expérimentale) et une première [Android Preview](#android-arm64-preview-1-expérimentale), toutes deux expérimentales et sans téléchargement pour le moment.

| | |
|---|---|
| Système | Windows 10 (version 1903 ou ultérieure) ou Windows 11, 64 bits |
| Processeur | 64 bits avec SSE2 ; 4 cœurs ou plus conseillés. SSE4.1 et AVX2 sont utilisés s'ils sont présents |
| Carte graphique | Vulkan 1.2, DirectX 12 ou DirectX 11 (niveau 11_0), avec un pilote à jour |
| Mémoire | 8 Go conseillés ; le jeu a utilisé entre 440 et 830 Mo dans nos tests |
| Disque | Environ 380 Mo pour le programme et 700 Mo libres pour préparer chaque édition, plus votre image disque (de 4,1 à 4,5 Go) |
| Internet | Seulement pour télécharger le jeu, le mettre à jour et jouer par Internet |

Il n'y a rien d'autre à installer, et les droits d'administrateur ne sont pas nécessaires. Cette configuration découle de ce que le programme utilise : la vitesse sur des PC modestes n'a pas été mesurée.

Votre image disque doit être complète et non modifiée. Voici le SHA-256 de chaque édition :

| Édition | SHA-256 de l'image |
|---|---|
| PAL, SCES-53202 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| NTSC-U, SLUS-21059 | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |

### Linux Preview 1 (expérimentale)

> [!WARNING]
> **Préversion expérimentale, non certifiée.** Elle a été compilée sous Windows (WSL2) et **n'a encore été lancée ni sur un vrai PC Linux ni sur un Steam Deck**. Elle ne remplace pas la version Windows, qui est le téléchargement principal.

**Cette préversion n'a pas de téléchargement pour le moment.** Elle se compose de `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (recommandé) ou `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, chacun avec son `.sha256`. Ce sont des programmes Linux natifs : ni Wine ni Proton.

| | |
|---|---|
| Système | Linux x86-64 avec glibc 2.38 ou plus récent : SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Carte graphique | Vulkan 1.2 avec son pilote (Mesa RADV ou ANV, NVIDIA). Il n'y a pas de DirectX sous Linux |
| Bibliothèques | X11 ou Wayland, PipeWire, PulseAudio ou ALSA. `libvulkan.so.1` et `libcrypto.so.3` (OpenSSL 3) viennent du système ; l'AppImage contient les deux seulement en secours. FUSE est facultatif : l'AppImage fonctionne aussi extrait (`--appimage-extract`, ou `APPIMAGE_EXTRACT_AND_RUN=1`) |

1. AppImage : rendez-le exécutable (`chmod +x`) et placez votre propre image disque à côté. tar.gz : extrayez-le, par exemple dans `~/Games`, et copiez votre propre image disque dans son dossier `ISO`.
2. Lancez l'AppImage, ou `./tekken5.sh`. Il reconnaît l'édition du disque et démarre en plein écran à la résolution de l'écran (1280 x 800 sur Steam Deck). Sans disque, le menu du jeu s'ouvre sur la liste des fichiers.
3. Sur Steam Deck : en mode Bureau, Steam, *Ajouter un jeu non-Steam*, l'AppImage (ou `tekken5.sh`). Ne choisissez pas Proton. Le `STEAM_DECK.md` du paquet donne les détails.

**Absent de cette préversion :** le launcher graphique (le menu du jeu le remplace, à la manette), le salon en ligne, IronNet Rollback, les mises à jour automatiques et le Benchmark. Elle est compilée sans PGO et sa vitesse n'a pas été mesurée.

**Journaux de diagnostic et tests de la communauté :** lancez l'AppImage avec `--diagnostics`, ou `./tekken5.sh --diagnostics` dans le dossier du jeu. Il écrit `registros/launcher.log` dans le dossier de données (`~/.local/share/Tekken5NativeRecomp` avec l'AppImage, `user` à côté de `tekken5.sh`) et indique le journal du jeu lui-même, `pal/registros/sistema.log` ou `ntsc-u/registros/sistema.log`. Ouvrez une [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) avec votre distribution ou version de SteamOS, votre carte graphique, le format utilisé, ce qui a marché (démarrage, image, son, manette, combats, sauvegarde et chargement, sortie) et ces deux fichiers. Les retours depuis un **Steam Deck** sont les plus attendus.

### Android ARM64 Preview 1 (expérimentale)

> [!WARNING]
> **Version préliminaire expérimentale, non certifiée. Elle n'a encore été lancée sur aucun appareil Android.** Elle a été compilée sous Windows (WSL2) et vérifiée seulement de façon statique : architecture, alignement, manifeste, signature et intégrité de l'archive. Elle ne remplace pas la version Windows, qui est le téléchargement principal.

**Cette préversion n'a pas de téléchargement pour le moment.** Elle se compose de `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` et son `.sha256`. C'est une seule application pour les deux éditions, PAL et NTSC-U, avec le jeu traduit en code ARM64 natif : sans émulateur PS2, sans Wine et sans traduction x86.

| | |
|---|---|
| Système | Android 10 (API 29) ou plus récent, ARM 64 bits (arm64-v8a) |
| Graphismes | **Vulkan 1.2** avec sémaphores de timeline et mélange à double source. Les appareils dont le pilote n'offre que Vulkan 1.1 (par exemple certains anciens Adreno 6xx) ne peuvent pas encore la lancer ; le lanceur prévient si Vulkan 1.2 manque |
| Autorisations | Vibration uniquement (commandes tactiles). Pas d'Internet, pas d'autorisation de stockage, pas de compte, pas de publicité, pas de télémétrie |

1. Copiez l'APK sur l'appareil et ouvrez-le ; autorisez *l'installation d'applications inconnues* pour votre gestionnaire de fichiers quand Android le demande.
2. Dans le lanceur, **Choisir le disque**, puis l'image de votre propre disque avec le sélecteur de fichiers d'Android. Elle peut être dans la mémoire interne, sur une **carte microSD** ou sur une clé USB ; elle est lue sur place, jamais copiée. L'édition est reconnue toute seule, et chaque édition garde son disque, ses réglages et sa carte mémoire.
3. **Jouer**. *Image, son, manettes et astuces* ouvre le menu du jeu lui-même (image IronGS, audio, attribution des boutons, IronCheats).

- **Manettes :** USB, Bluetooth et intégrées (Xbox, DualShock 4, DualSense, consoles Android) via SDL3, avec reconnexion et deux joueurs. Avec une manette, inutile de toucher l'écran. Menu du jeu : bouton Menu/Guide, Retour, L3 + R3, ou Select + Start pendant une seconde.
- **Commandes tactiles (facultatives) :** *Automatique* (par défaut : visibles seulement sans manette), *Activées* ou *Désactivées*. Croix ou stick analogique, quatre boutons, L1/R1, L2/R2, Select, Start et Menu ; opacité, taille et position modifiables et restaurables. Elles sont dessinées à part de l'image du jeu et ne coûtent rien une fois masquées.
- **Absent de cette version préliminaire :** IronNet (il faut OpenSSL pour Android ; hors ligne uniquement), une voie Vulkan 1.1, des chemins NEON écrits à la main (le chemin portable exact est utilisé ; les variantes x86 SSE4.1 et AVX2 n'existent pas sur ARM) et le PGO. Les instructions EFU de la VU utilisent la bibliothèque mathématique d'Android : leurs résultats peuvent différer de ceux de Windows sur le dernier bit.

**Testez-la et envoyez des diagnostics, s'il vous plaît.** Dans le lanceur, **Exporter le diagnostic** enregistre un zip où vous voulez (appareil, versions d'Android et de Vulkan, réglages, manettes vues, journaux du jeu et rapport de plantage éventuel ; jamais les cartes mémoire, le disque ni de données personnelles). Ouvrez une [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) avec le modèle de votre appareil, la version d'Android, l'édition, ce qui a marché (démarrage, image, son, manette, tactile, combats, sauvegarde et chargement) et ce zip.

**Code source :** la branche [`android-preview.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-preview.1) (la v1.0.0 plus les portages Linux et Android ; comment la compiler dans [docs/ANDROID.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/android-preview.1/docs/ANDROID.md)). L'APK est signé avec la clé propre du projet, gardée privée ; les prochaines versions Android seront signées avec la même clé et s'installeront par-dessus celle-ci.

## Installation et réglages

1. Téléchargez `Tekken5NativeRecomp-v1.0.1-Windows-x64.zip` depuis [sa page GitHub](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1). Vous pouvez le vérifier avec `SHA256SUMS.txt`.
2. Extrayez le zip entier dans un dossier où vous pouvez écrire, par exemple `C:\Jeux\Tekken5NativeRecomp`. N'utilisez pas `Program Files`.
3. Ouvrez `Tekken5NativeRecomp.exe`.
4. Appuyez sur **Choisir le disque**, prenez votre image disque, puis appuyez sur **Préparer le jeu**. Votre PC traduit et compile le jeu ; sur notre PC de test, cela a pris de 3 à 6 minutes. Cela se fait une seule fois par édition.
5. Appuyez sur **Jouer**. Si vous voulez, **Benchmark** mesure votre PC et conseille des réglages.

La carte mémoire, les réglages, les captures et les journaux sont dans le dossier `user`, à côté du launcher. Rien n'est écrit hors du dossier du jeu, sauf les liens d'invitation si vous les activez.

Windows peut afficher un avertissement, car le programme n'est pas signé avec un certificat commercial. Téléchargez-le uniquement depuis cette page et comparez son SHA-256.

[RecompLauncher](https://recomplauncher.com) ne peut pas encore installer ni lancer cette version.

## Mise à jour depuis les versions précédentes

<p align="center"><img src="docs/assets/readme/updates.svg" alt="Un paquet de mise à jour, une carte mémoire derrière un bouclier et un chemin de retour vers la version précédente" width="100%"></p>

- **Depuis n'importe quelle version précédente :** votre launcher ne vous proposera pas celle-ci. Téléchargez le zip et **extrayez-le par-dessus le dossier que vous avez**. Votre dossier `user`, avec vos sauvegardes et réglages, est conservé. Nous l'avons testé par-dessus la 1.0.0 ; si vous venez d'une version plus ancienne, copiez d'abord votre dossier `user`.
- **Ensuite,** ouvrez `Tekken5NativeRecomp.exe`. L'ancien `Tekken5Launcher.exe` reste dans le dossier, mais il ne lance plus le jeu.
- **Prochaines préversions :** pour qu'il vous les propose, choisissez *Aussi celles de test* dans Mises à jour, *Versions à recevoir*.

**Chaque mise à jour est signée.** Le launcher vérifie la signature et chaque fichier avant de l'utiliser, et rien ne change avant la fin : en cas d'échec, votre version reste telle quelle.

Si une nouvelle version en a besoin, le launcher prépare de nouveau le jeu à partir de votre disque. Pour plus de tranquillité, copiez votre dossier `user` avant la mise à jour.

## Réglages de l'image et commandes

- **Résolution interne** : la finesse avec laquelle le jeu est dessiné, de x1 (celle de la PlayStation 2) à x8. C'est ce qui demande le plus à la carte graphique.
- **Résolution de sortie** : la taille de l'écran ou de la fenêtre. Elle est indépendante de la résolution interne.
- **Mise à l'échelle** : Bilinéaire est la plus légère ; FSR 1 et Lanczos donnent des contours plus nets.
- **Format d'image** : 4:3, comme l'original ; 16:9, avec la vue large du jeu lui-même ; ou remplir l'écran.
- **Mode vidéo** : le progressif 60 Hz est conseillé. Le mode PAL 50 Hz tourne à la vitesse originale de ce mode, comme sur la console.

Si le jeu est lent, baissez d'abord la résolution interne, puis utilisez Bilinéaire. Burning Temple et Moonlit Wilderness sont les décors les plus lourds. La technologie graphique et la synchronisation de l'image sont dans Configuration, **Image et écran**, et le retard du son dans Son et manette ; le choix automatique convient à presque tout le monde.

| Touche ou bouton | Action |
|---|---|
| W A S D, U I O, J K L, Entrée | Directions, boutons et START. Tout peut être changé |
| F1, ou L3 + R3 sur la manette | Menu de réglages du jeu |
| F11 ou Alt + Entrée | Fenêtre ou plein écran |
| F12 | Capture d'écran, dans `user/capturas` |
| START + SELECT, dans Arcade History | Retour à Tekken 5 |

Les manettes sont reconnues dès qu'on les branche, avec les vibrations et pour deux joueurs.

## Résolution des problèmes courants

- **Le launcher n'accepte pas votre disque.** L'image vient d'une autre région ou est incomplète. Refaites-la à partir de votre propre disque et comparez son SHA-256 avec le tableau ci-dessus.
- **Le jeu ne s'ouvre pas.** Mettez à jour le pilote de la carte graphique. Si cela continue, choisissez DirectX 11 dans Configuration, Image et écran, Technologie graphique.
- **« Un autre programme utilise la mémoire nécessaire au jeu ».** Fermez les superpositions à l'écran, les enregistreurs et les outils semblables, puis réessayez.
- **« Un fichier est endommagé ou a été modifié ».** Extrayez de nouveau le zip de cette version dans son dossier. Un antivirus a pu supprimer un fichier.
- **Le jeu est lent ou saccade.** Baissez la résolution interne, utilisez Bilinéaire, fermez les autres programmes et relancez Benchmark.
- **Le son se coupe.** Augmentez un peu le retard du son dans Configuration, Son et manette.
- **L'image ne passe pas en 16:9.** Redémarrez le jeu et vérifiez le format dans les OPTIONS VIDÉO du jeu lui-même.
- **Personne n'apparaît en ligne.** Vérifiez que vous avez tous les deux la même version, la même édition et la page Online ouverte. Chacun chez soi, il vous faut le même service de rencontre. Autorisez le jeu dans le pare-feu de Windows, pour les réseaux privés seulement.
- **La carte mémoire.** Le jeu garde sa propre copie de secours. Pendant le jeu, F1, IronCheats, *Restaurer une copie* revient à une copie faite avant une triche permanente.

Pour signaler un problème, ouvrez un [ticket](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) et dites ce que vous faisiez, avec quelle édition et quelle carte graphique. Les journaux sont dans `user/registros` ; lisez-les avant de les partager, car ils peuvent montrer les noms de vos dossiers.

## Limites connues

- Testé sur un PC de bureau sous Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER) ; les versions précédentes, aussi sur une ROG Ally X. Non certifié sous Windows 10, sur un Windows fraîchement installé, avec une carte Intel ou avec d'autres cartes AMD.
- Jeu en ligne : non testé entre des PC séparés ni sur l'Internet réel, et il n'y a pas de serveur public. Rollback et Adaptatif sont expérimentaux.
- Le changement permanent qui ouvre les personnages cachés n'ouvre pas Devil Jin ; la triche *Tous les personnages*, si, tant qu'elle est active.
- Arcade History et Devil Within : tous les parcours n'ont pas été terminés dans chaque édition. StarBlade n'est pas disponible.
- Il n'y a pas de mode progressif 50 Hz : le jeu original n'en a pas.
- Changer le format d'image demande de redémarrer le jeu.
- La version 1.0.1 n'existe que pour Windows, et c'est une préversion. Linux Preview 1 n'a pas encore été lancée sur du vrai matériel. Android ARM64 Preview 1 n'a encore été lancée sur aucun appareil Android.

## Sous le capot

À partir d'ici, cette page s'adresse à qui veut savoir comment cela fonctionne.

### Native Recomp Engine

<p align="center"><img src="docs/assets/readme/native-recomp-engine.svg" alt="Schéma : EE, VU0 et VU1 passent par le code recompilé ; les services du système par le HLE ; l'interpréteur est le secours ; tout se rejoint dans un seul moteur" width="100%"></p>

Plusieurs façons de faire fonctionner la même console, qui coopèrent dans un seul moteur :

- **La recompilation exacte** est la voie principale. Le programme du processeur central, l'Emotion Engine (EE), est traduit à l'avance, avec les programmes connus de ses deux unités vectorielles : les quatre de VU0 et presque tous ceux de VU1.
- **Le HLE sélectif** (émulation de haut niveau : faire ce que fait une fonction au lieu de l'exécuter) est réservé aux services système de la console. Il ne sert que là où le comportement est compris et vérifié. **Dans la 1.0.1, rien de la logique du jeu n'est remplacé de cette façon.**
- **L'interpréteur de secours** exécute ce qui n'a pas de version native : le processeur d'entrées-sorties de la console et tout programme vectoriel absent de l'inventaire. C'est le cas de deux programmes rares de VU1 en PAL. Le résultat est le même, à un coût plus élevé.

Chaque changement du moteur est comparé à la version exacte : image, son et état de la console, image par image dans les scènes testées.

### IronGS

<p align="center"><img src="docs/assets/readme/irongs.svg" alt="Un noyau graphique à trois branches : DirectX 11, DirectX 12 et Vulkan" width="100%"></p>

IronGS reproduit le Graphics Synthesizer, la puce graphique de la PlayStation 2. C'est **un seul noyau partagé avec trois sorties**, pas trois moteurs différents : DirectX 11, DirectX 12 et Vulkan ont donné la même image dans nos comparaisons.

- Résolution interne de x1 à x8, avec des paliers fractionnaires (x1,25, x1,5 et x1,75), et résolution de sortie à part.
- Sortie progressive, sans l'effet de peigne de la vidéo entrelacée.
- Transferts vers la carte graphique organisés pour ne pas avoir à l'attendre, et mémoire des textures limitée.
- Le choix automatique prend la première technologie que votre carte prend en charge.

### Mise à l'échelle de l'image

<p align="center"><img src="docs/assets/readme/image-scaling.svg" alt="Le même emblème dessiné avec peu de pixels, avec plus de pixels et avec des bords nets" width="100%"></p>

| | Ce que cela fait |
|---|---|
| Résolution interne | La taille à laquelle le jeu est réellement dessiné. Plus de résolution, c'est plus de vrai détail, et plus de travail |
| Paliers entiers, de x1 à x8 | Chaque pixel d'origine devient un nombre entier de pixels |
| Paliers fractionnaires, de x1,25 à x1,75 | Des étapes intermédiaires, pour les cartes qui ne tiennent pas x2 |
| Résolution de sortie | La taille de votre fenêtre ou de votre écran |
| Filtre de mise à l'échelle | Passe de l'une à l'autre : Bilinéaire, FSR 1 (reconstruit les bords) ou Lanczos |
| Netteté et FXAA | Facultatifs : l'une fait ressortir le détail, avec FSR 1 ou Lanczos ; l'autre adoucit les bords crénelés |

**IronScaler**, notre propre filtre de reconstruction, est une expérience de laboratoire. Il n'a pas atteint ses objectifs de qualité et **ne fait pas partie de la 1.0.1**.

### Multi-SIMD

<p align="center"><img src="docs/assets/readme/multi-simd.svg" alt="Un processeur avec trois façons d'exécuter : SSE2, SSE4.1 et AVX2, qui traite deux fois plus de données à la fois" width="100%"></p>

Les instructions vectorielles font plusieurs calculs à la fois. Le moteur est compilé pour **SSE2, SSE4.1 et AVX2** et prend au démarrage la meilleure que votre processeur et Windows acceptent ; le jeu, lui, est compilé sur votre PC uniquement pour celle-là. Les anciens processeurs peuvent l'exécuter et les modernes profitent de ce qu'ils ont. Les trois donnent le même résultat ; la vitesse sur les anciens processeurs n'a pas été mesurée.

### PGO : optimisation guidée par profil

<p align="center"><img src="docs/assets/readme/pgo.svg" alt="De tous les chemins du programme, le plus utilisé est éclairé et va tout droit" width="100%"></p>

On joue avec une compilation spéciale qui compte les chemins pris par le programme. Le compilateur se sert ensuite de ce profil pour rapprocher le code qui s'exécute ensemble, favoriser les chemins fréquents et éviter des sauts inutiles. Ce qui est calculé ne change pas. Le gain figure dans les [mesures](#performances-et-compatibilité), et la méthode dans [docs/PGO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/PGO.md).

### IronAdvisor

<p align="center"><img src="docs/assets/readme/ironadvisor.svg" alt="Une jauge mesure le PC et désigne l'une des trois options" width="100%"></p>

Il est derrière la page **Benchmark**. Il rejoue les mêmes secondes d'un combat avec chaque technologie graphique, mesure votre PC et conseille technologie, résolution et mise à l'échelle. Il lui faut de 30 à 90 secondes et il ne change rien sans votre accord. C'est un bon point de départ, pas une promesse : un décor plus lourd peut demander plus que ce qui a été mesuré.

### Son et synchronisation

<p align="center"><img src="docs/assets/readme/audio-sync.svg" alt="Deux horloges qui concordent, avec une onde sonore stable entre elles" width="100%"></p>

La console et votre PC ont des horloges différentes. Le moteur maintient le jeu à la fréquence d'origine de chaque mode et fait suivre le son : la vitesse de lecture est ajustée d'un demi pour cent au plus, et celle du jeu jamais. L'image peut attendre l'écran ou non, selon votre choix, et une courte file absorbe les pauses de la carte graphique. Cela réduit le risque de coupures et de mouvement irrégulier ; aucun système ne peut les exclure sur tous les PC.

## Performances et compatibilité

<p align="center"><img src="docs/assets/readme/performance.svg" alt="Travail du fil principal par image : 5,30, 5,53 et 3,86 millisecondes, sur les 16,67 disponibles à 60 Hz" width="100%"></p>

Le code natif, un moteur de rendu plus léger et une mémoire limitée laissent de la marge sur notre PC de test. Le graphique montre le travail du fil principal pour une image typique (médiane), en millisecondes, face au temps disponible à 60 Hz. Moins, c'est mieux.

| Version 1.0.0, à vitesse normale et avec le son | Graphismes et processeur | Travail par image | Images en retard |
|---|---|---|---|
| PAL, Survie | DirectX 12, AVX2 | 5,30 ms | 0 sur 600 |
| PAL, Contre-la-montre | DirectX 11, SSE2 | 5,53 ms | 0 sur 600 |
| NTSC-U, Tekken 1 | Vulkan, AVX2 | 3,86 ms | 0 sur 549 |

Ce que le PGO a apporté à lui seul lors de son ajout (version 1.0.0-dev.2, Vulkan choisi automatiquement, AVX2, à 60 Hz) :

| Scène | Sans PGO | Avec PGO |
|---|---|---|
| PAL, Survie | 6,45 ms | 5,62 ms |
| NTSC-U, un combat | 6,31 ms | 5,41 ms |

**Conditions :** Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER, Windows 11, résolution interne x1, progressif 60 Hz, en fenêtre, sur des scènes d'une dizaine de secondes. Les fils qui préparent et dessinent l'image travaillent à part et ne sont pas dans ces chiffres.

Ces chiffres ne décrivent que ce PC. Ils ne disent pas comment le jeu fonctionne sur des consoles portables, d'anciens PC ou d'autres cartes graphiques, et nous n'affirmons pas qu'il fonctionne sur tous. Si le vôtre est moins puissant, la résolution interne est la première chose à baisser, et **Benchmark** le fait pour vous.

## Compiler depuis les sources

Le dépôt ne contient pas de code du jeu. Le code publié ici est celui de la 1.0.0 ; celui de la 1.0.1 n'est pas encore publié. Le guide de développement se trouve dans [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (en espagnol), et IronNet, la bibliothèque du jeu en ligne, a [le sien](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en anglais).

## Licences, crédits et mentions légales

Le code propre au projet est sous licence Apache 2.0 ([LICENSE](LICENSE)). Il s'appuie sur ps2-web-recomp (MIT), IronGS Core (Apache-2.0 et MIT) et SDL3 (Zlib), et inclut le DirectX Shader Compiler et le runtime Visual C++ de Microsoft, et le compilateur de LLVM pour préparer le jeu. Le `NOTICE` du téléchargement énumère tous les composants, et leurs licences sont dans le dossier `licenses` de la version. Les illustrations de cette page ont été dessinées pour le projet et ne contiennent rien du jeu.

Le programme traduit que crée votre PC dérive du programme original du jeu. Il n'est couvert ni par la licence de ce projet ni par aucune licence libre : gardez-le pour vous.

Le launcher affiche le logo de Tekken 5 pour indiquer de quel jeu il s'agit. Ce logo appartient à Bandai Namco Entertainment, qui n'a ni autorisé ni approuvé son utilisation ici, et aucune licence de ce projet ne le couvre.

Tekken est une marque et une œuvre protégée de Bandai Namco Entertainment. PlayStation est une marque de Sony Interactive Entertainment. Ce projet n'est affilié à aucune des deux et n'est pas approuvé par elles. Il vous faut votre propre copie du jeu, obtenue légalement.
