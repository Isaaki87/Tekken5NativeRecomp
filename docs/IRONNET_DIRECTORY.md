# IronNet Directory: hosting a meeting server

`ironnet-directory.exe` introduces Tekken 5 Native Recomp players who are not on the same local network. It is optional and anybody can run one.

## What it does and what it does not

- It keeps a list of who is connected, the public rooms and who wants a quick match, and tells two players where each other is. The match itself goes
  straight from one PC to the other; the server never sees it. If the server stops, the matches being played go on.
- It contains nothing of the game and needs no disc.
- Everything is in memory. It writes one file, its own key. It prints one line a minute with totals, never nicknames or addresses.
- **It does see** the IP address, nickname, edition and version of whoever is connected, and the key of public rooms and quick matches. It never has the
  key of a private room. Whoever hosts one should say so to their players and follow the law of their country about such data.
- It does not pass the match on for players whose routers do not let them connect directly. That is not done yet.

## Running it

Windows 10 or 11, 64 bits. One UDP port (5310) has to reach the computer.

    ironnet-directory.exe --name meet.example.org

The first time it makes `ironnet-directory.key` beside it. **Keep a copy and keep it secret**: with another key the line below changes, and every player has
to paste it again. It prints the line for the players, `meet.example.org:5310/` and a key. Each one pastes it once in Online, More options, Meeting service.
The key in the line is how the game knows that it speaks with this server and not with another one in its place.

| Option | Meaning |
| --- | --- |
| `--name HOST` | name or address in the line for the players |
| `--port N` | UDP port, 5310 |
| `--key FILE` | who this server is |
| `--max N` | players at once, 2000 |
| `--per-address N` | players at once from one address, 8 |
| `--words FILE` | nicknames with any of these words are not shown |
| `--local` | only this computer (127.0.0.1), to try it |

## Protection

- Nothing is kept, and no cryptography is done, for an address that has not answered back first. The answer to a stranger is smaller than the question, so it
  cannot be used against others.
- Limits for each address, for each player, for new connections and for the whole server.
- Each player is known by a key made on their PC, without an account. The short mark beside a name tells two with the same nickname apart.
- Nobody can take over somebody else's room, and a private room is not in the list.

A flood bigger than the computer's own line is for the hosting company to stop.
