# Changelog

All notable changes. Versions follow [Semantic Versioning](https://semver.org/).

## [1.0.0] — 2027-01-01

What has been tested and what has not: see "Known limitations" and "Playing online" in the README. Online play has been tested with two copies of the game on
one PC and simulated lines; not between separate PCs, nor over the real Internet. This version has no public meeting server.

### NTSC-U edition
- The American edition (SLUS-21059) has its own native program, `tekken5us.exe`, beside PAL's. The launcher tells the edition by the disc image; the
  player chooses nothing. Settings, memory card, cheats and captures of NTSC-U are in `user/ntsc-u`; PAL's stay where they were.

### Online: IronNet Delay
- VS battle between two players of the same edition, straight from one PC to the other: no account. A room is opened in the launcher and
  joined from the list of the local network, with an invitation link or with its code. The game's own character and stage selection, handicap and rematch are used.
- **Quick match**: one button. It looks on the local network and, when there is one, in a meeting server, with every disc the player has checked; near
  opponents first, farther ones if it takes long. The line is measured before the fight, which begins by itself; if it is bad, it goes on looking.
- **IronNet Directory** (`ironnet/server/`, `ironnet-directory.exe`): a small meeting server that any community can host; none is needed on a local network. It
  introduces the players and steps aside: the match goes straight from one PC to the other whenever there is a way, and then goes on if the server stops. It keeps everything in
  memory and writes no names or addresses. Public rooms, private ones by invitation (the server never has their key) and quick matches. See
  `docs/IRONNET_DIRECTORY.md`.
- **Nobody opens ports.** With a meeting server both routers are opened at once from inside, by IPv4 or IPv6, also behind an operator's shared address
  (CG-NAT). If no straight way opens in two seconds, the server carries the match, closed from end to end. All of it by itself.
- **Hide my IP address** (Online, More options): the opponent never gets it, nor its player the opponent's; the match goes through the meeting server.
- The meeting server is also for Linux, with its own build, a systemd service and tests (`ironnet/CMakeLists.txt`).
- If another program has the room's usual port, another one is used.
- Invitations that go by a meeting server do not carry the PC's address. Open and public rooms begin by themselves and stay open for the next player.
- On the local network, rooms and players show by themselves (nickname, edition, version, ping, free or not) while the Online page is open. An open
  room is entered with one click; a private one only says that it is there. Nothing is sent before the player accepts it the first time.
- Invitation links (`t5ironnet://join/...`) open the launcher, which always asks before entering. The code is still there as a backup.
- Each session leaves a record by itself on both computers, without names, addresses or codes; `tools/ironnet_compare.py` compares the two.
- Encrypted and authenticated (Noise NNpsk0 with X25519, AES-256-GCM and SHA-256 from Windows' own library). Who has not got the code gets no answer.
- The input delay is measured (1 to 8 frames) or chosen by hand, the same for both. F1 shows ping, stability and delay. If the line changes, it is
  adjusted in the selection between two fights, in the same frame for both, and never during one.
- Nobody can stop a fight: START does nothing while a round is played. It still skips presentations and replays and chooses clothes in the selection.
- Every fighter is open, Devil Jin included, whatever each player has unlocked offline. The saves are not read for it, nor changed.
- Each player keeps their own graphics API, internal resolution, window, output size, filters, "fill the window" and language of the messages. What the
  game itself reads (its language, 4:3 or 16:9) is the room's.
- The memory card is not read or written, cheats are off and their file is not read, and any mode other than VS battle ends the match for both. The
  two consoles are compared every frame; a difference, another version, another edition or a lost line end it with its reason.
- IronNet is now one library for any game (`ironnet/`, with its own guide and tests). One meeting server can serve several games and keeps them apart.
- This version does not play with earlier development ones: what travels has changed.

### Online: IronNet Rollback and Adaptive (experimental)
- Delay is still the way of playing unless **both** players choose another one in Online, More options.
- **Rollback**: less delay. Buttons that come a frame late are usually put in their place before the game looks at them, without running anything again. When the
  game had already looked, or they come later, up to two frames (three, if the first had been looked at) run again: then the picture comes later and may be seen to jerk.
  Repeated frames are not heard or shown, and both consoles are compared with sure buttons only.
- **Adaptive**: begins by delay and measures the whole way to the screen on both computers: processor, drawing, graphics card, late pictures and how often the
  game looks too soon. It changes, between two fights, only if no more than two jerks a minute would be seen on the slower one. If not, it stays with delay.

### Engine
- The four VU0 programs of the game are compiled, in SSE2, SSE4.1 and AVX2, exact as the interpreter, which stays for anything else.
- Playing offline does not run any of this.
- The game's memory has a fixed address. If another program has taken it, the game starts again by itself, three times at most; if it still cannot, it says why in the
  player's language instead of closing without a word.

### Speed
- The console's registers keep their place in memory whatever else the program has (`host/play/layout.cpp`), so that
  adding code elsewhere does not leave them across two cache lines, which cost NTSC-U 3.6 % more work per frame in a development build.

### Diagnostics
- `--memory-log <file>`: where the memory of the program is, once a second. Nothing of it exists without the option.

### Launcher
- New look and structure: a main menu, pages that open one from another, and a folder for its pictures (`docs/TEMAS_LAUNCHER.md`). No scroll bars at
  1280 x 720 or more.
- IronAdvisor and IronCheats are called Benchmark and Cheats in the menus. Their files and names inside are the same.
- An edition used for the first time starts with the picture, sound and button settings of the other one.
- A disc image of any other game or edition is named and refused, and the one in use stays.
- While the game runs the launcher has no window, pictures or timers.
- **Advanced options** (Settings, System) shows the technical settings: graphics technology, picture sync, sound delay, processor mode, technical log and the connection by
  hand. They are out of sight otherwise, unless one has been changed. Texts without jargon, in the launcher and in the game's own menu.
- The main menu shows the Tekken 5 logo (Bandai Namco Entertainment's; see `NOTICE`).
- The Online page says that there is no public server when none has been set.
- README and installation guide in the five languages, in the repository and in the package.
- The notice says what this is, in the five languages: an independent project by fans, and the two editions it supports.

### Picture
- Progressive 525p, 60 Hz, is how both editions start, with the settings of earlier versions too. PAL therefore runs at 60 Hz instead of 50. The
  interlaced modes are still in the settings for whoever asks for them.
- Burning Temple: the heat haze covers the whole picture. It stopped at the middle row, and in the progressive mode that showed as a cut across the
  screen. Both editions, the three graphics APIs; no other stage changes.

### Speed
- Both programs are compiled with a profile of the game itself (`docs/PGO.md`): about a tenth less work for the main thread, with the same pictures,
  sound and state. The programs are larger for it.
- PAL: five more graphics microprograms of Tekken 5 run as native code instead of being interpreted, with the same result bit for bit. Two rare ones
  stay in the interpreter.

## [0.2.0] — Technical Preview — 2026-12-25

### Four more games of the disc
- **Arcade History**: the arcade versions of Tekken 1, Tekken 2 and Tekken 3, and **Devil Within**, with their own programs translated to native
  code like Tekken 5's. They are entered from Tekken 5's menu and come back to it as on the console: START and SELECT in the arcade games, "Return to
  mode select" in Devil Within. They use the same memory card.
- Devil Within walks with the controller's left stick, as on the console. Without a controller, the keyboard's directions do it.
- Tekken 3's pictures no longer wait for the graphics card hundreds of times a frame.
- StarBlade is not in this version: choosing it says so and Tekken 5 starts again.

### Renderer
- Fewer waits between the processor and the graphics card, and less work on the card, with the same picture. Of note on cards without ordered pixel
  access (AMD's before RDNA, among others).
- Shaders made for one kind of drawing are compiled apart, in another process, on AMD's Windows driver. If the driver fails with one, the game goes on
  with the general shader, which draws the same, and does not try that one again. This is aimed at the crash some players had in the first fights with
  Vulkan on Radeon cards; it has been tested in the laboratory with provoked failures, not yet on those cards.
- The last column of some 2D pieces was read from the wrong side of their picture: a thin vertical line in the films of the arcade games, and one level
  of colour in a few columns of Tekken 5's glow. The coordinate is now the console's. In the heat haze of Burning Temple about 1 % of the pixels
  change slightly with it.
- The package also carries the list of shaders the game asks for with Vulkan, so they are prepared when the game starts and not in the first fight; and
  an update brings its own shaders to an installation that already has some.
- **Bilinear** is the scaling of new installations. FSR 1 and Lanczos stay in the settings, and an installation that already had FSR 1 keeps it.

### Launcher
- New window: everything can be set without starting the game, with the mouse, the keyboard or a controller. It finds the disc image by itself.
- **IronAdvisor**: plays the same seconds of a fight with Vulkan, DirectX 12 and DirectX 11, each in its own process, measures them and recommends API,
  resolution and scaling for this PC. It takes 30 to 90 seconds, changes nothing without your yes, and can be skipped or repeated.
- Copies of the memory card can be made and restored.

### IronCheats
- They act in Tekken 5 only: in the other four games the cheats have no effect.

### Updating from 0.1.0
- Saves, settings, language and disc path are kept, and 0.1.0 stays as the version to restore.

## [0.1.0] — Technical Preview — 2026-12-23

### Renderer: IronGS Core 0.1.0
- Vulkan, Direct3D 12 and Direct3D 11 (feature level 11_0 is enough), with the same picture on the three. The automatic choice
  prefers them in that order; the F1 menu (Image, Graphics API) asks for one by name, and then it is that one or a clear error.
- Memory no longer grows for as long as you play: the timers the game frees are freed, and the renderer keeps a bounded list.
- Internal resolution x1.25, x1.5 and x1.75 besides the whole steps. Less memory than 0.0.2.
- The package carries the renderer's own Direct3D shaders already compiled for x1 to x2 and x3, so the first fights do not wait for
  the compiler. They hold nothing of the game; a file that does not match or is damaged is compiled again. Vulkan compiles its own
  on the first session, as its driver needs.
- `dxcompiler.dll` (Microsoft's DirectX Shader Compiler) comes beside the game, for Direct3D 12.
- Optional measurements of the renderer (System page), written to `user/logs`.

### IronCheats
- F1, IronCheats / Cheats: damage multiplier, infinite health and one-hit KO for each player, infinite time, all fighters and
  fight money. All of it is off unless turned on, and then the game is exactly the original.
- SaveGuard: from the moment a cheat is used, what the game saves in that session does not reach the memory card. The indicator on
  the screen, the first row of the cheats page and a message on leaving the game say so. A permanent change copies the card first,
  and any copy can be restored.

### Sound
- Voice lines such as "Get ready for the next battle!" are no longer missed. The sound chip's "voice ended" flag is cleared as soon
  as a voice is started, as on the console: the game took new sounds for finished, never freed their channels and ran out of them.
  Versions 0.0.1 and 0.0.2 have the fault too.

### Launcher
- An icon of its own.

### Updating from 0.0.2
- Saves, settings, language and disc path are kept, and 0.0.2 stays as the version to restore. 0.0.2 ignores the new settings.
- 0.0.1's updater does not offer this version (`min_upgrade_from`): extract the package over the 0.0.1 folder.

### Not in this version
- Devil Within and Arcade History (Tekken 1, 2, 3 and StarBlade) are not available yet: choosing them closes the game with a message,
  and the memory card is kept. They are planned for a later update.

## [0.0.2] — Technical Preview — 2026-12-19

### The game comes built
- The release package carries `tekken5.exe` already built, with the Visual C++ runtime DLLs it needs: choose your
  disc image and press PLAY. Nothing is compiled on the player's PC and no build tools are downloaded (no LLVM,
  MSVC, Windows SDK, CMake or Ninja). Package about 32 MB.
- The game is the same file the certified local generation produces from the reference disc (SHA-256
  `cc842e169ae5ebc38c4554e2aaf7a2c9d1a65de02cadda295cbc5b419b70dcb7`): same engine, IronGS 0.2.0, EE, VU0, VU1,
  SIMD variants, clock and performance as 0.0.1.
- The launcher checks the whole disc image once (SHA-256 of the reference dump) and remembers it; `--prepare`
  does it from the command line and is RecompLauncher's setup step.
- `files.json` signs `tekken5.exe` like every other file, and `release.json` says `"prebuilt": true`. Updates
  between built packages never regenerate anything; saves, settings, language and disc path are kept.
- New diagnostic report (button, or `--diagnostics <file>`) without personal data. Every new message in English,
  Spanish, French, German and Italian.
- Updating from 0.0.1: 0.0.1's updater does not offer 0.0.2 (`min_upgrade_from`); extract the 0.0.2 package over
  the 0.0.1 folder (README, "Updating from 0.0.1"). The extracted version becomes the one in use, 0.0.1 is kept as
  the version to restore, and the `user` folder is untouched.
- `tools/make_release.py --game <dir>` puts a built package together; the check for game data in the package also
  ignores counting tables (0 1 2 3 ..), which compilers and Microsoft's runtime contain as well.
- The local generation from the player's disc (with build tools the launcher prepares itself) stays in the code for
  packages that carry the build kit; no 0.0.2 package uses it.

### RecompLauncher
- `recomplauncher.json` in every release, at the top of the zip: RecompLauncher checks the player's disc image
  (serial SCES-53202, Redump size and CRC32), runs the disc check as its setup step, starts the game, and shows
  language, video mode, aspect ratio, display, resolution, scaling, sharpening, FXAA, frame pacing, volume, rumble,
  fast start and the performance monitor on the game's page.
- Under RecompLauncher (`RECOMPLAUNCHER=1`) the launcher's own updater is off; with `RECOMPLAUNCHER_DATA`, the
  player's files go to that folder. Without them nothing changes.
- New launcher options: `--iso=<file>`; `--prepare`; `--progress` for a windowless setup step (progress lines,
  `wrong-input game` for a wrong disc image); `--play` exits with 4 when the disc isn't checked.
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
