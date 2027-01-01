# Tekken 5 Native Recomp v1.0.0 for Linux x86-64 (preview.1)

A **preview** of v1.0.0 for Linux. These are native Linux programs: **no Wine, no Proton**.
You need your own Tekken 5 disc as an `.iso` image: PAL (SCES-53202) or NTSC-U (SLUS-21059). The package contains nothing of the game.

## Requirements

- Linux x86-64 with glibc 2.38 or later (SteamOS 3.6+, Ubuntu 24.04+, Fedora 39+, Arch).
- An x86-64 processor (SSE2; SSE4.1 and AVX2 are used when present).
- A graphics card with **Vulkan 1.2** and its driver (Mesa RADV, ANV or NVIDIA).
- System libraries nearly every distribution already has: `libvulkan.so.1`, `libcrypto.so.3` (OpenSSL 3), and for the window, sound
  and controllers X11 or Wayland, PipeWire/PulseAudio or ALSA.

## Installation

```sh
tar xzf Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1.tar.gz
cd Tekken5NativeRecomp-v1.0.0-Linux-x64-preview.1
cp /path/to/your/Tekken5.iso ISO/
./tekken5.sh
```

- `tekken5.sh` finds the image in `ISO/` and starts its edition's program (`bin/tekken5` PAL or `bin/tekken5us` NTSC-U).
- With no disc, the game's own menu opens on the file list: choose it with a controller or the keyboard.
- `./tekken5.sh --iso /path/to/disc.iso` uses that disc from now on; `./tekken5.sh pal` or `./tekken5.sh us` choose the edition.
- `./tekken5.sh --setup` opens the game's menu first (picture, sound, controls, cheats, memory card).
- `./tekken5.sh --install-desktop` adds the game to the applications menu.

## Data and logs

- Saves, settings and logs stay in `user/` inside the game folder (`user/pal`, `user/ntsc-u`), or in
  `~/.local/share/Tekken5NativeRecomp` if the folder cannot be written. The memory card file is the same as on Windows.
- **Automatic diagnostic log**: `user/registros/launcher.log` (system, GPU, libraries) and `user/<edition>/registros/sistema.log` (the game).
  `./tekken5.sh --diagnostics` prints it. Attach both when reporting a problem.

## Not in preview.1

The graphical launcher (the Windows one is WPF: the game's own menu is used instead), the online room (IronNet is inside the game, but the
room was opened by the launcher), IronNet Rollback, automatic updates, the benchmark, and PGO. DirectX does not exist on Linux: Vulkan only.

Licenses in `LICENSE`, `NOTICE` and `licenses/`. Tekken 5 belongs to Bandai Namco; this project is not affiliated with Bandai Namco.

## Community testing

This build **has not been run on a real Linux PC or Steam Deck**: it was built on Windows (WSL2). If you try it, open a GitHub issue
with your distribution or SteamOS version, your GPU, what worked (start-up, picture, sound, controller, fights, save and load, quitting)
and the two files `./tekken5.sh --diagnostics` names.
