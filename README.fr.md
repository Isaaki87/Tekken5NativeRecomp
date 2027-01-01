# TEKKEN 5 — NATIVE RECOMP

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![License](https://img.shields.io/badge/license-Apache--2.0-green)

**Tekken 5 sur PlayStation 2, éditions européenne (PAL) et américaine (NTSC-U), en programme natif pour Windows.**

*Un projet indépendant réalisé par des fans. Ce n'est pas un produit officiel : il n'est ni affilié à Bandai Namco Entertainment ou à Sony Interactive Entertainment, ni approuvé ou pris en charge par elles.*

## Présentation du projet

Tekken 5 Native Recomp prend le programme original du jeu et le traduit, à l'avance, en code que votre processeur exécute directement. Ce n'est ni un émulateur ni un remake : c'est le même jeu, avec ses combattants, ses règles, sa musique et son rythme, affiché par un nouveau moteur graphique, IronGS Core.

**Il vous faut votre propre disque.** Le paquet contient le launcher, le moteur et les programmes du jeu déjà traduits. Il ne contient aucune image disque, aucun modèle, texture, son, film ou décor, et aucun BIOS : le jeu lit tout cela sur votre propre copie du disque pendant qu'il fonctionne.

Sont inclus, tous natifs et depuis le même disque : **Tekken 5**, **Devil Within** et les versions arcade de **Tekken 1, 2 et 3** (Arcade History).

## Nouveautés de la 1.0.0

- **L'édition américaine.** NTSC-U (SLUS-21059) a son propre programme natif à côté de celui de PAL. Le launcher reconnaît votre disque tout seul.
- **Jeu en ligne avec IronNet.** Des duels entre deux PC, chiffrés et sans compte : partie rapide, salons et invitations. Lisez d'abord [ce qui a été testé et ce qui ne l'a pas été](#jeu-en-ligne--ironnet).
- **Image progressive d'origine.** Les deux éditions démarrent en progressif 60 Hz. Les modes originaux, PAL 50 Hz compris, restent dans les paramètres.
- **Nouveau launcher**, avec un menu principal, des pages pour tout et une utilisation complète à la souris, au clavier ou à la manette. Les réglages techniques restent à l'écart tant que vous ne les demandez pas.
- **Moins de travail pour le processeur** : environ un dixième de moins sur le fil principal, mesuré sur le PC de test, avec la même image et le même son.
- **Burning Temple** : la brume de chaleur couvre toute l'image, sans coupure au milieu.
- **Démarrage plus fiable** : si un autre programme a pris la mémoire nécessaire au jeu, celui-ci réessaie tout seul et, s'il ne peut pas démarrer, vous dit pourquoi.

Tout figure dans la [liste complète des changements](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md) (en anglais).

## Compatibilité PAL et NTSC-U

| | PAL (Europe) | NTSC-U (Amérique) |
|---|---|---|
| Disque | SCES-53202 | SLUS-21059 |
| SHA-256 de l'image | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| Modes d'image | Progressif 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressif 60 Hz, NTSC 60 Hz |
| Vos sauvegardes et réglages | `user` | `user/ntsc-u` |

L'image doit être complète et non modifiée. Les autres régions et versions sont refusées, et le launcher explique pourquoi. Vous pouvez utiliser les deux éditions dans la même installation ; chacune a sa propre carte mémoire. En ligne, les deux joueurs ont besoin de la même édition.

## Configuration requise

| | |
|---|---|
| Système | Windows 10 (version 1903 ou ultérieure) ou Windows 11, 64 bits |
| Processeur | 64 bits avec SSE2 ; 4 cœurs ou plus conseillés. SSE4.1 et AVX2 sont utilisés s'ils sont présents |
| Carte graphique | Vulkan 1.2, DirectX 12 ou DirectX 11 (niveau 11_0), avec un pilote à jour |
| Mémoire | 8 Go conseillés ; le jeu a utilisé entre 440 et 830 Mo dans nos tests |
| Disque | Environ 1,5 Go libres pour deux versions installées, plus votre image disque (de 4,1 à 4,5 Go) |
| Internet | Seulement pour télécharger le jeu, le mettre à jour et jouer par Internet |

Il n'y a rien d'autre à installer, et les droits d'administrateur ne sont pas nécessaires. Cette configuration découle de ce que le programme utilise : la vitesse sur des PC modestes n'a pas été mesurée.

## Installation et réglages

1. Téléchargez `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` depuis [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases). Vous pouvez le vérifier avec `SHA256SUMS.txt`.
2. Extrayez le zip entier dans un dossier où vous pouvez écrire, par exemple `C:\Jeux\Tekken5NativeRecomp`. N'utilisez pas `Program Files`.
3. Ouvrez `Tekken5Launcher.exe`.
4. Choisissez votre image disque, ou laissez le launcher la chercher. La première fois, il vérifie l'image entière, ce qui prend quelques secondes.
5. Appuyez sur **Jouer**. Avant la première partie, **Benchmark** propose de mesurer votre PC et de conseiller des réglages. Vous pouvez l'ignorer.

La carte mémoire, les réglages, les captures et les journaux sont dans le dossier `user`, à côté du launcher. Rien n'est écrit hors du dossier du jeu, sauf les liens d'invitation si vous les activez.

Windows peut afficher un avertissement, car le programme n'est pas signé avec un certificat commercial. Téléchargez-le uniquement depuis cette page et comparez son SHA-256.

Avec [RecompLauncher](https://recomplauncher.com), vous pouvez installer et lancer l'édition PAL ; dans ce cas, RecompLauncher s'occupe des mises à jour.

## Mise à jour depuis les versions précédentes

- **Depuis la 0.2.0, la 0.1.0 ou la 0.0.2 :** ouvrez le launcher. Il trouve cette version, la vérifie et l'installe. Vos sauvegardes, vos réglages, la langue et le disque sont conservés.
- **Depuis la 0.0.1 :** téléchargez le zip et **extrayez-le par-dessus votre dossier de la 0.0.1**. Votre dossier `user` est conservé.
- **Revenir en arrière :** dans Mises à jour, *Restaurer la version* revient à celle que vous aviez, qui reste installée à côté de la nouvelle.

Deux choses changent avec la mise à jour : l'image démarre en progressif 60 Hz et les réglages techniques sont masqués. Les deux se changent dans les paramètres. Pour plus de tranquillité, faites d'abord une copie dans Paramètres, Carte mémoire.

Toutes les mises à jour sont signées. Le launcher vérifie la signature et chaque fichier avant de s'en servir, et rien ne change avant la fin : en cas d'échec, votre version reste telle quelle.

## Réglages graphiques et performances

- **Résolution interne** : la finesse avec laquelle le jeu est dessiné, de x1 (celle de la PlayStation 2) à x8. C'est ce qui demande le plus à la carte graphique.
- **Résolution de sortie** : la taille de l'écran ou de la fenêtre. Elle est indépendante de la résolution interne.
- **Mise à l'échelle** : Bilinéaire est la plus légère ; FSR 1 et Lanczos donnent des contours plus nets.
- **Format d'image** : 4:3, comme l'original ; 16:9, avec la vue large du jeu lui-même ; ou remplir l'écran.
- **Mode vidéo** : le progressif 60 Hz est conseillé. Le mode PAL 50 Hz tourne à la vitesse originale de ce mode, comme sur la console.

Si le jeu est lent, baissez d'abord la résolution interne, puis utilisez Bilinéaire. **Benchmark** le fait pour vous en 30 à 90 secondes et ne change rien sans votre accord. Burning Temple et Moonlit Wilderness sont les décors les plus lourds.

Dans Paramètres, Système, les **Options avancées** affichent les réglages techniques : technologie graphique (Vulkan, DirectX 12 ou 11), synchronisation de l'image, retard du son et mode du processeur. Le choix automatique convient à presque tout le monde, et les trois technologies graphiques donnent la même image.

## Jeu en ligne : IronNet

IronNet propose des duels entre deux joueurs qui ont la même édition et la même version du programme. Le combat est chiffré, va directement d'un PC à l'autre chaque fois que c'est possible et ne demande aucun compte. Tous les combattants sont disponibles en ligne, quoi que vous ayez débloqué. Votre carte mémoire n'est pas touchée et les triches sont désactivées.

- **Partie rapide** cherche un adversaire, et le combat commence tout seul.
- **Créer un salon** en ouvre un que les autres voient sur votre réseau et rejoignent d'un clic, ou un salon privé sur invitation.
- **Rejoindre avec une invitation** accepte le lien ou le code que votre adversaire vous envoie. Un lien n'entre jamais dans un salon sans vous demander.

**Cette version n'a pas de serveur public.** Sans lui, IronNet trouve des joueurs sur votre propre réseau. Pour en trouver par Internet, il faut un *service de rencontre*, que toute communauté peut héberger : collez sa ligne dans Online, Plus d'options. [Comment en héberger un](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md) (en anglais).

**Ce qui a été testé :** des combats complets entre deux copies du jeu sur un même PC, en simulant des lignes bonnes, lentes et avec des pertes. **Ce qui ne l'a pas été :** deux PC distincts, ni l'Internet réel. Le jeu en ligne n'est donc pas certifié par Internet, et vos retours nous intéressent.

Votre adversaire peut voir votre adresse IP, car les deux PC se connectent directement. Avec un service de rencontre, vous pouvez la masquer dans Plus d'options ; le combat passe alors par ce service.

## Rollback et Adaptatif : limites

**Retard** est la façon normale de jouer, et celle que nous conseillons : chaque PC attend les boutons de l'autre et l'image est la plus stable. Le retard est mesuré et choisi tout seul.

Deux autres méthodes se trouvent dans Online, Plus d'options ; elles sont **expérimentales** :

- **Rollback** : moins de retard, mais quand un bouton arrive tard, le jeu corrige ce qui avait déjà été affiché, et l'image peut saccader.
- **Adaptatif** : commence avec Retard et peut passer à Rollback entre deux combats, jamais pendant un combat, si aucun des deux PC ne devait saccader. Dans nos tests, il est presque toujours resté sur Retard.

Elles ne servent que si les deux joueurs choisissent la même ; sinon, le combat utilise Retard. Elles demandent plus de processeur que Retard. Elles n'ont été testées qu'avec des lignes simulées sur un seul PC.

## Résolution des problèmes courants

- **« Ce n'est pas un disque compatible ».** L'image vient d'une autre région ou est incomplète. Refaites-la à partir de votre propre disque et comparez son SHA-256 avec le tableau ci-dessus.
- **Le jeu ne s'ouvre pas.** Mettez à jour le pilote de la carte graphique. Si cela continue, choisissez DirectX 11 dans Options avancées, Technologie graphique.
- **« Un autre programme utilise la mémoire nécessaire au jeu ».** Fermez les superpositions à l'écran, les enregistreurs et les outils semblables, puis réessayez.
- **« Un fichier est endommagé ou a été modifié ».** Extrayez de nouveau le zip de cette version dans son dossier. Un antivirus a pu supprimer un fichier.
- **Le jeu est lent ou saccade.** Baissez la résolution interne, utilisez Bilinéaire, fermez les autres programmes et relancez Benchmark.
- **Le son se coupe.** Augmentez un peu le retard du son dans Options avancées.
- **L'image ne passe pas en 16:9.** Redémarrez le jeu et vérifiez le format dans les OPTIONS VIDÉO du jeu lui-même.
- **Personne n'apparaît en ligne.** Les deux joueurs ont besoin de la même version, de la même édition et de la page Online ouverte. Autorisez le jeu dans le pare-feu de Windows, pour les réseaux privés seulement.
- **La carte mémoire.** Le jeu garde sa propre copie de secours. Paramètres, Carte mémoire, permet de revenir à une copie antérieure.

Pour signaler un problème, ouvrez un [ticket](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) avec le fichier créé par Paramètres, Système, *Rapport de diagnostic*. Il ne contient ni votre nom, ni celui de votre PC, ni vos sauvegardes.

## Commandes

| Touche ou bouton | Action |
|---|---|
| W A S D, U I O, J K L, Entrée | Directions, boutons et START. Tout peut être changé |
| F1, ou L3 + R3 sur la manette | Menu de réglages du jeu |
| F11 ou Alt + Entrée | Fenêtre ou plein écran |
| F12 | Capture d'écran, dans `user/capturas` |
| START + SELECT, dans Arcade History | Retour à Tekken 5 |

Les manettes sont reconnues dès qu'on les branche, avec les vibrations et pour deux joueurs.

## Limites connues

- Testé sur un PC de bureau sous Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER) ; les versions précédentes, aussi sur une ROG Ally X. Non certifié sous Windows 10, sur un Windows fraîchement installé, avec une carte Intel ou avec d'autres cartes AMD.
- Jeu en ligne : voir plus haut. Non testé entre des PC distincts ni par l'Internet réel.
- **StarBlade** n'est pas disponible. Si vous le choisissez, le jeu le signale et Tekken 5 redémarre.
- Les triches n'agissent que dans Tekken 5, pas dans Devil Within ni dans les jeux d'arcade. Tant qu'elles sont utilisées, rien n'est enregistré sur la carte mémoire.
- Il n'y a pas de mode progressif 50 Hz : le jeu original n'en a pas.
- Changer le format d'image demande de redémarrer le jeu.
- Windows uniquement.

## Compiler depuis les sources

Le dépôt ne contient pas de code du jeu. Les programmes publiés sont compilés par le responsable du projet à partir de ses propres disques. Le guide de développement se trouve dans [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (en espagnol), et IronNet, la bibliothèque du jeu en ligne, a [le sien](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md) (en anglais).

## Licences, crédits et mentions légales

Le code propre au projet est publié sous licence Apache 2.0 ([LICENSE](LICENSE)). Il s'appuie sur ps2-web-recomp (MIT), IronGS Core (Apache-2.0 et MIT) et SDL3 (Zlib), et comprend le compilateur de shaders DirectX et les bibliothèques Visual C++ de Microsoft. [NOTICE](NOTICE) énumère tous les composants, et leurs licences sont dans le dossier `licenses` de la version.

Les programmes du jeu traduits (`tekken5.exe` et `tekken5us.exe`) dérivent des exécutables originaux. Ils ne sont couverts ni par la licence de ce projet ni par aucune licence libre.

Le launcher affiche le logo de Tekken 5 pour indiquer de quel jeu il s'agit. Ce logo appartient à Bandai Namco Entertainment, qui n'a ni autorisé ni approuvé son utilisation ici, et aucune licence de ce projet ne le couvre.

Tekken est une marque et une œuvre protégée de Bandai Namco Entertainment. PlayStation est une marque de Sony Interactive Entertainment. Ce projet n'est affilié à aucune des deux et n'est pas approuvé par elles. Il vous faut votre propre copie du jeu, obtenue légalement.
