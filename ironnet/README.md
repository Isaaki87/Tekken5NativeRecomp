# IronNet

Online matches for two players of a recompiled console game: both computers run the whole game with the same buttons, and only the buttons travel. It is one
library for every game. It knows nothing of any of them: no memory address, mode, language or picture of a game is in this folder.

## Parts

Each folder only uses those above it.

| Folder | What it is |
| --- | --- |
| `core/` | Words in common: buttons, who a player is (title, edition, program, disc), what a computer can do, clean text |
| `transport/` | UDP by IPv4 and IPv6, the closed channel (Noise NNpsk0), routers that open by themselves |
| `directory/` | Invitations, the local network, the client of the meeting server and its language |
| `sync/` | `plan`: which method and how much delay. `timeline`: rollback, without knowing of any game. `meter`: what this computer can do, up to the picture on the screen |
| `session/` | The match: greeting, measuring the line, agreeing, buttons, comparing both consoles, changing between fights |
| `link/` | The session on a real line, straight or through the server, with its own thread |
| `server/` | IronNet Directory, for Windows and Linux. It uses `core`, `transport` and `directory` only |
| `tests/` | All of it on a network of paper, without a game |

CMake makes two libraries: `ironnet_base` (what the server needs) and `ironnet` (with the session and the link, for a game).

## Adding a game

1. Its number in `Title` (`core/types.hpp`). There are already numbers for Tekken 5, Tekken Tag Tournament and Tekken 4; only Tekken 5 uses its own.
   Edition is the region; `engine` and `game` are the program and the disc. Two players only meet when all of them are the same.
2. In the game's CMake: `add_subdirectory(<here> ironnet)` and `target_link_libraries(<game> PRIVATE ironnet)`. Point to this folder; do not copy it.
3. An adapter, in the game's own code (Tekken 5's is `host/play/online.cpp`):
   - `Terms`: 16 bytes that IronNet carries without reading. What the room decides and the console reads goes there. `Settings::fits` says whether those
     of a stranger can be played; `Settings::agree`, what two who met by chance play with.
   - Each frame, before it runs: `state_hash()`, `settle()`, `put()`, wait for `ready()`, `take()`.
   - When a fight is on and when it is not, out of the game's memory. The delay or the method may only change when it is not.
4. For rollback, besides, a `Machine` (`sync/timeline.hpp`): keep the whole console, go back to it, put a frame's buttons right, and say whether the game
   had already looked at them. Tekken 5's is `host/play/rollback.cpp`. The game tells `Meter` what each frame, each repeated one and each picture took; until
   there is enough of it, or if it would be seen to jerk, IronNet Adaptive plays by delay. What the player wants goes in `Settings::wish`.

What cannot be taken from one game to another: the addresses, when the game looks at the pads, and the proof that going back leaves the same console.

## One meeting server for several games

The same server serves all of them at once. Players and rooms are kept apart by title, edition and compatible version: a player never sees, or is matched with,
somebody of another game. `--titles 1,3` keeps a server for some games only. See `docs/IRONNET_DIRECTORY.md`.
