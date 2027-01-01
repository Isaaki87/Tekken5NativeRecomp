# TEKKEN 5 — NATIVE RECOMP

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![License](https://img.shields.io/badge/license-Apache--2.0-green)

**Tekken 5 for PlayStation 2, European (PAL) and American (NTSC-U) editions, as a native Windows program.**

*An independent project made by fans. Not an official product: not affiliated with, endorsed by or supported by Bandai Namco Entertainment or Sony Interactive Entertainment.*

## About the project

Tekken 5 Native Recomp takes the original game program and translates it, ahead of time, into code that your processor runs directly. It is not an emulator and it is not a remake: it is the same game, with its own fighters, rules, music and timing, drawn by a new renderer, IronGS Core.

**You need your own disc.** The package contains the launcher, the engine and the translated game programs. It contains no disc image, no models, textures, sounds, films or stages, and no BIOS: the game reads all of that from your own copy of the disc while it runs.

Included, all native and from the same disc: **Tekken 5**, **Devil Within** and the arcade versions of **Tekken 1, 2 and 3** (Arcade History).

## What's new in 1.0.0

- **The American edition.** NTSC-U (SLUS-21059) has its own native program beside PAL's. The launcher recognises your disc by itself.
- **Online play with IronNet.** VS battles between two PCs, encrypted and without an account: quick match, rooms and invitations. Please read [what has and has not been tested](#playing-online-ironnet).
- **Progressive picture by default.** Both editions start in progressive 60 Hz. The original modes, PAL 50 Hz included, are still in the settings.
- **New launcher**, with a main menu, pages for everything and full control with mouse, keyboard or controller. Technical settings are out of the way unless you ask for them.
- **Less work for the processor**: about a tenth less in the main thread, measured on the test PC, with the same picture and sound.
- **Burning Temple**: the heat haze covers the whole picture, without a cut across the middle.
- **More reliable start**: if another program has taken the memory the game needs, the game tries again by itself and, if it cannot start, tells you why.

Everything is in the [full list of changes](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md).

## PAL and NTSC-U compatibility

| | PAL (Europe) | NTSC-U (America) |
|---|---|---|
| Disc | SCES-53202 | SLUS-21059 |
| SHA-256 of the image | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| Picture modes | Progressive 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressive 60 Hz, NTSC 60 Hz |
| Your saves and settings | `user` | `user/ntsc-u` |

The image has to be complete and unmodified. Other regions and versions are refused, and the launcher says why. You can use both editions in the same installation; each keeps its own memory card. Online, both players need the same edition.

## System requirements

| | |
|---|---|
| System | Windows 10 (version 1903 or later) or Windows 11, 64-bit |
| Processor | 64-bit with SSE2; 4 cores or more recommended. SSE4.1 and AVX2 are used when present |
| Graphics card | Vulkan 1.2, DirectX 12 or DirectX 11 (feature level 11_0), with an up-to-date driver |
| Memory | 8 GB recommended; the game used between 440 and 830 MB in our tests |
| Disk | About 1.5 GB free for two installed versions, plus your disc image (4.1 to 4.5 GB) |
| Internet | Only to download the game, to update it and to play over the Internet |

There is nothing else to install, and administrator rights are not needed. These requirements come from what the program uses: speed on modest PCs has not been measured.

## Installation and setup

1. Download `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` from [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases). You can check it against `SHA256SUMS.txt`.
2. Extract the whole zip to a folder you can write to, for example `C:\Games\Tekken5NativeRecomp`. Do not use `Program Files`.
3. Open `Tekken5Launcher.exe`.
4. Choose your disc image, or let the launcher look for it. The first time it checks the whole image, which takes some seconds.
5. Press **Play**. Before the first game, **Benchmark** offers to measure your PC and recommend settings. You can skip it.

Your memory card, settings, captures and logs are in the `user` folder, next to the launcher. Nothing is written outside the game's folder, except the invitation links if you turn them on.

Windows may show a warning because the program is not signed with a commercial certificate. Download it only from this page and compare its SHA-256.

With [RecompLauncher](https://recomplauncher.com) you can install and start the PAL edition; there, RecompLauncher takes care of the updates.

## Updating from earlier versions

- **From 0.2.0, 0.1.0 or 0.0.2:** open the launcher. It finds this version, checks it and installs it. Your saves, settings, language and disc are kept.
- **From 0.0.1:** download the zip and **extract it over your 0.0.1 folder**. Your `user` folder is kept.
- **Going back:** Updates, *Restore version* returns to the version you had. It stays installed beside the new one.

Two things change when you update: the picture starts in progressive 60 Hz, and the technical settings are hidden. Both can be changed in the settings. For extra peace of mind, make a copy in Settings, Memory card first.

Every update is signed. The launcher checks the signature and every file before using it, and nothing changes until the end: if something fails, your version stays as it was.

## Picture settings and performance

- **Internal resolution**: how finely the game is drawn, from x1 (the PlayStation 2's) to x8. It is what most affects the graphics card.
- **Output resolution**: the size of the screen or the window. It is independent of the internal one.
- **Scaling to the display**: Bilinear is the lightest; FSR 1 and Lanczos give sharper edges.
- **Aspect ratio**: 4:3, as the original; 16:9, with the game's own wide view; or fill the screen.
- **Video mode**: progressive 60 Hz is recommended. PAL 50 Hz runs at that mode's original speed, as on the console.

If the game is slow, lower the internal resolution first, then use Bilinear. **Benchmark** does it for you in 30 to 90 seconds and changes nothing without your permission. Burning Temple and Moonlit Wilderness are the heaviest stages.

Settings, System, **Advanced options** shows the technical settings: graphics technology (Vulkan, DirectX 12 or 11), picture sync, sound delay and processor mode. The automatic choice is right for nearly everybody, and the three graphics technologies give the same picture.

## Playing online: IronNet

IronNet plays VS battles between two players with the same edition and the same version of the program. The match is encrypted, goes straight from one PC to the other whenever possible, and needs no account. All the fighters are available online, whatever you have unlocked. Your memory card is not touched, and cheats are off.

- **Quick match** looks for an opponent, and the fight begins by itself.
- **Create a room** opens one that others on your network can see and enter with a click, or a private one by invitation.
- **Join with an invitation** accepts the link or the code your opponent sends you. A link never enters a room without asking you.

**This version has no public server.** Without one, IronNet finds players on your own network. To find players over the Internet you need a *meeting service*, which any community can host: paste its line in Online, More options. [How to host one](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

**What has been tested:** complete matches between two copies of the game on one PC, with good, slow and lossy lines simulated. **What has not:** two separate PCs, and the real Internet. Online play is therefore not certified over the Internet, and we would like to hear how it goes for you.

Your opponent can see your IP address, because the two PCs connect directly. With a meeting service you can hide it in More options; the match then goes through that service.

## Rollback and Adaptive: limits

**Delay** is the normal way of playing and the recommended one: both PCs wait for the other's buttons, and the picture is the steadiest. The delay is measured and chosen by itself.

Two more ways are in Online, More options, and are **experimental**:

- **Rollback**: less delay, but when a button comes late the game corrects what had already been shown, and the picture may jerk.
- **Adaptive**: begins with Delay and may change to Rollback between two fights, never during one, if neither PC would show jerks. In our tests it nearly always stayed with Delay.

Both are used only if the two players choose the same one; if not, the match uses Delay. They need more processor than Delay. They have been tested only with simulated lines on one PC.

## Troubleshooting

- **"It is not a supported disc".** The image is of another region, or incomplete. Make it again from your own disc and compare its SHA-256 with the table above.
- **The game does not open.** Update the graphics driver. If it goes on, choose DirectX 11 in Advanced options, Graphics technology.
- **"Another program is using the memory the game needs".** Close screen overlays, recorders and similar tools, and try again.
- **"A file is damaged or has changed".** Extract this version's zip again over its folder. An antivirus may have removed a file.
- **The game is slow or jerky.** Lower the internal resolution, use Bilinear, close other programs and run Benchmark again.
- **The sound breaks up.** Raise the sound delay a little in Advanced options.
- **The picture does not change to 16:9.** Restart the game and look at SCREEN RATIO in the game's own DISPLAY SETTINGS.
- **Nobody appears online.** Both players need the same version, the same edition and the Online page open. Allow the game in the Windows firewall, for private networks only.
- **The memory card.** The game keeps a backup copy of its own. Settings, Memory card, lets you go back to an earlier copy.

To report a problem, open an [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) with the file made by Settings, System, *Diagnostic report*. It does not include your name, your PC's name or your saves.

## Controls

| Key or button | Action |
|---|---|
| W A S D, U I O, J K L, Enter | Directions, buttons and START. Everything can be changed |
| F1, or L3 + R3 on the controller | The game's settings menu |
| F11 or Alt + Enter | Window or full screen |
| F12 | Screenshot, saved in `user/capturas` |
| START + SELECT, in Arcade History | Back to Tekken 5 |

Controllers are recognised when you plug them in, with vibration and for two players.

## Known limitations

- Tested on one desktop PC with Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); earlier versions, also on a ROG Ally X. Not certified on Windows 10, on a clean Windows, on Intel graphics or on other AMD cards.
- Online play: see above. Not tested between separate PCs or over the real Internet.
- **StarBlade** is not available. If you choose it, the game says so and Tekken 5 starts again.
- Cheats act in Tekken 5 only, not in Devil Within or the arcade games. While they are used, nothing is saved to the memory card.
- There is no progressive 50 Hz mode: the original game does not have one.
- Changing the aspect ratio needs a restart of the game.
- Windows only.

## Building from source

The repository contains no game code. The released programs are built by the maintainer from the maintainer's own discs. The development guide is in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (in Spanish), and IronNet, the online library, has [its own](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md).

## Licences, credits and legal notice

The project's own code is under the Apache License 2.0 ([LICENSE](LICENSE)). It is built on ps2-web-recomp (MIT), IronGS Core (Apache-2.0 and MIT) and SDL3 (Zlib), and carries Microsoft's DirectX Shader Compiler and Visual C++ runtime. [NOTICE](NOTICE) lists every component, and its licences are in the version's `licenses` folder.

The translated game programs (`tekken5.exe` and `tekken5us.exe`) are derived from the original executables. They are not covered by this project's licence or by any free licence.

The launcher shows the Tekken 5 logo to say which game this is. The logo belongs to Bandai Namco Entertainment, which has neither licensed nor endorsed its use here, and no licence of this project covers it.

Tekken is a trademark and copyrighted work of Bandai Namco Entertainment. PlayStation is a trademark of Sony Interactive Entertainment. This project is not affiliated with or endorsed by either of them. You need your own legally obtained copy of the game.
