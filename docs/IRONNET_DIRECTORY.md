# IronNet Directory: hosting a meeting server

`ironnet-directory` introduces Tekken 5 Native Recomp players who are not on the same local network, and carries the matches of those who have no straight
way to each other. It is optional, anybody can run one, and it is the same program for Linux and for Windows. It contains nothing of the game and needs no
disc. Finding players on a local network never depends on it.

## What it does

1. **Meets.** It keeps who is connected, the public rooms and who wants a quick match, and tells two players where each other is.
2. **Opens the way.** Both are told at once and both write, so that each router lets the other in. Nobody opens ports. It uses, in this order of arrival: the
   public IPv4 address, the IPv6 one (if the server has IPv6 too) and, for two players of one home, their local addresses.
3. **Carries, only if it has to.** When two seconds go by without a straight way, or one of the two hides its IP address, their packets go through the
   server. They are closed from end to end with a key the server does not take part in.

## Several games

One server serves every game that uses IronNet, and keeps them apart by title, edition (region) and compatible version: nobody sees rooms of another game or is
matched with its players. Today only Tekken 5 uses it. With `--titles` a server is only for some of them, and tells the rest so.

## What it can see

- The IP address, nickname, edition and version of whoever is connected; that two of them play, when it carries them, and for how long.
- The key of public rooms and quick matches, because it is who hands it out. A dishonest server could use it to get in the middle of one of those when they
  begin. It never has the key of a private room, entered by invitation: that one is out of its reach.
- It keeps everything in memory and forgets it when the player leaves. It writes one file, its own key, and one line a minute with totals: never nicknames or
  addresses. An IP address is personal data in many countries: whoever hosts should tell their players, and follow the law there.

## Linux

Needed: a compiler with C++20 (GCC 12 or Clang 16, or later), CMake 3.20, OpenSSL 3. In Debian 12 or Ubuntu 24.04:

    sudo apt install g++ cmake libssl-dev
    cmake -S ironnet -B build-server
    cmake --build build-server -j --target ironnet-directory tests
    ctest --test-dir build-server          # half a minute, all inside the computer
    sudo install -m 755 build-server/ironnet-directory /usr/local/bin/

As a service that starts by itself, with a user that can write nothing but its key (`ironnet/server/linux/ironnet-directory.service`, where the name has to be changed):

    sudo install -m 644 ironnet/server/linux/ironnet-directory.service /etc/systemd/system/
    sudo systemctl daemon-reload
    sudo systemctl enable --now ironnet-directory
    journalctl -u ironnet-directory        # the line for the players is here

Open **UDP 5310**, incoming, in the system's firewall and in the hosting company's panel, for IPv4 and for IPv6. Nothing else: there is no web nor any other port.

## Windows

Windows 10 or 11, 64 bits:

    ironnet-directory.exe --name meet.example.org

## The name and the key

The name should have an A record and, if the computer has IPv6, an AAAA one. IPv6 is worth having: it is the way that opens most often for players whose
operator shares one IPv4 address among many.

The first time it makes its key file. **Keep a copy and keep it secret**: with another key the line changes and every player has to paste it again. It prints that
line, `meet.example.org:5310/` and a key. Each player pastes it once in Online, More options, Meeting service. The key is how the game knows that it speaks with
this server and not with another in its place.

| Option | Meaning |
| --- | --- |
| `--name HOST` | name or address in the line for the players |
| `--port N` | UDP port, 5310 |
| `--key FILE` | who this server is |
| `--max N` | players at once, 2000 |
| `--per-address N` | players at once from one address (an IPv6 home counts as one), 8 |
| `--relays N` | matches carried at once, 200; 0: it only introduces |
| `--relays-each N` | of them, those of one address, 8 |
| `--relay-mbit N` | the most going out for all carried matches, 50 Mbit/s |
| `--titles LIST` | only for these games: 1 Tekken 5, 2 Tekken Tag Tournament, 3 Tekken 4; any, if it is not given |
| `--words FILE` | nicknames with any of these words are not shown |
| `--local` | only this computer, to try it |

## What it costs

Measured with the Linux program and artificial players on one desktop PC (Ubuntu in WSL2). One processor core of a small rented computer is slower: count on
two to four times more, which is an estimate.

| | Processor | Memory | Going out |
| --- | --- | --- | --- |
| 100 players looking at a list of 25 rooms | 0.4 % of a core | 8 MB | 84 KB/s |
| 1,000 players looking at the longest list | 3 % | 9 MB | 1.0 MB/s |
| 100 players, all carried | 13 % | 8 MB | 1.6 MB/s |
| 400 players, all carried | 48 % | 8 MB | 6.4 MB/s |

Players whose match goes straight leave the server when it begins, and cost nothing. A carried one takes some 14 KB/s in and 14 KB/s out (measured in real
matches): 0.12 Mbit/s, or 38 GB a month if somebody were playing all day and all night. The program uses one core: for more than some 400 carried players at once, two
servers.

## Protection

- Nothing is kept, and no costly cryptography is done, for an address that has not answered back first. The answer to a stranger is never larger than the question.
- A player's second address (IPv6) is believed only after it has read something there, so nobody can send another player against a third person.
- Limits for each address, for each player, for new connections and for the whole server.
- Carrying is only between two players the server has just introduced, with a number that only they have, only packets of a match, at most 300 packets and 40 KB
  a second from each side. What goes out is never more than what came in. Fifteen seconds of silence of either end it.
- If a carried player's address changes, it has to read something at the new one before anything is sent there.
- Each player is known by a key made on their PC, without an account. The short mark beside a name tells two with the same nickname apart.
- Nobody can take over somebody else's room, and a private room is not in the list.

A flood bigger than the computer's own line is for the hosting company to stop: choose one that does.

If the server stops, matches that go straight go on. Those it was carrying end with "the connection was lost".
