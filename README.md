# TEKKEN 5 — NATIVE RECOMP

**Tekken 5 (PlayStation 2, PAL and NTSC-U) statically recompiled to native x86-64 code for Windows.**

*An independent project made by fans. Not an official product: not affiliated with, endorsed by or supported by Bandai
Namco Entertainment or Sony Interactive Entertainment.*

![Version](https://img.shields.io/badge/version-0.2.0-blue)
![Status](https://img.shields.io/badge/status-Technical%20Preview-yellow)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6)
![Renderer](https://img.shields.io/badge/renderer-IronGS%20Core%200.1.0-red)
![License](https://img.shields.io/badge/license-Apache--2.0-green)

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

> **Technical Preview.** This is an early, incomplete release for testing. Expect bugs. It has been tested on one
> desktop PC (Windows 11, NVIDIA RTX 4080 SUPER) and by the project owner on a ROG Ally X.

## What this is

Tekken 5 Native Recomp runs the original game program of Tekken 5 (PAL and NTSC-U) as native x86-64 code, with a PlayStation 2
runtime and the IronGS Core renderer. It is not an emulator and it is not a remake: the game's own code runs,
translated ahead of time.

**You need your own disc.** The package contains the launcher, the engine and the game program already translated
to native code (`tekken5.exe` for PAL, `tekken5us.exe` for NTSC-U), but no disc image, no game data (models, textures, sounds, movies, stages) and no
BIOS: the game reads all of that from your own image of the Tekken 5 disc while it runs. The translated program
is derived automatically from the original executable and has no free licence; see `NOTICE`.

## Features

- **Tekken 5, Devil Within and the arcade versions of Tekken 1, 2 and 3** (Arcade History), all from the same disc and all native.
- The game's own five PAL languages — English, Spanish, French, German, Italian — chosen in the launcher.
- Launcher in the same five languages; the language of Windows is used on first start.
- Built-in updater for GitHub Releases: signed, verified, installed side by side, with the previous version kept.
- Progressive 525p at 60 Hz in both editions. The interlaced modes of each disc can still be chosen in the settings.
- Native 16:9: the game's own WIDESCREEN projection, applied at start-up; or 4:3, or fill the screen.
- Translated code in SSE2, SSE4.1 and AVX2 variants; the best one for your CPU is chosen automatically.
- EE, VU1 and GS on separate threads; VU1 microcode recompiled ahead of time.
- Vulkan, DirectX 12 or DirectX 11, chosen automatically or by hand; the same picture on the three.
- Internal resolution x1 to x8 with x1.25, x1.5 and x1.75, FSR 1 / Lanczos / bilinear scaling, RCAS sharpening, FXAA.
- Keyboard and controllers (two players, remapping, hot-plug), rumble, memory card in a file with recovery.
- Fast start: skips the StarBlade loading mini-game for you; can be turned off.
- IronCheats, all off by default: damage, health and one-hit KO for each player, infinite time, fighters and money. While
  cheats are used, the session does not touch your memory card, and the game says so.
- In-game settings menu (F1, or L3 + R3 on a controller) in the five languages.

## Requirements

| | |
|---|---|
| Disc | Your own complete, unmodified ISO image of one of the two supported editions; the launcher recognises which. Other regions and versions are refused. |
| – PAL | **SCES-53202**, SHA-256 `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| – NTSC-U | **SLUS-21059**, SHA-256 `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |
| System | Windows 10 (1903 or later) or Windows 11, 64-bit. .NET Framework 4.8 (included in Windows 10 1903+ and 11). |
| CPU | x86-64 with SSE2 (SSE4.1 and AVX2 used when present). 4 or more cores recommended. |
| GPU | Vulkan 1.2 or later, DirectX 12, or DirectX 11 (feature level 11_0), with a current driver. |
| Disk | About 350 MB for two installed versions, plus your disc image. |
| Internet | Only to download the package (about 53 MB) and for updates. The game plays offline. |

Nothing to install: the package carries the Visual C++ runtime the game needs, next to it. No build tools are
downloaded and nothing is compiled on your PC. No administrator rights.

## Getting started

1. Download `Tekken5NativeRecomp-v<version>-Windows-x64.zip` from [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases)
   and check its SHA-256 against `SHA256SUMS.txt`.
2. Extract it to a folder you can write to, for example `C:\Games\Tekken5NativeRecomp`.
3. Run `Tekken5Launcher.exe`.
4. Choose your disc image, pick a language, and press **PLAY**. The first time, the launcher checks the whole disc
   image (some seconds); after that the game starts at once.

Your settings, memory card, captures and logs are in the `user` folder next to the launcher. Updates never touch it.

## The launcher

- **Language.** English, Español, Français, Deutsch, Italiano. Tekken 5 reads the language from the console
  settings, as on a PS2; the launcher sets them. Tekken 5 PAL does not store the language on the memory card, so
  the launcher's choice always applies and your progress is never changed by it.
- **Disc image.** Chosen once; kept in `user/tekken5.ini`. The image is only read, never modified.
- **Settings.** Picture, sound, controls, system, memory card and IronCheats have their own pages; the same settings are in
  the game's menu (F1). Everything works with the mouse, the keyboard or a controller.
- **IronAdvisor.** Plays the same seconds of a fight with each graphics API and measures them, then recommends API, internal
  resolution and scaling for your PC. It asks before changing anything. It is offered once, before the first game, and
  can be repeated from its page. Close other programs first: it tells you when they were taking the processor.
- **Memory card.** Copies of the card, made and restored from the launcher.
- **Updates.** At start-up the launcher asks GitHub for a newer release of the selected channel (Stable or
  Preview). A newer version is downloaded, verified and installed without asking; your disc is not checked again
  unless you choose another image. Turn the check off with the check box; **Check now** still works. You can always
  play offline.
- **Diagnostic report.** Saves a text file for a bug report: versions, processor, memory, free space, the state of
  the game files and the end of the latest logs. Your user name, computer name, profile folder and disc image name
  are replaced; nothing of your saves is included.
- **Restore version.** Goes back to the version installed before the last update.

### With RecompLauncher

Every release carries a `recomplauncher.json`, so [RecompLauncher](https://recomplauncher.com) can install the game,
check your disc image (SCES-53202, verified against Redump) as its setup step and start it, with the language and
the picture settings on the game's page. Under RecompLauncher:

- RecompLauncher installs and updates the game: this launcher's own updater, channel and Restore buttons are off.
- Everything of yours (memory card, settings, logs, captures) is in RecompLauncher's data folder for the game
  (`recompdata`), not in `user`.
- Windows only: there is no Linux or Mac build.

### Updating from 0.0.1

Version 0.0.1 built the game on your PC; since 0.0.2 it comes built, and 0.0.1's updater cannot install that kind of
package, so it does not offer it. Download the latest package, extract it over your 0.0.1 folder and start
`Tekken5Launcher.exe`: your `user` folder (memory card, settings, language, disc path) is kept, 0.0.1 stays as the
version to restore, and the build tools 0.0.1 needed are no longer used (you can uninstall them).

### How updates are protected

- Every release has `release.json`, signed with the project's ECDSA P-256 key, whose public half is built into the
  launcher. Its SHA-256 fingerprint is given in the release notes.
- The launcher checks that signature before using anything in it, then the package's size and SHA-256, then the
  signed list of files inside the package (`files.json`), then every file's SHA-256. A package with any extra file
  is refused.
- A new version is unpacked in a separate folder. The version in use changes only at the end, in one
  atomic step. If anything fails, the version in use stays as it was. An interrupted download resumes.
- The launcher only runs programs whose SHA-256 is in a verified list, the game included.
- No disc data is ever downloaded: the game reads it from your own disc image.

## Controls

| Key or button | Action |
|---|---|
| F1; on a controller L3 + R3, Select + Start held for a second, or the guide button | Settings menu (game paused) |
| F11 or Alt+Enter | Window / full screen |
| F12 | Screenshot to `user/capturas` |

Default keyboard: W A S D directions, U I O / J K L for the PS2 buttons, Enter for START. Everything can be remapped.
Devil Within walks with the left stick, as on the console; with the keyboard, the directions do it.

## Known limitations

- **Technical Preview.** Tested on one Windows 11 desktop PC (NVIDIA) and on one ROG Ally X. Not tested on other
  handhelds, on other AMD or on Intel GPUs, or on Windows 10.
- Not yet certified on a clean Windows (a PC that never had Visual Studio or its runtime).
- **StarBlade** is not available: choosing it in Arcade History says so and Tekken 5 starts again (the memory card is kept).
- IronCheats act in Tekken 5, not in Devil Within or the arcade games.
- The fast start presses START for you on the StarBlade loading screen; it can be turned off in the settings.
- Changing the aspect ratio needs a restart of the game to change the 3D projection.
- The in-game settings menu uses a small 8 × 8 font: some capital letters with accents look rough.
- No progressive 50 Hz mode: the game has none.
- Audio and video were verified in software (queues, timing, captures), not measured on speakers or a monitor.

## Building from source (developers)

The repository contains no game code: the released `tekken5.exe` is built by the maintainer from the maintainer's
own disc with the same tools a player can use (`t5disc`, `eerecomp`, `vurecomp`, CMake, clang 23.1.4). See [docs/DESARROLLO.md](docs/DESARROLLO.md) (Spanish) for the development
build, the reference runner `t5run` and the tests (`ctest`). Release tools: `tools/build_launcher.py`,
`tools/build_tools.py`, `tools/make_release.py`, `tools/vu_recipe.py`.

Every program in a release can be rebuilt from its tag and compared byte for byte: `Tekken5Launcher.exe` with
`tools/build_launcher.py` (Roslyn `csc` from Visual Studio 2022 Build Tools, deterministic, .NET Framework 4.8
reference assemblies); `t5disc.exe`, `eerecomp.exe` and `vurecomp.exe` with `tools/build_tools.py` after
`tools/fetch_deps.py`, with clang 23.1.4. `tekken5.exe` is reproducible too: the same sources, disc and clang give
the same code, byte for byte. Built in another folder, only the build identifier and the names clang makes from the
folder's path (`?A0x...`, in the type information) differ.

IronGS Core 0.1.0, the renderer, is linked from its pinned build (Apache-2.0, with its LICENSE and NOTICE).

## Licence

Own code: Apache License 2.0 ([LICENSE](LICENSE)). Third-party components and their licences: [NOTICE](NOTICE) and
`licenses/`.

Tekken is a trademark and copyrighted work of Bandai Namco Entertainment. This project is not affiliated with or
endorsed by Bandai Namco Entertainment or Sony Interactive Entertainment. You need your own legally obtained copy
of the game.
