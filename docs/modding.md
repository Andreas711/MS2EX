# Mods

A mod is a folder under `mods/` with a text file `mod.txt` and, if it wants, PNG pictures and WAV sounds. It can change
values, texts, colours, pictures, letters and sounds of the ROM set, and it can bring rules that change how the game plays.
Nothing has to be compiled. A mod is applied to the copy of the ROM set in memory; your ROM files are never written.

Without a mod the game is the original, and none of this code runs. Mods are off until you switch one on.

- **F4** in the game shows the mods. Up and down choose, **Enter** switches, **Escape** goes back. After a change of the mods the game starts
  anew. The choice is kept in `save/mods.txt`.
- The first three of the list belong to the program and need no restart: no slowdown (**F3**), [smooth movement](smooth-display.md)
  (**F7**) and the [wide picture](widescreen.md) (**F9**). The fourth, [four players](#four-players), is a mod inside of the program and
  starts the game anew. All four are kept in `save/options.txt`.
- `MSlug2.exe --mods double-jump,big-pickups` plays with these mods whatever the menu says, `--no-mods` without any.
  `--mods-dir` names another folder than `mods/`.
- Several mods can be on at once. They are applied in the order in which they were switched on; where two change the same
  thing, the later one counts and a message says so.
- Scores made with mods go to `save/mslug2_mods.sav`, apart from the others.
- A mod with a mistake is left out as a whole. The game says so, with the line; so does `python tools/mod_tool.py check NAME`.

## Four players

With **Four players** switched on (**F4**, or `--four-players`), two more can join a game as player 2 does: with their Start button and a
credit, at the beginning or at any time later. They choose a soldier, and two of the same kind are fine. Lives, weapons, grenades, vehicles, prisoners,
score and place in the ranking are their own. Their display is below that of players 1 and 2.

- **Gamepads:** the first four are players 1 to 4. With the keyboard for player 1, set **First gamepad of** to 2 (**Escape**, **Options**,
  **Gamepad**); then three gamepads are enough for four.
- **Keys:** players 3 and 4 have none at first. Their pages are under **Escape**, **Options** while the mod is on.
- The picture stays with all four: whoever is behind holds it back, as with two players.
- Four shoot more than the original was made for. With its slowdown, busy moments take up to a sixth longer than with two players. **F3**
  switches it off.
- The other mods work together with it. Rules for `p1` also count for player 3, and those for `p2` for player 4, each with variables of their own.
- It is for one computer. In a game over the network it is off.

The game itself knows only two players. The mod gives players 3 and 4 the same set of variables as 1 and 2 have, and while one of their actors
runs, the two sets change places. So the translated code plays for them unchanged, and without the mod none of this runs.

## The first mod

```powershell
python tools/mod_tool.py new my-mod
```

makes `mods/my-mod/mod.txt`. Put a line in it, for example `frame: p1_grenades = max(p1_grenades, 10)`, press F4 in the game
and switch it on. After changing the file, switch it off and on again, or restart the game.

The mods in this repository are short examples:

| Mod | Shows |
| --- | --- |
| `endless-ammo` | rules that run every frame |
| `double-jump` | a rule for one state of an actor, with variables |
| `big-pickups` | changed values of a table |
| `other-words` | changed texts |
| `purple-marco` | changed colours |

## mod.txt

One thing per line. Empty lines and lines beginning with `#` or `//` are skipped, and so is what follows ` //` in a line.
Numbers are decimal, or hexadecimal with `0x`. Save the file as UTF-8, which matters for names with letters like ä or é.

```
name = Red tank
author = Somebody
version = 1
about = What it changes, in a sentence or two. The menu shows it.
```

Addresses are those of the 68000: `0x000000` to `0x0FFFFF` is the first program ROM, `0x100000` to `0x2FFFFF` the second one
(its offset + 0x100000), as the pointers in the game's data have them. `docs/reconstruction.md` describes what is where.

### Values

```
byte 0x0F83DA = 5
word 0x092468 was 30, 30, 30, 200, 200 = 60, 60, 60, 400, 400
long 0x20C000 = 0x12345678
```

`was` is optional: the mod is refused when something else is there. Use it: it shows what the line changes and finds mistakes.
The native game reads its tables from the ROM, so changed tables work. It does not run the program code there, so changes to
code do nothing, and a message says so. Rules can do such things instead.

### Texts

```
text 0x098E62 was "INSERT COIN" = " FREE GAME "
```

New texts have the room of the old ones; shorter ones are filled up with spaces. `python tools/mod_tool.py text "INSERT"`
finds texts. Many of the big letters are pictures, not texts.

### Colours

```
palette 0x376 colour 12 = #7A30C8, #48107A     colours 12 and 13 of this palette
palette 0x376 = #FFFFFF, #806040               from colour 1 on
palette 0x376 hue = 120                        turns every colour round the colour wheel by so many degrees
palette 0x376 = palette 0x377                  the colours of another one, as it is in the ROM
palette 0x376 = "marco.png"                    the palette of an indexed picture
```

There are 1536 palettes with 16 colours; colour 0 is transparent. The hardware has 32 steps per channel, so colours are
rounded. `python tools/mod_tool.py palette 0x376` prints a palette as such a line.

### Pictures

```
sprite 0x15D360 palette 0x34 = "face.png"                a sprite of any size, as the game puts it together
tiles 0x1464-0x1467 0x1488 palette 0x46D = "sand.png"    single tiles of 16 x 16 pixels, row by row
fix 0x341 palette 0x2 = "letter_a.png"                   tiles of 8 x 8 pixels of the text layer
```

Let the tool make the pictures and the lines. Press **F6** in the game when what you want to change is on the screen, then:

```powershell
python tools/mod_tool.py look
```

writes every sprite, background tile and letter of that moment to `build/mod_tool/look/`, with `lines.txt` holding the line
for each and `screen.png` the whole screen. `--period N` looks at another moment of the same recorded game. Copy the pictures you want into your mod's folder and their
lines into `mod.txt`, and paint over them.

- A picture keeps the size of the original. What is transparent, or magenta (#FF00FF), is transparent in the game.
- Keep the PNG indexed if your paint program can: then every pixel keeps its number in the palette. In other pictures each
  pixel gets the nearest of the palette's 15 colours, and a message says how many were not exact.
- An animation has a sprite for each of its pictures. They often share tiles; a tile that you leave as it was is never
  written, and a message says when two of your pictures want different things of one tile.
- To draw with new colours, change the palette too. Other sprites may use the same one.

### Sounds

```
sound 0x112D = "machine_gun.wav"
sound 0x1130 volume 60 = "laser.wav"
music 0x21 loop from 4.5 = "mission.wav"
music 0x2C once = "complete.wav"
```

WAV files with 8, 16, 24 or 32 bits, one or two channels and any rate. Songs have numbers from 0x20 to 0xFF, sounds and voices
0x1000 more. `volume` is in percent. Music starts again at its end, or at `loop from` so many seconds, unless it is `once`;
a sound is played once unless it says `loop`. The original driver goes on in silence, so fades, pauses and the length of a song work as in
the game: a song that the game waits for ends when the original one would.

The sound a moment makes stands in the output of `build/Release/sound_probe.exe session` as `COMMAND` lines.

### Rules

A rule is one line that reads and changes the game's work RAM (`0x100000` to `0x10FFFF`).

```
let lives = byte(0x101276)                     a name for something
var shots = 0                                  a variable of your own; it has this value again when the game starts anew

frame: p1_grenades = max(p1_grenades, 10)      before every game frame
frame if p1_weapon == 3 && p1_ammo < 50: p1_ammo += 1; shots += 1
before 0x093FEA if p1_pressed & B: speed_y = 0x98000
after any if hit_points > 40: hit_points = 40
skip 0x04A2C0 if random(2) == 0
always frame: byte(0x10E86E) = 0
```

- `frame` runs once per game frame. `before` and `after` run around the frame of one actor: every soldier, bullet, vehicle and
  explosion is an actor, and the address is the state it is in. `any` means every actor. `skip` leaves the actor's frame out.
- Rules run while somebody plays. With `always` in front they run in the attract sequence, too.
- Statements are separated by `;` and use `=`, `+=`, `-=`, `*=` and `/=`. `sound 0x112D` plays a sound.
- `byte(...)`, `word(...)` and `long(...)` are values in memory, `sbyte` and `sword` the same with a sign. They can be read
  from the ROM as well. `self` is the address of the actor that a `before` or `after` rule is about.
- There are `+ - * / % << >> & | ^ ~`, `== != < <= > >=`, `&& || !` (or `and`, `or`, `not`), brackets, `min(a, b)`,
  `max(a, b)`, `abs(a)` and `random(n)`, which gives 0 to n - 1. `&` binds tighter than `==`. Dividing by 0 gives 0.
- `python tools/mod_tool.py names` lists the names that exist already, such as `p1_ammo`, `mission`, `speed_x` and `hit_points`.

The state addresses are the names of the translated functions: `f_093FEA` in `src/recomp/` is the state 0x093FEA, a soldier in
the air. `docs/reconstruction.md` describes many of them. A soldier's own actor is `player1` or `player2`.

A rule can break the game, like a cheat can. If the game stops with a message, the report names the mods that were on.

## Mods in C++

For more than rules can do, change the source: every routine of the original is a C++ function with its address in the name.
`recomp::NativeActorHook` (`include/mslug2/recomp/stage_data.h`) is called before and after the frame of every actor and may
leave it out or do something else. `runtime::ModRules` is such a hook.

## With others

In an [online game](online.md) both players need the same mods in the same order. Only `sprite`, `tiles` and `fix` lines may differ.

## What is shared

- Pictures and sounds taken from the ROM set are the publisher's. Do not pass them on, and do not commit them: Git ignores
  `*.png` and `*.wav` here. Lines of numbers, texts, colours and rules of your own are fine.
- An F6 capture or a report of a stop names the mods and replays with them. A recorded game with mods is never compared with
  MAME (`tools/play_scripts.cpp` refuses it).

## For developers

| Part | Where |
| --- | --- |
| Loader: `mod.txt`, undo, clashes, tiles, palettes | `src/runtime/mods.cpp` |
| Rules: compiler and runner, no heap while running | `src/runtime/mod_rules.cpp` |
| PNG and WAV readers | `src/runtime/mod_files.cpp` |
| Menu | `src/runtime/mod_menu.cpp`, `src/runtime/host_text.cpp` |
| Players 3 and 4 | `src/runtime/second_pair.cpp`, `NativeActorHost::runner` and `camera_players` in the core |
| Sounds over the driver | `src/runtime/sound_system.cpp`, `SoundDriverPorts::replaces` |
| Where the ROM has code | `src/runtime/program_code.inc`, from `python tools/rom_graph.py --write-code-ranges` |

`mod_tests` (synthetic data) and `python tools/check_mods.py` (your ROM set) check all of it. The second one exchanges every
sprite, tile, letter and palette of four moments for ones with other colour numbers and expects the same screen, pixel by
pixel, and replaces each of the 284 sounds. `python tools/check_four_players.py` plays all six missions with four.

A platform without a file system or without RAM for a copy of the ROM set, such as the RP2350, gets its mods when the image
for its flash is made: the same loader changes the data before it is written there.
