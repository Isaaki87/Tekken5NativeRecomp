<p align="center"><img src="docs/assets/readme/native-recomp-header.svg" alt="Tekken 5 Native Recomp: a console program goes through the engine and comes out as a modern native application" width="100%"></p>

<div align="center">

### Recompiled. Optimized. Preserved.

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

<img src="docs/assets/readme/badge-version.svg" alt="Windows x64, stable version 1.0.0" height="26"> <img src="docs/assets/readme/badge-platform.svg" alt="Linux x64, Preview 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-android.svg" alt="Android ARM64, Preview 1 (experimental)" height="26"> <img src="docs/assets/readme/badge-pal.svg" alt="PAL, SCES-53202" height="26"> <img src="docs/assets/readme/badge-ntsc.svg" alt="NTSC-U, SLUS-21059" height="26"> <img src="docs/assets/readme/badge-license.svg" alt="Apache License 2.0" height="26">

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/latest"><img src="docs/assets/readme/download.svg" alt="Download the stable version 1.0.0 for Windows x64" width="420"></a>

**[Download the latest version](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/latest)** · [How to install it](#installation-and-setup) · [Release notes](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md)

<a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.0"><img src="docs/assets/readme/download-linux.svg" alt="Linux x64 Preview 1, experimental: not tested on real hardware yet" width="300"></a> <a href="https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.0"><img src="docs/assets/readme/download-android.svg" alt="Android ARM64 Preview 1, experimental: not run on any Android device yet" width="300"></a>

**Windows x64 is the stable version and the main download.** Linux Preview 1 is experimental and has not been run on real hardware yet: [read this first](#linux-preview-1-experimental). Android ARM64 Preview 1 is experimental and **has not been run on any Android device yet**: [read this first](#android-arm64-preview-1-experimental).

</div>

Tekken 5 Native Recomp turns the PlayStation 2 program of Tekken 5 into a native Windows application. **Two editions, built-in cheats, online play and one launcher for everything**, on an engine made for this work.

It is not an emulator and it is not a remake: the game's own program has been translated, ahead of time, into code that your processor runs directly.

> [!IMPORTANT]
> **You need your own copy of the game.** The package has the launcher, the engine and the translated programs. It has no disc image, models, textures, sounds, films, stages or BIOS: all of that is read from your disc image while you play.

*An independent project by fans. Not affiliated with, endorsed by or supported by Bandai Namco Entertainment or Sony Interactive Entertainment.*

## Contents

- **What it offers:** [Dual Edition](#dual-edition-two-versions-one-experience) · [IronCheats](#ironcheats-play-your-way) · [IronNet](#ironnet-a-new-multiplayer-dimension) · [How to play online](#how-to-play-online) · [Integrated Launcher](#integrated-launcher-everything-in-one-place) · [Original content](#original-content-preserved) · [What's new](#whats-new-in-100)
- **Install and play:** [Platforms and requirements](#platforms-and-requirements) · [Linux Preview](#linux-preview-1-experimental) · [Android Preview](#android-arm64-preview-1-experimental) · [Installation](#installation-and-setup) · [Updating](#updating-from-earlier-versions) · [Picture and controls](#picture-settings-and-controls) · [Troubleshooting](#troubleshooting) · [Known limitations](#known-limitations)
- **How it is made:** [Engineering](#the-engineering-inside) · [Performance](#performance-and-compatibility) · [Building](#building-from-source) · [Licences and legal notice](#licences-credits-and-legal-notice)

## Dual Edition: two versions, one experience

<p align="center"><img src="docs/assets/readme/dual-edition.svg" alt="Two discs, PAL and NTSC-U, follow their own routes and meet on one Native Recomp platform" width="100%"></p>

The European and the American editions of the game, **both in a single download**. There is nothing else to choose or to fetch: give the launcher your disc and it knows which one it is.

| | PAL (Europe) | NTSC-U (America) |
|---|---|---|
| Disc | SCES-53202 | SLUS-21059 |
| Native program | `tekken5.exe` | `tekken5us.exe` |
| Video modes | Progressive 60 Hz, PAL 60 Hz, PAL 50 Hz | Progressive 60 Hz, NTSC 60 Hz |
| Your saves and settings | `user` | `user/ntsc-u` |

- **A native program for each edition**, not one patched to look like the other.
- **Separate settings and memory cards.** You can use both editions in the same installation, and neither touches the other's saves.
- **Progressive picture by default** in both. The original modes stay in the settings.

The [exact disc images](#platforms-and-requirements) are listed below. Other regions and versions are refused, and the launcher says why.

## IronCheats: play your way

<p align="center"><img src="docs/assets/readme/ironcheats.svg" alt="A control panel joined to a shield that keeps a memory card safe" width="100%"></p>

Cheats made for this game, inside the product: no outside tools. They are in the launcher and in the menu that F1 opens while you play.

- **Infinite health**, for player 1, player 2 or both.
- **Damage multiplier** for each player, from a tenth up to ten times.
- **One-hit KO** for each player.
- **Infinite time**: the clock of the round stops, and the game's speed does not change.
- **Money and hidden fighters**, from the F1 menu. Devil Jin is the exception: offline, he still has to be earned in the game.

**Your saves are protected.** From the moment a cheat acts, whatever the game saves in that session stays away from your memory card, and the screen says so. Close the game and your card is as it was. If you want to keep money or fighters for good, choose the permanent change: it is allowed only in a session without combat cheats, and it makes a checked copy of your card first. You can go back to any copy.

Everything is off until you turn it on. Cheats act in Tekken 5 only, not in Arcade History or Devil Within, and never online.

## IronNet: a new multiplayer dimension

<p align="center"><img src="docs/assets/readme/ironnet.svg" alt="Two computers exchange the players' buttons and keep the same time" width="100%"></p>

Fight another person, each on their own PC. **No account is needed.**

### How to play online

**Before you start, both of you need:**

- The Windows version, **1.0.0 or later, and the same one**. Version 0.2.0 and earlier ones do not have online play, and neither do the Linux and Android previews.
- The **same edition** of the game: both PAL or both NTSC-U.
- The game already working on your own: if you can press Play and fight, you are ready.

**In the same house, or on the same network**

1. Both of you open the launcher and go to **Online**.
2. The first time, it explains what the other player will see. Choose **Only look**. If Windows asks for permission, allow it for private networks only.
3. Both of you press **Quick match**. The fight begins by itself.

**Each in their own house**

1. You need a *meeting service*: the place on the Internet where the two PCs find each other. The project does not have a public one today; a community of players can give you its line of text.
2. Both of you open **Online**, **More options**, **Meeting service**, and paste the same line.
3. Press **Quick match** to play against anybody, or follow the next steps to play against a friend.

**To invite a friend**

1. Press **Create a room**.
2. Press **Copy** next to **Invitation link** and send it to your friend in a private message.
3. Your friend goes to **Online**, **Join with an invitation**, and pastes it. If the match does not begin by itself, press **Start the match**.

**During the match**

- Choose your fighter as always. All of them are open online, even those you have not unlocked.
- Nobody can pause in the middle of a fight. For a rematch, just go on in VS battle.
- To leave, press Esc twice, or hold Select and Start on the controller.
- Your saved game is not touched, and cheats are off.

> [!WARNING]
> **Online play is still being tested.** We have only tried it with two copies of the game on one PC, not between two houses. It may fail or not connect.
>
> **Play with people you trust.** The two PCs usually connect directly, so your opponent can see your IP address. With a meeting service you can avoid it in Online, More options, **Hide my IP address**.

Do you want to host a meeting service for your community? [Here is how](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/IRONNET_DIRECTORY.md).

### Which mode to choose

**If you are not sure, change nothing:** the launcher already uses the recommended one. The others are in Online, More options, and both of you have to choose the same one.

<p align="center"><img src="docs/assets/readme/ironnet-sync.svg" alt="Delay waits for each button; Rollback goes back and repeats two frames when one comes late; Adaptive changes method only between two fights" width="100%"></p>

- **Delay (recommended).** The steadiest picture. It adapts to your connection by itself.
- **Rollback (experimental).** Your buttons answer sooner, but the picture may jerk.
- **Adaptive (experimental).** Begins with Delay and may change to Rollback between two fights, never during one.

## Integrated Launcher: everything in one place

<p align="center"><img src="docs/assets/readme/integrated-launcher.svg" alt="A central play button joined to the disc, the picture, the benchmark, the protection, the network, the memory card, the updates and the settings" width="100%"></p>

You do not need to know anything technical to play. The launcher comes with the game, speaks **five languages** and works with a **controller, keyboard or mouse**.

- **Your discs**: it finds them, checks them and recognises the edition.
- **Your picture**: video mode, aspect ratio, scaling, and internal and output resolution, each on its own.
- **IronAdvisor**: the *Benchmark* page measures your PC and recommends settings.
- **IronCheats and IronNet**: each has its page.
- **Your saves**: copies of the memory card, and a way back to any of them.
- **Updates**: installed from the launcher, and with *Restore version* to return to the one you had.
- **If something goes wrong**: a diagnostic report without your name, your PC's name or your saves.

What only an expert would change is in **Advanced options**, out of the way until you ask for it.

## Original content, preserved

<p align="center"><img src="docs/assets/readme/original-content.svg" alt="Five glass capsules keep the games of the disc: 1, 2, 3, 5 and DW" width="100%"></p>

Everything comes from the same disc and runs natively: **Tekken 5**, **Devil Within**, and **Arcade History** with the arcade versions of **Tekken 1, Tekken 2 and Tekken 3**.

The aim is to keep the original experience, not to replace it with our own version of the rules. The fighters, the timing, the computer's decisions and the music are the work of the original program.

These modes have been opened and played in our tests, but not every route has been completed from beginning to end in each edition. **StarBlade** is not available: if you choose it, the game says so and Tekken 5 starts again.

## What's new in 1.0.0

- **The NTSC-U edition**, with its own native program.
- **IronNet**, with quick match, rooms and invitations.
- **Progressive 60 Hz by default** in both editions.
- **New launcher**, with the technical settings out of the way.
- **About a tenth less work** for the main thread of the processor, measured on the test PC, with the same picture and sound.
- **Burning Temple**: the heat haze covers the whole picture, without a cut across the middle.
- **More reliable start**: if another program has taken the memory the game needs, it tries again by itself and, if it cannot start, tells you why.

Everything is in the [full list of changes](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/CHANGELOG.md).

## Platforms and requirements

**Windows x64** is the stable platform. A first [Linux Preview](#linux-preview-1-experimental) and a first [Android Preview](#android-arm64-preview-1-experimental), both experimental, are in the same release.

| | |
|---|---|
| System | Windows 10 (version 1903 or later) or Windows 11, 64-bit |
| Processor | 64-bit with SSE2; 4 cores or more recommended. SSE4.1 and AVX2 are used when present |
| Graphics card | Vulkan 1.2, DirectX 12 or DirectX 11 (feature level 11_0), with an up-to-date driver |
| Memory | 8 GB recommended; the game used between 440 and 830 MB in our tests |
| Disk | About 1.5 GB free for two installed versions, plus your disc image (4.1 to 4.5 GB) |
| Internet | Only to download the game, to update it and to play over the Internet |

There is nothing else to install, and administrator rights are not needed. These requirements come from what the program uses: speed on modest PCs has not been measured.

Your disc image has to be complete and unmodified. This is the SHA-256 of each edition:

| Edition | SHA-256 of the image |
|---|---|
| PAL, SCES-53202 | `aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce` |
| NTSC-U, SLUS-21059 | `a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc` |

### Linux Preview 1 (experimental)

> [!WARNING]
> **Experimental preview, not certified.** It was built on Windows (WSL2) and has **not been run yet on a real Linux PC or a Steam Deck**. It does not replace the Windows version, which is still the stable one and the main download.

Download `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.AppImage` (recommended) or `Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz`, each with its `.sha256`, from the [v1.0.0 release](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.0). These are native Linux programs: no Wine and no Proton.

| | |
|---|---|
| System | Linux x86-64 with glibc 2.38 or later: SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch |
| Graphics card | Vulkan 1.2 with its driver (Mesa RADV or ANV, NVIDIA). There is no DirectX on Linux |
| Libraries | X11 or Wayland, PipeWire, PulseAudio or ALSA. `libvulkan.so.1` and `libcrypto.so.3` (OpenSSL 3) come from the system; the AppImage carries both only as a fallback. FUSE is optional: the AppImage also runs extracted (`--appimage-extract`, or `APPIMAGE_EXTRACT_AND_RUN=1`) |

1. AppImage: make it executable (`chmod +x`) and put your own disc image next to it. tar.gz: extract it, for example into `~/Games`, and copy your own disc image into its `ISO` folder.
2. Run the AppImage, or `./tekken5.sh`. It recognises the edition of the disc and starts in full screen at the screen's resolution (1280 x 800 on Steam Deck). With no disc, the game's own menu opens on the file list.
3. On Steam Deck: in Desktop Mode, Steam, *Add a Non-Steam Game*, the AppImage (or `tekken5.sh`). Do not choose Proton. The package's `STEAM_DECK.md` has the details.

**Not in this preview:** the graphical launcher (the game's own menu takes its place, with a controller), the online room, IronNet Rollback, automatic updates and the benchmark. It is built without PGO and its speed has not been measured.

**Diagnostic logs and community testing:** run the AppImage with `--diagnostics`, or `./tekken5.sh --diagnostics` in the game folder. It writes `registros/launcher.log` in the data folder (`~/.local/share/Tekken5NativeRecomp` with the AppImage, `user` next to `tekken5.sh`) and names the game's own log, `pal/registros/sistema.log` or `ntsc-u/registros/sistema.log`. Open an [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) with your distribution or SteamOS version, your graphics card, which format you used, what worked (start-up, picture, sound, controller, fights, save and load, quitting) and those two files. Reports from a **Steam Deck** are the most needed.

### Android ARM64 Preview 1 (experimental)

> [!WARNING]
> **Experimental preview, not certified. It has not been run on any Android device yet.** It was built and checked only statically on Windows (WSL2): architecture, alignment, manifest, signature and archive integrity. It does not replace the Windows version, which is still the stable one and the main download.

Download `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` and its `.sha256` from the [v1.0.0 release](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.0). It is one app for both editions, PAL and NTSC-U, with the game translated to native ARM64 code: no PS2 emulator, no Wine, no x86 translation.

| | |
|---|---|
| System | Android 10 (API 29) or later, 64-bit ARM (arm64-v8a) |
| Graphics | **Vulkan 1.2** with timeline semaphores and dual-source blending. Devices whose driver offers only Vulkan 1.1 (some older Adreno 6xx, for example) cannot start it yet; the launcher warns if Vulkan 1.2 is missing |
| Permissions | Vibration only (touch controls). No Internet, no storage permission, no accounts, no ads, no telemetry |

1. Copy the APK to the device and open it; allow *install unknown apps* for your file manager when Android asks.
2. In the launcher, **Choose disc** and pick the image of your own disc with Android's file picker. It can be in internal storage, on a **microSD card** or on a USB drive; it is read where it is, never copied. The edition is recognised by itself, and each edition keeps its own disc, settings and memory card.
3. **Play**. *Picture, sound, controllers and cheats* opens the game's own menu (IronGS picture settings, audio, button mapping, IronCheats).

- **Controllers:** USB, Bluetooth and built-in controllers (Xbox, DualShock 4, DualSense, Android handhelds) through SDL3, with reconnection and two players. With a controller the screen never needs to be touched. Game menu: Menu/Guide button, Back, L3 + R3, or Select + Start for a second.
- **Touch controls (optional):** *Automatic* (default: shown only while no controller is connected), *On* or *Off*. D-pad or analog stick, four buttons, L1/R1, L2/R2, Select, Start and Menu; opacity, size and position can be changed and restored. They are drawn apart from the game's picture and cost nothing when hidden.
- **Not in this preview:** IronNet (it needs OpenSSL for Android; offline only), a Vulkan 1.1 path, hand-written NEON paths (the exact portable path is used; the x86 SSE4.1 and AVX2 variants do not exist on ARM), and PGO. The VU's EFU instructions use Android's maths library, so their results may differ from Windows in the last bit.

**Please test it and send diagnostics.** In the launcher, **Export diagnostics** saves a zip wherever you choose (device, Android and Vulkan versions, settings, controllers seen, the game's logs and any crash report; never the memory cards, the disc or personal data). Open an [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) with your device model, Android version, which edition, what worked (start-up, picture, sound, controller, touch, fights, save and load) and that zip.

**Source:** the branch [`android-preview.1`](https://github.com/Isaaki87/Tekken5NativeRecomp/tree/android-preview.1) (v1.0.0 plus the Linux and Android ports; how to build it in [docs/ANDROID.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/android-preview.1/docs/ANDROID.md)), also as a source zip in the release. The APK is signed with the project's own key, kept private; later Android versions will be signed with the same key and install over this one.

## Installation and setup

1. Download `Tekken5NativeRecomp-v1.0.0-Windows-x64.zip` from [Releases](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/latest). You can check it against `SHA256SUMS.txt`.
2. Extract the whole zip to a folder you can write to, for example `C:\Games\Tekken5NativeRecomp`. Do not use `Program Files`.
3. Open `Tekken5Launcher.exe`.
4. Choose your disc image, or let the launcher look for it. The first time it checks the whole image, which takes some seconds.
5. Press **Play**. Before the first game, **Benchmark** offers to measure your PC and recommend settings. You can skip it.

Your memory card, settings, captures and logs are in the `user` folder, next to the launcher. Nothing is written outside the game's folder, except the invitation links if you turn them on.

Windows may show a warning because the program is not signed with a commercial certificate. Download it only from this page and compare its SHA-256.

With [RecompLauncher](https://recomplauncher.com) you can install and start the PAL edition; there, RecompLauncher takes care of the updates.

## Updating from earlier versions

<p align="center"><img src="docs/assets/readme/updates.svg" alt="An update package, a memory card behind a shield and a way back to the version before" width="100%"></p>

- **From 0.2.0, 0.1.0 or 0.0.2:** open the launcher. It finds this version, checks it and installs it. Your saves, settings, language and disc are kept.
- **From 0.0.1:** download the zip and **extract it over your 0.0.1 folder**. Your `user` folder is kept.
- **Going back:** Updates, *Restore version* returns to the version you had. It stays installed beside the new one.

**Every update is signed.** The launcher checks the signature and every file before using it, and nothing changes until the end: if something fails, your version stays as it was.

Two things change when you update: the picture starts in progressive 60 Hz, and the technical settings are hidden. Both can be changed in the settings. For extra peace of mind, make a copy in Settings, Memory card first.

## Picture settings and controls

- **Internal resolution**: how finely the game is drawn, from x1 (the PlayStation 2's) to x8. It is what most affects the graphics card.
- **Output resolution**: the size of the screen or the window. It is independent of the internal one.
- **Scaling to the display**: Bilinear is the lightest; FSR 1 and Lanczos give sharper edges.
- **Aspect ratio**: 4:3, as the original; 16:9, with the game's own wide view; or fill the screen.
- **Video mode**: progressive 60 Hz is recommended. PAL 50 Hz runs at that mode's original speed, as on the console.

If the game is slow, lower the internal resolution first, then use Bilinear. Burning Temple and Moonlit Wilderness are the heaviest stages. Graphics technology, picture sync, sound delay and processor mode are in Settings, System, **Advanced options**; the automatic choice is right for nearly everybody.

| Key or button | Action |
|---|---|
| W A S D, U I O, J K L, Enter | Directions, buttons and START. Everything can be changed |
| F1, or L3 + R3 on the controller | The game's settings menu |
| F11 or Alt + Enter | Window or full screen |
| F12 | Screenshot, saved in `user/capturas` |
| START + SELECT, in Arcade History | Back to Tekken 5 |

Controllers are recognised when you plug them in, with vibration and for two players.

## Troubleshooting

- **"It is not a supported disc".** The image is of another region, or incomplete. Make it again from your own disc and compare its SHA-256 with the table above.
- **The game does not open.** Update the graphics driver. If it goes on, choose DirectX 11 in Advanced options, Graphics technology.
- **"Another program is using the memory the game needs".** Close screen overlays, recorders and similar tools, and try again.
- **"A file is damaged or has changed".** Extract this version's zip again over its folder. An antivirus may have removed a file.
- **The game is slow or jerky.** Lower the internal resolution, use Bilinear, close other programs and run Benchmark again.
- **The sound breaks up.** Raise the sound delay a little in Advanced options.
- **The picture does not change to 16:9.** Restart the game and look at SCREEN RATIO in the game's own DISPLAY SETTINGS.
- **Nobody appears online.** Check that both of you have the same version, the same edition and the Online page open. In different houses, both need the same meeting service. Allow the game in the Windows firewall, for private networks only.
- **The memory card.** The game keeps a backup copy of its own. Settings, Memory card, lets you go back to an earlier copy.

To report a problem, open an [issue](https://github.com/Isaaki87/Tekken5NativeRecomp/issues) with the file made by Settings, System, *Diagnostic report*.

## Known limitations

- Tested on one desktop PC with Windows 11 (Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER); earlier versions, also on a ROG Ally X. Not certified on Windows 10, on a clean Windows, on Intel graphics or on other AMD cards.
- Online play: not tested between separate PCs or over the real Internet, and there is no public server. Rollback and Adaptive are experimental.
- The cheat that opens the hidden fighters does not open Devil Jin.
- Arcade History and Devil Within: not every route has been completed in each edition. StarBlade is not available.
- There is no progressive 50 Hz mode: the original game does not have one.
- Changing the aspect ratio needs a restart of the game.
- Stable only on Windows. Linux Preview 1 has not been run on real hardware yet. Android ARM64 Preview 1 has not been run on any Android device yet.

## The engineering inside

From here on, this page is for whoever wants to know how it works.

### Native Recomp Engine

<p align="center"><img src="docs/assets/readme/native-recomp-engine.svg" alt="Diagram: the EE, VU0 and VU1 go through recompiled code; the system services through HLE; the interpreter is the fallback; all meet in one engine" width="100%"></p>

Several ways of running the same console, working together in one engine:

- **Exact recompilation** is the main one. The program of the main processor, the Emotion Engine (EE), is translated ahead of time, together with the known programs of its two vector units: the four of VU0 and nearly all of VU1's.
- **Selective HLE** (high-level emulation: doing what a function does instead of running it) is kept for the console's system services. It is used only where the behaviour is understood and checked. **None of the game's own logic is replaced this way in 1.0.0.**
- **The fallback interpreter** runs what has no native version: the console's input and output processor and any vector program that is not in the inventory. Two rare ones of VU1 in PAL are in that case. The result is the same, at a higher cost.

Every change to the engine is compared with the exact version: picture, sound and the state of the console, frame by frame in the tested scenes.

### IronGS

<p align="center"><img src="docs/assets/readme/irongs.svg" alt="One graphics core with three branches: DirectX 11, DirectX 12 and Vulkan" width="100%"></p>

IronGS reproduces the Graphics Synthesizer, the PlayStation 2's graphics chip. It is **one shared core with three outputs**, not three different engines: DirectX 11, DirectX 12 and Vulkan gave the same picture in our comparisons.

- Internal resolution from x1 to x8, with fractional steps (x1.25, x1.5 and x1.75), and output resolution apart.
- Progressive output, without the combing of interlaced video.
- Transfers to the graphics card arranged to avoid waiting for it, and a bounded memory for textures.
- The automatic choice takes the first technology that your card supports.

### Image scaling

<p align="center"><img src="docs/assets/readme/image-scaling.svg" alt="The same emblem drawn with few pixels, with more pixels and with clean edges" width="100%"></p>

| | What it does |
|---|---|
| Internal resolution | The size the game is really drawn at. More resolution is more real detail, and more work |
| Whole steps, x1 to x8 | Each original pixel becomes a whole number of them |
| Fractional steps, x1.25 to x1.75 | Steps in between, for graphics cards that cannot hold x2 |
| Output resolution | The size of your window or screen |
| Scaling filter | Goes from one to the other: Bilinear, FSR 1 (reconstructs edges) or Lanczos |
| Sharpness and FXAA | Optional: one brings out detail, with FSR 1 or Lanczos; the other softens jagged edges |

**IronScaler**, our own reconstruction filter, is a laboratory experiment. It did not reach its quality goals and **is not part of 1.0.0**.

### Multi-SIMD

<p align="center"><img src="docs/assets/readme/multi-simd.svg" alt="One processor with three ways of running: SSE2, SSE4.1 and AVX2, which works with twice the data at a time" width="100%"></p>

Vector instructions do several sums at once. The program carries its code compiled for **SSE2, SSE4.1 and AVX2**, and on starting takes the best one that your processor and Windows support. Older processors can run it, and newer ones make use of what they have. The three give the same result; speed on old processors has not been measured.

### PGO: profile guided optimization

<p align="center"><img src="docs/assets/readme/pgo.svg" alt="Of all the ways through the program, the most used one is lit and goes straight" width="100%"></p>

The game is played on a special build that counts which ways the program takes. The compiler then uses that profile to keep together the code that runs together, favour the frequent ways and save needless jumps. What is calculated does not change. The gain is in the [measurements](#performance-and-compatibility), and the method in [docs/PGO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/PGO.md).

### IronAdvisor

<p align="center"><img src="docs/assets/readme/ironadvisor.svg" alt="A gauge measures the PC and points to one of three options" width="100%"></p>

It is behind the **Benchmark** page. It plays the same seconds of a fight with each graphics technology, measures your PC and recommends technology, resolution and scaling. It takes 30 to 90 seconds and changes nothing without your permission. It is a good starting point, not a promise: a heavier stage may ask for more than what was measured.

### Audio and synchronisation

<p align="center"><img src="docs/assets/readme/audio-sync.svg" alt="Two clocks that agree, with a steady sound wave between them" width="100%"></p>

The console and your PC have different clocks. The engine keeps the game at the original frequency of each mode and has the sound follow it: the playback speed is adjusted by half a per cent at most, and the game's never is. The picture can wait for the screen or not, as you choose, and a short queue absorbs the pauses of the graphics card. This lowers the risk of cuts and uneven motion; no system can rule them out on every PC.

## Performance and compatibility

<p align="center"><img src="docs/assets/readme/performance.svg" alt="Work of the main thread per frame: 5.30, 5.53 and 3.86 milliseconds, of the 16.67 available at 60 Hz" width="100%"></p>

Native code, a lighter renderer and bounded memory leave room to spare on our test PC. The chart is the work of the main thread in a typical frame (median), in milliseconds, against the time there is at 60 Hz. Lower is better.

| Version 1.0.0, at normal speed with sound | Graphics and processor | Work per frame | Late frames |
|---|---|---|---|
| PAL, Survival | DirectX 12, AVX2 | 5.30 ms | 0 of 600 |
| PAL, Time Attack | DirectX 11, SSE2 | 5.53 ms | 0 of 600 |
| NTSC-U, Tekken 1 | Vulkan, AVX2 | 3.86 ms | 0 of 549 |

What PGO alone gained, when it was added (version 1.0.0-dev.2, Vulkan chosen by itself, AVX2, at 60 Hz):

| Scene | Without PGO | With PGO |
|---|---|---|
| PAL, Survival | 6.45 ms | 5.62 ms |
| NTSC-U, a fight | 6.31 ms | 5.41 ms |

**Conditions:** Ryzen 7 5700X3D, NVIDIA RTX 4080 SUPER, Windows 11, internal resolution x1, progressive 60 Hz, in a window, in scenes of about ten seconds. The threads that prepare and draw the picture work apart and are not in these figures.

These numbers describe that PC only. They do not tell how the game runs on handhelds, old PCs or other graphics cards, and we do not claim that it works on all of them. If yours has less power, the internal resolution is the first thing to lower, and **Benchmark** does it for you.

## Building from source

The repository contains no game code. The released programs are built by the maintainer from the maintainer's own discs. The development guide is in [docs/DESARROLLO.md](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/docs/DESARROLLO.md) (in Spanish), and IronNet, the online library, has [its own](https://github.com/Isaaki87/Tekken5NativeRecomp/blob/main/ironnet/README.md).

## Licences, credits and legal notice

The project's own code is under the Apache License 2.0 ([LICENSE](LICENSE)). It is built on ps2-web-recomp (MIT), IronGS Core (Apache-2.0 and MIT) and SDL3 (Zlib), and carries Microsoft's DirectX Shader Compiler and Visual C++ runtime. [NOTICE](NOTICE) lists every component, and its licences are in the version's `licenses` folder. The pictures of this page were drawn for the project and have nothing of the game.

The translated game programs (`tekken5.exe` and `tekken5us.exe`) are derived from the original executables. They are not covered by this project's licence or by any free licence.

The launcher shows the Tekken 5 logo to say which game this is. The logo belongs to Bandai Namco Entertainment, which has neither licensed nor endorsed its use here, and no licence of this project covers it.

Tekken is a trademark and copyrighted work of Bandai Namco Entertainment. PlayStation is a trademark of Sony Interactive Entertainment. This project is not affiliated with or endorsed by either of them. You need your own legally obtained copy of the game.
