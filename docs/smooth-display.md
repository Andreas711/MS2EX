# Smooth display: 60, 120, 144, 240 Hz and other rates

Metal Slug 2 makes a new picture every second display period, about 30 times a second. With the smooth display on, the
pictures in between are shown too: sprites and backgrounds glide from one place to the next at the rate of your screen, 240
pictures per second on a 240 Hz one, and at parts of an original pixel. The game itself runs exactly as without it.

It is off at first, so that the picture is the arcade machine's. **F7** turns it on and off, and the game remembers it
(`save/options.txt`).

| Option | Meaning |
| --- | --- |
| `--smooth` | on for this launch |
| `--no-smooth` | off for this launch: every picture exactly as the original shows it |
| `--rate N` | pictures per second, 30 to 1000, but never more than the screen shows. Default: the screen's rate |

A computer that cannot draw all pictures in time leaves some out. The game keeps its speed.

If the picture tears or stutters, check that the screen really runs at its highest rate (Windows: Settings, System, Display,
Advanced display).

## What it changes and what not

- Work RAM, sound, controls and timing are the same. Slowdown stays as it is, too: things then glide more slowly.
- Only positions are in between. Animation steps, colours and texts change when they do in the original, and nothing is made up:
  a character that is drawn in twelve poses still has twelve poses.
- Nothing is shown later than in the original. A sprite passes the middle between its two places at the moment when the
  original jumps from one to the other. For this the program computes one display period ahead with a copy of the game.
- What appears, disappears, or jumps far (a cut to another scene, a door) does so at once, without gliding.
- The heat shimmer of the desert moves lines of the picture by single pixels. It is shown as the original does.
- Mods, the [wide picture](widescreen.md) and [online games](online.md) work with it.

## Cost

On the development PC a display period (16.9 ms) takes about 0.7 ms without it and 1.6 to 1.8 ms with it, and each picture at
1280x896 another 0.8 to 1 ms of one processor core, which is divided among up to four.

## For developers

| Part | Where |
| --- | --- |
| Which sprite belongs to which actor, kept only while somebody asks | `recomp::SpriteLog` in `include/mslug2/recomp/cartridge.h` |
| A picture whose parts can move, drawn at a scale | `include/mslug2/video/moving_picture.h` |
| The copy of the game that runs ahead, and what moved where | `include/mslug2/runtime/smooth_display.h` |
| When which picture is due | `include/mslug2/runtime/smooth_screen.h` |
| Copies of a session | `GameSession::save` and `restore` |

Sprites are recognized in the next picture by their actor and the order in which it draws them, backgrounds by their strips and
their neighbours. Parts that the game does not draw because they are outside of the picture, but which glide into it, are taken
from the neighbouring picture.

`smooth_tests` checks this with synthetic data. `python tools/check_smooth_display.py` plays all six missions with and without it
(about a minute): work RAM, sound and the unmoved picture must be equal in every period, and it looks for gaps between things that
move together. Mission 3 has the most, in 7 % of its pictures: single pixels where something new comes in at the edge.
