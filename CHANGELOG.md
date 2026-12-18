# Changelog

All notable changes. Versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### The game comes built (0.0.2, model A)
- The release package carries `tekken5.exe` already built, with the Visual C++ runtime DLLs it needs: choose your
  disc image and press PLAY. Nothing is compiled on the player's PC and no build tools are downloaded (no LLVM,
  MSVC, Windows SDK, CMake or Ninja). Package about 32 MB.
- The game is the same file the certified local generation produces from the reference disc (SHA-256
  `cc842e169ae5ebc38c4554e2aaf7a2c9d1a65de02cadda295cbc5b419b70dcb7`): same engine, IronGS 0.2.0, EE, VU0, VU1,
  SIMD variants, clock and performance.
- The launcher checks the whole disc image once (SHA-256 of the reference dump) and remembers it; `--prepare`
  does it from the command line and is RecompLauncher's setup step.
- `files.json` signs `tekken5.exe` like every other file, and `release.json` says `"prebuilt": true`. Updates
  between built packages never regenerate anything; saves, settings, language and disc path are kept.
- 0.0.1 does not offer this update (`min_upgrade_from` 0.0.2): extract the package over the 0.0.1 folder.
- `tools/make_release.py --game <dir>` puts a built package together; the check for game data in the package also
  ignores counting tables (0 1 2 3 ..), which compilers and Microsoft's runtime contain as well.
- The local generation (model C, below) stays in the code for packages that carry the build kit.

### Build tools without installing anything (0.0.2)
- The launcher prepares the build tools itself: LLVM 23.1.4 (clang, lld), CMake 4.4.4, Ninja 1.13.2 and Microsoft's
  C++ libraries 14.44.35207 with the Windows SDK 10.0.26100.7705 (those of Visual Studio Build Tools 17.14.43). No
  Visual Studio, LLVM, CMake, Ninja, winget, command prompt or environment variable is needed any more, and no
  administrator rights.
- `data/toolchain.json` (in the signed kit) pins every download by URL, size and SHA-256. LLVM is a release asset of
  this project, `Tekken5NativeRecomp-build-tools-llvm-23.1.4.zip`: the official installer's own files, cut down to
  what the build uses (`tools/make_toolchain.py`, reproducible). CMake and Ninja are their official zips. Microsoft's
  files come straight from Microsoft's servers, after the player accepts Microsoft's licence (window, or
  `--accept-microsoft-license`); MSI packages are unpacked with `msiexec /a`.
- Downloads resume after an interruption, are checked against their SHA-256 (a damaged one is downloaded again),
  and are unpacked into `toolchain/` only after the result is checked; an unfinished or damaged tool is prepared
  again. Free space is checked first, and the window shows what will be downloaded and how much space it needs.
- Exact tools already on the PC (same files, by SHA-256) are used and nothing is downloaded.
- The build runs with a clean environment and a CMake toolchain file: clang takes Microsoft's headers and libraries
  from the chosen folders, with `-fms-compatibility-version=19.44.35229`. The generated `tekken5.exe` is
  byte-identical to the one of 0.0.1 with the same disc.
- Microsoft's C++ runtime (`msvcp140.dll`, `msvcp140_atomic_wait.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`)
  is copied next to the generated game, so a Windows without the Visual C++ Redistributable runs it.
- An update whose kit and tools are the same as the version in use (only the launcher changed) carries the
  generated game over instead of compiling it again.
- New diagnostic report (button, or `--diagnostics <file>`) without personal data; `--tools` shows what is
  missing. Every new message in English, Spanish, French, German and Italian.
- A newer package extracted by hand over an install becomes the version in use (the way from 0.0.1 on a PC that no
  longer has the build tools).
- RecompLauncher: a required tick for Microsoft's licence in the setup screen; the tools go to the data folder's
  `cache`.
- Updating from 0.0.1: its updater builds 0.0.2 with the tools 0.0.1 required (see README, Updating from 0.0.1).

### RecompLauncher
- `recomplauncher.json` in every release, at the top of the zip: RecompLauncher checks the player's disc image
  (serial SCES-53202, Redump size and CRC32), runs the local generation as its setup step, starts the game, and shows
  language, video mode, aspect ratio, display, resolution, scaling, sharpening, FXAA, frame pacing, volume, rumble,
  fast start and the performance monitor on the game's page.
- Under RecompLauncher (`RECOMPLAUNCHER=1`) the launcher's own updater is off; with `RECOMPLAUNCHER_DATA`, the
  player's files and the generation cache go to that folder. Without them nothing changes.
- New launcher options: `--iso=<file>`; `--progress` for a windowless setup step (progress lines, "Already built",
  `wrong-input game` for a wrong disc image); `--play` exits with 4 when the game isn't generated yet.
- Language setting "auto": the language of Windows every time.
- The package is now named `Tekken5NativeRecomp-v<version>-Windows-x64.zip`.

## [0.0.1] — Technical Preview — 2026-12-18

First public release.

### Launcher
- New `Tekken5Launcher.exe` (.NET Framework 4.8): disc image, language, game settings, generation, updates.
- Fully translated into English, Spanish, French, German and Italian; the language of Windows is used on first
  start, the choice is saved in `user/launcher.ini`.
- Tekken 5 starts in the chosen language through the console language setting, the game's own mechanism. Tekken 5
  PAL does not store a language on the memory card (two saves made in French and Italian with the same inputs are
  byte-identical), so the launcher's choice always applies and saves are not changed.
- Scales with the Windows display scale (tested at 300 %); every translated text fits its control.

### Updater
- Checks GitHub Releases at start-up (can be turned off), compares versions with SemVer 2.0, Stable and Preview
  channels.
- Downloads with resume, verifies an ECDSA P-256 signed manifest, the package SHA-256, a signed file list and every
  file's SHA-256; refuses unexpected files.
- Transactional install in a separate folder, atomic switch, previous version kept and restorable; a failed
  install leaves the version in use untouched. Saves, settings, language, disc path and graphics options live in
  `user/` and are never touched.
- Works offline. Runs only verified files. A failed unpack leaves nothing behind.

### Local generation
- The game is built on the player's PC from the player's own disc: whole-disc SHA-256, extraction of the program
  (`t5disc extract`), VU1 microprograms put back together from the disc (`t5disc vu` with `data/vu1_recipe.txt`,
  offsets and hashes only), translation (`eerecomp`, `vurecomp`), check of the translated code against the
  release's hashes, then CMake and Ninja with clang.
- IronGS 0.2.0 can be linked prebuilt (`-DT5_IRONGS_PREBUILT`), as the release kit does.
- Reproducible: paths are recorded as `.` (`-ffile-prefix-map`) and the link has no time stamp (`/Brepro`), so the
  same release, disc and clang give the same `tekken5.exe` in any folder (checked in two installs).
- `tools/build_tools.py` builds the release's `t5disc`, `eerecomp` and `vurecomp` the same way: the files in a
  release can be rebuilt from its tag and compared.

### Game host
- The settings menu (F1) and the error messages are translated into the five languages.
- Kept from the RC1: IronGS 0.2.0, SSE2/SSE4.1/AVX2 translated code with automatic choice, PAL 50, PAL 60 and
  525p, automatic native widescreen, clean fast start without StarBlade output, clock, pacer and optimisations,
  graphics settings and filters.
