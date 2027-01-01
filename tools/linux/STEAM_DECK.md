# Steam Deck / Steam (Linux) · Tekken 5 Native Recomp preview.1

> **Not yet tested on a real Steam Deck or a real Linux PC.** Built in WSL2 (Ubuntu 24.04); only a short start-up was seen there, with software Vulkan. Community reports decide what gets fixed.
> **Sin probar todavía en una Steam Deck ni en un PC Linux real.** Compilado en WSL2; allí solo se vio un arranque corto con Vulkan por software. Los informes de la comunidad deciden qué se corrige.

## Install (Desktop Mode)

1. In Desktop Mode, download the `.tar.gz`, right-click → *Extract Here* (or `tar xzf …` in Konsole), for example into `~/Games/`.
2. Copy your own Tekken 5 `.iso` into the `ISO` folder.
3. Steam → *Games* → *Add a Non-Steam Game to My Library* → *Browse* → choose `tekken5.sh` in the game folder → *Add Selected Programs*.
4. Optional: in the game's *Properties*, rename it to "Tekken 5 Native Recomp". **Do not** choose a Proton version under *Compatibility*:
   this is a native program.

## Play (Game Mode)

- It starts in full screen at the screen's own resolution (1280 × 800 on Steam Deck). Internal resolution 2x by default.
- The controller works as the PS2 pad (Steam Input "Gamepad" layout). The game's menu opens with the controller.
- Output 720p, 900p and 1080p (docked) are in the game's menu, with the internal resolution apart from them.
- Progressive 525p by default; PAL 50 Hz, PAL 60 Hz and NTSC in the menu.
- Saves stay in the game folder, in `user/`.

## If something goes wrong

- Black screen: in *Properties* → *Launch Options* write `SDL_VIDEODRIVER=x11 %command%`.
- No sound: `SDL_AUDIO_DRIVER=pulseaudio %command%`.
- Logs: `user/registros/launcher.log` and `user/pal/registros/sistema.log` (or `user/ntsc-u/…`).
  In Konsole, `./tekken5.sh --diagnostics` prints the report.
