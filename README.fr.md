<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp : un programme de console traverse le moteur et devient une application native moderne" width="100%"></p>

<div align="center">

### Recompilé. Optimisé. Préservé.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, préversion 1.0.1" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (expérimentale)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Bêta 1 (expérimentale)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Licence Apache 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1"><img src="docs/assets/readme/download.svg" alt="Télécharger la version 1.0.1 (préversion) pour Windows x64" width="420"></a>

**[Télécharger la version 1.0.1](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)** · [Comment l'installer](#installation-et-réglages) · [Notes de version](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1)

**La version 1.0.1 pour Windows x64 est une préversion** : elle fonctionne dans nos tests, mais elle n'a pas encore été essayée sur un Windows fraîchement installé ni entre deux PC séparés. La dernière version marquée comme stable est la [0.2.0](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v0.2.0), sans jeu en ligne ni NTSC-U. La préversion expérimentale [Linux](#linux-preview-1-expérimentale) n'a pas de téléchargement pour le moment ; [Android ARM64 Beta 1](#android-arm64-beta-1-expérimentale) est une bêta expérimentale.

</div>

Tekken 5 Native Recomp transforme le programme de Tekken 5 pour PlayStation 2 en application Windows native. **Deux éditions, des triches intégrées, le jeu en ligne et un launcher pour tout**, sur un moteur conçu pour ce travail.

Ce n'est ni un émulateur ni un remake : votre PC traduit le programme même du jeu, une seule fois et avant de jouer, en code que votre processeur exécute directement.

> [!IMPORTANT]
> **Il vous faut votre propre copie du jeu.** Le paquet contient le launcher, le moteur et les outils pour préparer le jeu. Il ne contient ni programme du jeu, ni image disque, modèles, textures, sons, films, décors ou BIOS : tout cela vient de votre propre image disque.

*Un projet indépendant réalisé par des fans. Il n'est ni affilié à Bandai Namco Entertainment ou à Sony Interactive Entertainment, ni approuvé ou pris en charge par elles.*

## Sommaire

- **Ce qu'il propose :** [Ce qu'est une recomp](#ce-quest-une-recomp) · [Captures d'écran](#captures-décran) · [Dual Edition](#dual-edition--deux-versions-une-expérience) · [IronCheats](#ironcheats--jouez-à-votre-façon) · [IronNet](#ironnet--une-nouvelle-dimension-multijoueur) · [Comment jouer en ligne](#comment-jouer-en-ligne) · [Integrated Launcher](#integrated-launcher--tout-au-même-endroit) · [Contenu d'origine](#contenu-dorigine-préservé) · [Nouveautés](#nouveautés-de-la-101)
- **Installer et jouer :** [Plateformes et configuration](#plateformes-et-configuration-requise) · [Linux Preview](#linux-preview-1-expérimentale) · [Android Beta](#android-arm64-beta-1-expérimentale) · [Installation](#installation-et-réglages) · [Mise à jour](#mise-à-jour-depuis-les-versions-précédentes) · [Image et commandes](#réglages-de-limage-et-commandes) · [Problèmes courants](#résolution-des-problèmes-courants) · [Limites connues](#limites-connues)
- **En savoir plus :** [Compiler](#compiler-depuis-les-sources) · [Licences et mentions légales](#licences-crédits-et-mentions-légales)

## Ce qu'est une recomp

Une recomp (pour « recompilation ») prend le programme original d'un jeu de console et en fait un programme pour votre PC.

- **C'est le jeu original** : les mêmes combattants, les mêmes timings et les mêmes modes. Rien n'a été refait.
- **Il est traduit une seule fois**, avant de jouer. Ensuite, il s'ouvre et se joue comme n'importe quel jeu Windows.
- **Elle ajoute ce qu'un PC peut offrir** : plus de résolution, l'écran large, les manettes actuelles, des triches et le jeu en ligne.
- **Tout vient de votre disque** : sans votre propre copie de Tekken 5, il n'y a pas de jeu.

## Captures d'écran

<p align="center"><img src="docs/assets/readme/shot-fight.jpg" alt="Asuka donne un coup de pied à Nina près d'une cascade, en écran large" width="100%"></p>

<p align="center"><img src="docs/assets/readme/shot-king.jpg" alt="King donne un coup de pied à Jin sur la glace, sous le regard des pingouins" width="49%"> <img src="docs/assets/readme/shot-xiaoyu.jpg" alt="Xiaoyu, en rose, lance un coup de pied à Steve devant un dragon de pierre" width="49%"></p>

*La version 1.0.1 sur notre PC de test : résolution interne x4 ; la première image, en 16:9.*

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

<p align="center"><img src="docs/assets/readme/shot-cheats.jpg" alt="La page Triches du launcher" width="49%"> <img src="docs/assets/readme/shot-fighters.jpg" alt="La sélection de personnage avec tous les combattants ouverts" width="49%"></p>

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

<p align="center"><img src="docs/assets/readme/shot-online.jpg" alt="La page Online du launcher, avec partie rapide et salons" width="70%"></p>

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

<p align="center"><img src="docs/assets/readme/shot-launcher.jpg" alt="Le menu principal du launcher, prêt à jouer" width="70%"></p>

Aucune connaissance technique n'est nécessaire pour jouer. Le launcher et le jeu ne font qu'un programme et une fenêtre ; il parle **cinq langues** et s'utilise à la **manette, au clavier ou à la souris**.

- **Votre disque** : vous le choisissez une fois ; le launcher reconnaît l'édition et prépare le jeu à partir de lui.
- **Votre image** : mode vidéo, format, mise à l'échelle, résolution interne et résolution de sortie, chacun séparément.
- **Benchmark** : il mesure votre PC et conseille des réglages.
- **IronCheats et IronNet** : chacun a sa page.
- **Vos sauvegardes** : elles restent dans votre dossier `user`, et chaque triche permanente fait d'abord une copie de la carte mémoire.
- **Mises à jour** : le launcher demande avant de les installer, et *Restaurer la version* revient à celle que vous aviez.
- **En cas de problème** : si une nouvelle version ne démarre pas, la précédente revient toute seule.

Les **choix automatiques** conviennent à presque tout le monde : vous pouvez jouer sans toucher à un seul réglage.

## Contenu d'origine, préservé

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Cinq capsules de verre conservent les jeux du disque : 1, 2, 3, 5 et DW" width="100%"></p>

<p align="center"><img src="docs/assets/readme/shot-tekken1.jpg" alt="Tekken 1 : Paul contre Kazuya" width="32%"> <img src="docs/assets/readme/shot-tekken2.jpg" alt="Tekken 2 : Law contre Anna" width="32%"> <img src="docs/assets/readme/shot-tekken3.jpg" alt="Tekken 3 : Paul contre Nina" width="32%"></p>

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

**Windows x64** est la plateforme principale. Il existe aussi une première [Linux Preview](#linux-preview-1-expérimentale), expérimentale et sans téléchargement pour le moment, et [Android ARM64 Beta 1](#android-arm64-beta-1-expérimentale), une bêta expérimentale.

| | |
|---|---|
| Système | Windows 10 (version 1903 ou ultérieure) ou Windows 11, 64 bits |
| Processeur | 64 bits ; 4 cœurs ou plus conseillés |
| Carte graphique | Vulkan 1.2, DirectX 12 ou DirectX 11, avec un pilote à jour |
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
> **Préversion expérimentale, non certifiée.** Elle **n'a encore été lancée ni sur un vrai PC Linux ni sur un Steam Deck**. Elle ne remplace pas la version Windows, qui est le téléchargement principal.

**Cette préversion n'a pas de téléchargement pour le moment.** Elle se compose de `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (recommandé) ou `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, chacun avec son `.sha256`. Ce sont des programmes Linux natifs : ni Wine ni Proton.

| | |
|---|---|
| Système | Linux x86-64 : SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Carte graphique | Vulkan 1.2, avec un pilote à jour |

1. AppImage : rendez-le exécutable (`chmod +x`) et placez votre propre image disque à côté. tar.gz : extrayez-le, par exemple dans `~/Games`, et copiez votre propre image disque dans son dossier `ISO`.
2. Lancez l'AppImage, ou `./tekken5.sh`. Il reconnaît l'édition du disque et démarre en plein écran à la résolution de l'écran (1280 x 800 sur Steam Deck). Sans disque, le menu du jeu s'ouvre sur la liste des fichiers.
3. Sur Steam Deck : en mode Bureau, Steam, *Ajouter un jeu non-Steam*, l'AppImage (ou `tekken5.sh`). Ne choisissez pas Proton. Le `STEAM_DECK.md` du paquet donne les détails.

**Absent de cette préversion :** le launcher graphique (le menu du jeu le remplace, à la manette), le salon en ligne, IronNet Rollback, les mises à jour automatiques et le Benchmark. Sa vitesse n'a pas été mesurée.

**Journaux de diagnostic et tests de la communauté :** lancez l'AppImage avec `--diagnostics`, ou `./tekken5.sh --diagnostics` dans le dossier du jeu. Il écrit `registros/launcher.log` dans le dossier de données (`~/.local/share/Tekken5NativeRecomp` avec l'AppImage, `user` à côté de `tekken5.sh`) et indique le journal du jeu lui-même, `pal/registros/sistema.log` ou `ntsc-u/registros/sistema.log`. Ouvrez une [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) avec votre distribution ou version de SteamOS, votre carte graphique, le format utilisé, ce qui a marché (démarrage, image, son, manette, combats, sauvegarde et chargement, sortie) et ces deux fichiers. Les retours depuis un **Steam Deck** sont les plus attendus.

### Android ARM64 Beta 1 (expérimentale)

> [!WARNING]
> **Bêta expérimentale, pas une version stable.** Les performances **ne sont pas encore optimisées** et le fonctionnement **dépend de chaque appareil** : elle a été essayée sur un seul téléphone (Snapdragon 695) et **aucun appareil n'est certifié**. Elle ne remplace pas la version Windows, qui reste le téléchargement principal.

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.1-android-beta.1"><img src="docs/assets/readme/download-android.svg" alt="Télécharger Android ARM64 Beta 1 (v1.0.1), expérimentale" width="420"></a>

`Tekken5NativeRecomp-v1.0.1-Android-ARM64-beta.1.apk` et son `.sha256`. Une seule application pour les deux éditions, PAL et NTSC-U, avec le jeu en code ARM64 natif : sans émulateur PS2, sans Wine ni traduction x86.

**L'APK ne contient aucun code du jeu.** La première fois que vous jouez à une édition, le téléphone **prépare le jeu à partir de votre propre disque** : il traduit le programme du disque, vérifie que la traduction est exactement celle attendue, la compile avec le compilateur inclus dans l'application et vérifie le SHA-256 du résultat avant de l'utiliser. Rien n'est téléchargé. Cela tourne avec une notification, vous pouvez donc quitter l'application entre-temps ; si Android l'interrompt, la préparation reprend où elle en était. Ensuite, le jeu démarre tout de suite.

| | |
|---|---|
| Système | Android 10 (API 29) ou plus récent, ARM 64 bits (arm64-v8a) |
| Graphismes | **Vulkan 1.1**. Le lanceur prévient si votre appareil ne l'a pas |
| Stockage | Environ **520 Mo libres** pendant la préparation ; environ 360 Mo restent ensuite |
| Autorisations | Vibration (commandes tactiles), service au premier plan, notifications et maintien du processeur éveillé pendant la préparation. Sans Internet, sans autorisation de stockage, sans compte, sans publicité, sans télémétrie |

1. Copiez l'APK sur l'appareil et ouvrez-le ; autorisez *l'installation d'applications inconnues* pour votre gestionnaire de fichiers quand Android le demande. Il s'installe par-dessus les préversions Android et **conserve les cartes mémoire et les réglages**.
2. Dans le lanceur, **Choisir le disque**, puis l'image de votre propre disque avec le sélecteur de fichiers d'Android (stockage interne, **carte microSD** ou clé USB ; elle est lue sur place, jamais copiée). L'édition est reconnue toute seule, et chaque édition garde son disque, ses réglages et sa carte mémoire.
3. **Jouer**. La première fois, choisissez une vitesse (*Normale*, *Rapide* : tous les cœurs, chauffe davantage, ou *Douce*) et laissez le téléphone en charge. À la fin, le jeu démarre.

- **Manettes :** USB, Bluetooth et intégrées (Xbox, DualShock 4, DualSense, consoles Android) via SDL3, avec reconnexion et deux joueurs. Menu du jeu : bouton Menu/Guide, Retour, L3 + R3, ou Select + Start pendant une seconde.
- **Commandes tactiles (facultatives) :** *Automatique* (affichées seulement sans manette connectée), *Activées* ou *Désactivées* ; opacité, taille et position réglables.

**Limitations connues de la Bêta 1 :**
- Les performances ne sont pas encore optimisées ; la vitesse dépend de l'appareil.
- La première préparation du jeu est longue (des dizaines de minutes sur un téléphone milieu de gamme) et fait chauffer le téléphone.
- **Pas de jeu en ligne :** IronNet est désactivé sur Android pour l'instant.
- Certains téléphones arrêtent le travail en arrière-plan pour économiser la batterie : si la préparation est coupée, autorisez l'application à fonctionner sans restriction de batterie.
- Essayée sur un seul téléphone ; d'autres appareils, GPU et versions d'Android n'ont pas été testés.

**Testez-la et envoyez des diagnostics, s'il vous plaît.** Dans le lanceur, **Exporter le diagnostic** enregistre un zip (appareil, versions d'Android et de Vulkan, réglages, manettes, journaux du jeu et de la préparation ; jamais les cartes mémoire, le disque ni de données personnelles). Ouvrez une [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) avec le modèle de l'appareil, la version d'Android, l'édition, ce qui a fonctionné et ce zip.

**Code source :** la branche [`android-beta.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-beta.1) (scripts de construction dans `tools/android/`). Le compilateur de l'application est LLVM 23.1.4, construit à partir des sources officielles. L'APK est signé avec la clé propre du projet, la même que les préversions.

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
- La version 1.0.1 n'existe que pour Windows, et c'est une préversion. Linux Preview 1 n'a pas encore été lancée sur du vrai matériel. Android ARM64 Beta 1 est une bêta expérimentale : ses performances ne sont pas encore optimisées, elle a été essayée sur un seul téléphone (Snapdragon 695) et aucun appareil n'est certifié ; la première préparation du jeu est longue ; pas de jeu en ligne.

## Compiler depuis les sources

Le dépôt ne contient pas de code du jeu. Le code publié ici est celui de la 1.0.0 ; celui de la 1.0.1 n'est pas encore publié. Le guide de développement se trouve dans [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (en espagnol), et IronNet, la bibliothèque du jeu en ligne, a [le sien](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en anglais).

## Licences, crédits et mentions légales

Le code propre au projet est sous licence Apache 2.0 ([LICENSE](LICENSE)). Il s'appuie sur ps2-web-recomp (MIT), IronGS Core (Apache-2.0 et MIT) et SDL3 (Zlib), et inclut le DirectX Shader Compiler et le runtime Visual C++ de Microsoft, et le compilateur de LLVM pour préparer le jeu. Le `NOTICE` du téléchargement énumère tous les composants, et leurs licences sont dans le dossier `licenses` de la version. Les dessins de cette page ont été faits pour le projet. Les captures montrent le jeu en marche : ce qu'on y voit appartient à Bandai Namco Entertainment, et aucune licence de ce projet ne le couvre.

Le programme traduit que crée votre PC dérive du programme original du jeu. Il n'est couvert ni par la licence de ce projet ni par aucune licence libre : gardez-le pour vous.

Le launcher affiche le logo de Tekken 5 pour indiquer de quel jeu il s'agit. Ce logo appartient à Bandai Namco Entertainment, qui n'a ni autorisé ni approuvé son utilisation ici, et aucune licence de ce projet ne le couvre.

Tekken est une marque et une œuvre protégée de Bandai Namco Entertainment. PlayStation est une marque de Sony Interactive Entertainment. Ce projet n'est affilié à aucune des deux et n'est pas approuvé par elles. Il vous faut votre propre copie du jeu, obtenue légalement.
