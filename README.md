# TEKKEN 5 — NATIVE RECOMP

**Tekken 5 (PlayStation 2, PAL) statically recompiled to native x86-64 code for Windows.**

![Version](https://img.shields.io/badge/version-0.0.1-blue)
![Status](https://img.shields.io/badge/status-Technical%20Preview-yellow)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6)
![Renderer](https://img.shields.io/badge/renderer-IronGS%200.2.0%20%2F%20Vulkan-red)
![License](https://img.shields.io/badge/license-Apache--2.0-green)

> **Technical Preview.** This is an early, incomplete release for testing. Expect bugs. It has been tested on one
> desktop PC (Windows 11, NVIDIA RTX 4080 SUPER). **It has not been tested on a ROG Ally X or any other handheld.**

## What this is

Tekken 5 Native Recomp translates the original game program of **your own** Tekken 5 PAL disc into native code,
on your PC, and runs it with a PlayStation 2 runtime and the IronGS Vulkan renderer. It is not an emulator and it
is not a remake: the game's own code runs, translated ahead of time.

**Nothing of the game is included or downloaded.** This repository and its releases contain no game code, no game
data and no translated game code. The launcher builds the game on your PC from your disc image the first time, and
again after each update.

## Features

- The game's own five PAL languages — English, Spanish, French, German, Italian — chosen in the launcher.
- Launcher in the same five languages; the language of Windows is used on first start.
- Built-in updater for GitHub Releases: signed, verified, installed side by side, with the previous version kept.
- The game's three video modes: PAL 50 Hz (original), PAL 60 Hz and 525p progressive at 60 Hz.
- Native 16:9: the game's own WIDESCREEN projection, applied at start-up; or 4:3, or fill the screen.
- Translated code in SSE2, SSE4.1 and AVX2 variants; the best one for your CPU is chosen automatically.
- EE, VU1 and GS on separate threads; VU1 microcode recompiled ahead of time.
- Internal resolution x1 to x8, FSR 1 / Lanczos / bilinear scaling, RCAS sharpening, FXAA.
- Keyboard and controllers (two players, remapping, hot-plug), rumble, memory card in a file with recovery.
- Fast start: skips the StarBlade loading mini-game for you; can be turned off.
- In-game settings menu (F1, or L3 + R3 on a controller) in the five languages.

## Requirements

| | |
|---|---|
| Disc | Your own 1:1 ISO image of **Tekken 5, PAL, SCES-53202**. SHA-256 `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce`. Other regions and versions are refused. |
| System | Windows 10 (1903 or later) or Windows 11, 64-bit. .NET Framework 4.8 (included in Windows 10 1903+ and 11). |
| CPU | x86-64 with SSE2 (SSE4.1 and AVX2 used when present). 4 or more cores recommended. |
| GPU | Vulkan 1.2 or later with a current driver. |
| Disk | About 1 GB (two installed versions and the generation cache), plus your disc image. |

**Build tools for the local generation** (free; needed because the game is built on your PC):

| Tool | Version | Install with |
|---|---|---|
| LLVM / clang | 23.1.4 (the version this release was certified with) | `winget install LLVM.LLVM --version 23.1.4` |
| Visual Studio 2022 Build Tools, C++ workload | 17.x (MSVC libraries and Windows SDK) | `winget install Microsoft.VisualStudio.2022.BuildTools --override "--quiet --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"` |
| CMake | 3.28 or later | `winget install Kitware.CMake` |
| Ninja | 1.11 or later | `winget install Ninja-build.Ninja` |

The launcher finds them on `PATH`, in their default folders, or inside Visual Studio. It installs nothing itself.

## Getting started

1. Download `Tekken5NativeRecomp-v0.0.1-win64.zip` from [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases)
   and check its SHA-256 against `SHA256SUMS.txt`.
2. Extract it to a folder you can write to, for example `C:\Games\Tekken5NativeRecomp`.
3. Run `Tekken5Launcher.exe`.
4. Choose your disc image, pick a language, and press **Generate the game**. The first generation verifies the
   whole disc and compiles the translated code: a few minutes on a fast PC, longer on a slow one.
5. Press **PLAY**.

Your settings, memory card, captures and logs are in the `user` folder next to the launcher. Updates never touch it.

## The launcher

- **Language.** English, Español, Français, Deutsch, Italiano. Tekken 5 reads the language from the console
  settings, as on a PS2; the launcher sets them. Tekken 5 PAL does not store the language on the memory card, so
  the launcher's choice always applies and your progress is never changed by it.
- **Disc image.** Chosen once; kept in `user/tekken5.ini`. The image is only read, never modified.
- **Game settings.** Opens the game's own settings menu (also F1 in game): video mode, aspect ratio, resolution,
  scaling, controls and more.
- **Updates.** At start-up the launcher asks GitHub for a newer release of the selected channel (Stable or
  Preview). A newer version is downloaded, verified and installed without asking, and the game is generated again
  from your disc. Turn the check off with the check box; **Check now** still works. You can always play offline.
- **Restore version.** Goes back to the version installed before the last update.

### How updates are protected

- Every release has `release.json`, signed with the project's ECDSA P-256 key, whose public half is built into the
  launcher. Its SHA-256 fingerprint is given in the release notes.
- The launcher checks that signature before using anything in it, then the package's size and SHA-256, then the
  signed list of files inside the package (`files.json`), then every file's SHA-256. A package with any extra file
  is refused.
- A new version is unpacked and generated in a separate folder. The version in use changes only at the end, in one
  atomic step. If anything fails, the version in use stays as it was. An interrupted download resumes.
- The launcher only runs programs whose SHA-256 is in a verified list, and the game only when it is the file it
  generated.
- Nothing of the game is ever downloaded.

## Controls

| Key or button | Action |
|---|---|
| F1; on a controller L3 + R3, Select + Start held for a second, or the guide button | Settings menu (game paused) |
| F11 or Alt+Enter | Window / full screen |
| F12 | Screenshot to `user/capturas` |

Default keyboard: W A S D directions, U I O / J K L for the PS2 buttons, Enter for START. Everything can be remapped.

## Known limitations

- **Technical Preview.** Tested on one Windows 11 desktop PC. Not tested on a ROG Ally X, on other handhelds, on
  AMD or Intel GPUs, or on Windows 10.
- The **build tools are required**: the game is generated on your PC because its translated code cannot be
  distributed.
- **Devil Within** and **Arcade History** are separate programs on the disc and are not recompiled: choosing them
  closes the game (the memory card is kept).
- The fast start presses START for you on the StarBlade loading screen; it can be turned off in the settings.
- Changing the aspect ratio needs a restart of the game to change the 3D projection.
- The in-game settings menu uses a small 8 × 8 font: some capital letters with accents look rough.
- No progressive 50 Hz mode: the game has none.
- Audio and video were verified in software (queues, timing, captures), not measured on speakers or a monitor.

## Building from source (developers)

The repository contains no game code. See [docs/DESARROLLO.md](docs/DESARROLLO.md) (Spanish) for the development
build, the reference runner `t5run` and the tests (`ctest`). Release tools: `tools/build_launcher.py`,
`tools/build_tools.py`, `tools/make_release.py`, `tools/vu_recipe.py`.

Every program in a release can be rebuilt from its tag and compared byte for byte: `Tekken5Launcher.exe` with
`tools/build_launcher.py` (Roslyn `csc` from Visual Studio 2022 Build Tools, deterministic, .NET Framework 4.8
reference assemblies); `t5disc.exe`, `eerecomp.exe` and `vurecomp.exe` with `tools/build_tools.py` after
`tools/fetch_deps.py`, with clang 23.1.4. The `tekken5.exe` the launcher generates is reproducible too: the same
release, disc and clang give the same file in any folder.

IronGS, the renderer, is linked from its pinned 0.2.0 build; its repository is private, so the release package
carries its compiled libraries and public headers (Apache-2.0, with its LICENSE and NOTICE).

## Licence

Own code: Apache License 2.0 ([LICENSE](LICENSE)). Third-party components and their licences: [NOTICE](NOTICE) and
`licenses/`.

Tekken is a trademark and copyrighted work of Bandai Namco Entertainment. This project is not affiliated with or
endorsed by Bandai Namco Entertainment or Sony Interactive Entertainment. You need your own legally obtained copy
of the game.
