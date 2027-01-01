# Two players over the network

Two people, each with this program and their own ROM set, play together: the one who hosts is player 1, the one who joins is
player 2. The two computers talk to each other directly. There is no server, no account and no list of players, so you have to
give your address to your friend yourself.

## Playing

1. Player 1 presses **F8** and chooses **Host a game**. The menu shows the port, 7845, and the addresses of this computer.
2. Player 2 presses **F8**, chooses **Join a game**, types the host's address and presses **Enter**. Ctrl+V pastes. The
   address is remembered.
3. The game starts anew for both, on the title with a credit. **5** inserts more coins, **Enter** is each player's own Start.
   Both use the usual keys or a gamepad.

On a phone, **MENU** and **PLAY ONLINE** do what **F8** does here. A phone and a computer can play together.

**F8** or **Escape** twice leaves the game. If the other one leaves or cannot be reached for ten seconds, you can go on alone; **F5** then
returns to your own game.

The same without the menu:

```powershell
MSlug2 --host
```

```powershell
MSlug2 --join 192.168.1.20
```

| Option | Meaning |
| --- | --- |
| `--host [PORT]` | wait for player 2, on another UDP port than 7845 if you like |
| `--join ADDRESS` | be player 2: `192.168.1.20`, `name:7845` or `[2001:db8::1]:7845` |
| `--delay N` | with `--host`: display periods (17 ms) until a press counts, 1 to 10. Default: what fits the connection, 1 to 4 |
| `--friend ADDRESS` | with `--host`: player 2's address, see below |

The host's options hold for both: `--missions` and `--attract`, `--no-slowdown`, and the operator's settings such as `--lives 9`.

## Finding each other

- **In the same house** use the address that the host's menu shows, such as `192.168.1.20`. Windows asks the host once whether the
  program may use the network: allow it for private networks.
- **It stays on "Calling"?** Then the host's firewall is most likely in the way, without a word if Windows was told not to ask.
  Change places first: only the host has to be let in. Or allow the game's port on the host, for computers in the same house, in a
  PowerShell that was started as administrator:

  ```powershell
  New-NetFirewallRule -DisplayName "MS2EX online" -Direction Inbound -Protocol UDP -LocalPort 7845 -RemoteAddress LocalSubnet -Profile Private -Action Allow
  ```

  `Remove-NetFirewallRule -DisplayName "MS2EX online"` takes that back.
- **Over the internet** the host's router has to let the other one in. Either set it to pass UDP port 7845 on to the host's
  computer ("port forwarding" or "port sharing" in the router's own pages) and give your friend your public address. Or use IPv6 if both
  have it: then only the router's firewall must allow the port. Or put both computers into one virtual network, such as a VPN
  that you both trust, and use the addresses it gives you.
- Without any of this, `--friend` can help. The host starts with `--host --friend THEIR-PUBLIC-ADDRESS`, and the other one joins at the
  same time. Both routers then see a connection that began inside. It works with routers that keep port numbers as they are, which not
  all do.

Whoever knows your address and has the same game can join while you are waiting, and learns your address, as with every direct
connection. Play with people you know.

## What both need

- Versions that can play together. All from 0.2.0 to 0.3.0 can, on Windows, Linux and Android. So can 0.4.0 and 0.5.0 with each other, but not with older ones, because their slowdown is closer to the original's. The menu says so when two cannot.
- The same mods, in the same order (**F4**). Otherwise the menu says so. Only the mods' own drawings may differ: `sprite`, `tiles` and
  `fix` lines that change nothing but tile graphics.
- Mods, restart, mission menu and slowdown cannot be changed during the game.
- High scores begin with the default ones and are not kept, and there is no memory card.
- Smooth display, sound, volume and window are everybody's own business.

## How it works

Both machines compute the whole game. In every display period each sends its player's controls, and nothing else, to the other: about
60 to 90 kbit/s. A machine does not wait for them. It assumes that the other player keeps pressing what was pressed last, and when that
turns out to be wrong, it goes back to that period and computes it and the following ones again before the next picture ("rollback").
Your own character therefore answers at once, whatever the distance. On a long way the other player's sudden moves can jump by a few
pictures.

Measured with the real game over simulated networks with some loss and jitter:

| Way there and back | Delay of the own controls | The other player's controls are corrected | Waits |
| --- | --- | --- | --- |
| 30 ms | 1 period | up to 2 periods back | none |
| 60 to 90 ms | 1 period | up to 5 periods back | none |
| 150 ms | 3 periods | up to 4 periods back | none |
| 220 ms | 4 periods | up to 7 periods back | 6 of 10,000 periods |

If one computer cannot keep the game's speed, the other one goes at its pace, and the sound with it. It does not run ahead, which
would mean guessing and correcting the other player's moves all the time. A computer whose pictures take too long leaves some
out, so that the game keeps its speed.

It has been tried with two programs on one computer and between two computers in one house, not yet between two houses.

Because the same controls always give the same game, both see the same. Once a second the machines compare a checksum of the work RAM.
If it ever differed, a message would say so: please press **F6** and keep the files in `build/`, they contain the whole game.

## For developers

| Part | Where |
| --- | --- |
| Guessing, going back, checksums | `include/mslug2/runtime/rollback.h` |
| The game as something that can go back | `include/mslug2/runtime/session_machine.h`, `GameSession::save` and `restore` |
| Packets, finding together, equal pace | `include/mslug2/runtime/online_game.h` |
| Menu | `include/mslug2/runtime/online_menu.h` |
| What a platform supplies: datagrams | `include/mslug2/hal/network.h`; UDP in `src/platform/sdl3/udp_link.h` |

Nothing of it is part of the core, and the game code does not know about it. A change of the packets, or anything that makes the same
controls give another game, needs a new `kVersion` in `src/runtime/online_game.cpp`.

`online_tests` plays a made-up game over simulated networks: delay, loss, doubled, damaged and forged packets, clocks that differ, players
who leave. `python tools/check_online_game.py` plays all six missions of the real one with two machines, up to 110 ms apart (one way), and
compares them with one machine: work RAM once per second, then pictures, sound and RAM in every period. It also lets two real programs find each
other on this computer (127.0.0.1). All of it is silent.

`--record FILE` writes every change of the controls at once, for faults that leave no capture, and `--random-pads N` presses anything.

The game must never see left and right at once: the walk of a player who is a mummy (P1 `0x09334A`) then turns round for ever, in the original's code as
well. A stick cannot do that. `hal::without_opposites` keeps it from the keys and from what the other machine sends.
