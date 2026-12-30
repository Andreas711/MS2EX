# Playing

The keys are in the [README](../README.md#controls). This page has the rest: how the game starts, what is saved, and every option.
`MSlug2.exe` (on Linux `./MSlug2`) without a valid option prints the whole list.

## Starting

The game starts like the arcade machine: the hardware test (four seconds of black screen and test patterns), the NEO-GEO logo and the
attract sequence, without a credit. As on the machine, every continue costs a credit, and a two-player start on the title costs two. A
finished game returns to the title if a credit is left, otherwise to the attract sequence.

| Option | |
| :--- | :--- |
| `--missions` | Start on the title with a credit and a menu of the six missions, as **F2** does. The original has no such menu |
| `--attract` | Start with the attract sequence, without the hardware test and the logo |
| `--roms PLACE` | Where the game is: a `mslug2.zip`, or a folder with it or with the unpacked files. Otherwise `ROM/mslug2.zip` or `ROM/extracted` in the current folder, beside the program or in a folder above it |

If you have a `neogeo.zip`, you can put it next to `mslug2.zip`. Only the hardware test uses it, for the text tiles that
the arcade board leaves on the screen.

## Display and sound

| Option | |
| :--- | :--- |
| `--no-slowdown` | Steady speed even where the original slowed down (**F3**) |
| `--smooth`, `--no-smooth`, `--rate N` | [Smooth movement](smooth-display.md) (**F7**) |
| `--wide`, `--no-wide` | [Wide picture](widescreen.md) (**F9**) |
| `--volume N` | 0 to 100 percent |
| `--silent` | No sound |

The choices made with **F7** and **F9** are remembered for the next time.

## High scores and memory cards

High scores are kept in `save/mslug2.sav`, as the machine keeps them in its battery-backed memory.

| Option | |
| :--- | :--- |
| `--save FILE` | Keep them in another file |
| `--no-save` | Begin with the default ones and keep none |
| `--card FILE` | Put a memory card into the machine's slot |

With a card, the game offers to save after a game, and to choose a mission you have reached before the next one. A file that does not exist
is a new card, which the first save formats. The 2 KB file has the layout of MAME's memory cards.

## The operator's settings

These are what the owner of an arcade machine could change. Without them the game has the European machine's settings. They hold for
that launch, for example `MSlug2 --difficulty 8 --lives 5 --blood on`.

| Option | Values | Default |
| :--- | :--- | :--- |
| `--lives N` | 1 to 99 | 3 |
| `--difficulty N` | 1 to 8 | 4 |
| `--continues` | `on`, `off` | on |
| `--play-time N` | 60, 70, 80, 90 | 60 |
| `--blood` | `on` (red), `off` (white) | off |
| `--demo-sound` | `on`, `off` | on |
| `--how-to-play` | `on`, `off` | on |
| `--show` | `none`, `level`, `credits`, `both` | credits |
| `--language` | `japanese`, `english`, `portuguese`, `spanish` | english |

The switches on the board itself, such as free play and the test mode, are not there.

## Mods and online play

| Option | |
| :--- | :--- |
| `--mods A,B`, `--no-mods`, `--mods-dir DIR` | [Mods](modding.md) (**F4**) |
| `--host [PORT]`, `--join ADDRESS`, `--friend ADDRESS`, `--delay N` | [Two players over the network](online.md) (**F8**) |

## If something goes wrong

- **"Metal Slug 2 was not found":** put your `mslug2.zip` into the folder that the message names. It stays packed.
- **"... is not in mslug2.zip":** it is the set of another version. The game needs the files in the table below. Their names do not matter,
  only the checksums (CRC32), which every program for ZIP files shows.
- **"... is damaged" or "is not a ZIP archive":** the file was not copied completely. Copy it again.
- **The picture freezes with a message:** the game reached something that is not translated. That should not happen any more. It leaves a
  report under `build/native_stop_*`.

| File | Size | CRC32 | |
| :--- | ---: | :--- | :--- |
| `241-p1.p1` | 1,048,576 | `2A53C5DA` | Program |
| `241-p2.sp2` | 2,097,152 | `38883F44` | Program data: sprites, palettes, stages |
| `241-s1.s1` | 131,072 | `F3D32F0F` | Text tiles |
| `241-c1.c1` | 8,388,608 | `394B5E0D` | Graphics |
| `241-c2.c2` | 8,388,608 | `E5806221` | Graphics |
| `241-c3.c3` | 8,388,608 | `9F6BFA6F` | Graphics |
| `241-c4.c4` | 8,388,608 | `7D3E306F` | Graphics |
| `241-m1.m1` | 131,072 | `94520EBD` | Sound program |
| `241-v1.v1` | 4,194,304 | `99EC20E8` | Samples |
| `241-v2.v2` | 4,194,304 | `ECB16799` | Samples |
