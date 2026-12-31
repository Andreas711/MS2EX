# Wide picture: the whole window, without black bars

The original shows 320 pixels on a line, and covers the first and last 8 of them with black. The wide picture shows as many as the
window has room for: 398 on a screen of 1920x1080, up to 448 in a wider window. It always fills the window, whatever its shape. The
game itself runs exactly as without it: only the display looks farther to both sides.

It is off at first, so that the picture is the arcade machine's. **F9** turns it on and off, and the game remembers it
(`save/options.txt`).

| Option | Meaning |
| --- | --- |
| `--wide` | on for this launch |
| `--no-wide` | off for this launch: the original's width |

It works together with the [smooth display](smooth-display.md) (F7), [mods](modding.md) and [online games](online.md). In an
online game each player chooses for their own screen.

## What it shows

- The scenery to both sides. The game keeps more of its backgrounds ready than the original's screen can show.
- Everybody and everything that the game has there, whole and not cut off at the old edges.
- Scores, ammunition, credits and other texts keep their size and stay in the middle.
- Where a stage begins or ends, there is nothing more to that side. The view stays with the edge and shows more of the other side.
  When you walk on, it slides back until you see as much on both sides.
- Pictures that were painted for 320 pixels, the title, How to Play and the choice of soldiers, stay as they are in the middle. Their
  background goes on to both sides. The credits and logos stand on black, and that black goes on to the edges.
- If a stage has a little less scenery than the window has room for, the picture is stretched to fill it. That happens where a boss
  waits, and is 4 to 6 % on a 16:9 screen.
- Where the game wipes the screen black, the wipe covers the sides, too.
- The menus of this program lie over the middle of it and keep their shape.

## What it cannot show

The game still thinks that the screen is 320 pixels wide. It puts enemies into the stage, and takes away what has left it, by the
old edges. Now and then something appears or disappears in view, beyond the old edge. Some shots end there, too.
At the beginning of a stage the old right edge lies 80 pixels inside of the picture, so it shows there most of all.
Changing that would mean changing the game: other enemies at other times. That could be a mode of its own later.

In a few places a part of the scenery ends near the old edge while the rest goes on: floors of some rooms in Mission 2, the wall at the
end of the street in Mission 5, behind which a strip of sky is to be seen, and the water below the harbour wall in Mission 6.

A window that is not a whole multiple of the picture cannot show all of the game's pixels in the same size. Their edges are smoothed
a little to make up for it. Without the wide picture they stay perfectly even, with black around the picture.

## For developers

| Part | Where |
| --- | --- |
| Strips of sprites that the game leaves out beside the picture, and the columns of its scroll planes; both kept only while somebody asks | `recomp::SpriteLog` in `include/mslug2/recomp/cartridge.h` |
| Reading a line from 80 pixels left of the picture to 112 right of it | `ReferenceRenderer::read_line`, `read_columns` in `include/mslug2/video/reference_renderer.h` |
| The picture with its sides, the black columns, wipes, the scenery's end and the view that suits it (`best_view`) | `include/mslug2/video/moving_picture.h` |
| Putting it together, with or without gliding; the picture's width for the window's shape | `include/mslug2/runtime/smooth_display.h` |
| Filling the window | `VideoOutput::fill_window`, `shape` and `present_enlarged` in `include/mslug2/hal/video.h` |

What the game does at the edges, and what the wide picture makes of it:

- The routine that puts a metasprite into the list of sprites (P1 `0x07A974..0x07EC2B`) leaves out every strip that is not in
  the 320 pixels. The log keeps these strips. They are written into a video chip of their own, and drawn between the others in the
  order that the game's sorting would have given them.
- Each scroll plane has 32 columns of 16 pixels. The first begins 64 to 79 pixels left of the screen (P1 `0x096EDC`), so at least
  112 lie right of it: together the 512 pixels that the chip can tell apart. Their tiles and positions are always up to date, but the
  game switches the columns beside the screen off by writing no height (P1 `0x097058`). The log keeps the height that they would have.
- The 32 columns go round. For a column that the stage's map does not have the game writes nothing (P1 `0x0966F4`, `0x096C62`), so
  its place keeps the one from 512 pixels earlier. Skies are made for that: their maps have 32 columns, or a multiple, and go round
  for ever. Two maps of other widths do so on the original's screen as well (P1 `0x0C7A66` with 33 columns in Mission 2, `0x0CAC82`
  with 144 in Mission 4). All others end behind the original's right edge: at the boss of Mission 1, at the end of Mission 2's last
  climb and at the end of Mission 5's first street old scenery stood there. `shows_old_column` leaves it out. It was measured in 15
  games over all missions which maps the original shows going round.
  A column left of the map's first is always kept: there a new map has taken the place of another, whose columns are still to be seen.
- Columns 0 and 39 of the fix layer always hold cell `0x0000`, solid black. In the wide picture they are left away. If the column
  next to them holds `0x0000` or a step of the wipe (`0x04E0..0x04E8`), that cell goes on to the edge instead.
- The scenery's end is found in the picture: the first column edge of a scroll plane beyond which
  - the planes cover at least 56 lines less than anywhere in the original's picture (measured in all six missions: real ends had 64 to
    224 such lines when they came into view, gaps in scenery that goes on fewer than 48), and
  - the backdrop can really be seen. Large sprites, such as the rocks of Mission 4, hide holes in the planes behind them. An end that
    was there in the picture before stays one, even if somebody walks in front of it.
- Where the planes leave a part of the original's picture open from top to bottom, they are not its background. Then the same rule asks
  for the sprites as well: the title has its letters on a plane, before a background of sprites.
- If the scenery ends on both sides within the original's 320 pixels, the picture was painted for that screen. The strips at its edges,
  16 pixels wide, are drawn again and again beside it, each behind whatever was in front of it (`View::continued`). In play this never
  happens: `WIDE ... continued` in the output of `check_smooth_display.py` counts only the choice of soldiers.

`smooth_tests` checks all of this with synthetic data, and `window_tests` reads windows of several shapes back: no black pixel. `python tools/check_smooth_display.py --wide` plays the six missions with
and without it: work RAM, sound and the picture between the old black columns must be equal in every period, with and without
gliding. It also counts how often the view jumped instead of sliding: only where the scene changes. `display_probe playwide` does the same for the attract loop or any inputs, and `play_scripts wide` writes pictures.
