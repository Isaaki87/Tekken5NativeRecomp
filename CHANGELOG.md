# Changelog

All notable changes. Versions follow [Semantic Versioning](https://semver.org/).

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
