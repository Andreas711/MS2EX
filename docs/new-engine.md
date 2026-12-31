# The new renderer and the new sound

Two experimental options, both off by default. They show and play the same game in another way: the graphics card puts the picture
together, and a mixer of its own puts the sound together. The game itself does not know of them, and with both off the program does what
it did before they existed.

## For players

| Menu (**Escape**, Options) | Command line | |
| :--- | :--- | :--- |
| Picture, **New renderer** | `--new-renderer` | The graphics card draws the picture. It looks the same as before, also with [smooth movement](smooth-display.md) and the [wide picture](widescreen.md), and saves work for the processor |
| Picture, **Light** | `--light` | Explosions, flashes and shots shine on what is around them |
| Picture, **Picture tube** | `--tube` | Lines, phosphor and softness of an arcade screen |
| Sound, **New sound** | `--new-sound` | What the next lines need. By itself it sounds like the original, but peaks are rounded instead of cut off when much is loud at once |
| Sound, **Music**, **Effects** | `--music N`, `--effects N` | Their volumes, 0 to 100 percent |
| Sound, **Room echo** | `--room N` | A little echo around the effects, 0 to 100 percent, 0 at first |
| Sound, **Soft samples** | `--soft-samples` | Shots and voices with less treble, off at first |

In the menu, **Light** and **Picture tube** switch the new renderer on, and the volumes, the echo and the soft samples the new sound. On the command line
give both.

The new renderer needs Windows with Direct3D 12 or Vulkan, or Linux with Vulkan. If the graphics card cannot do it, or gives up during
play, the program says so and goes on with the usual renderer. The app for phones has the new sound but not the new renderer.

In an online game each player chooses for themselves: nothing of it goes to the other machine.

## How the renderer works

`MovingPicture` already takes the game's picture apart into sprites, their lines and the text in front, for the smooth and the wide
display. `read_scene` gives these parts as a list (`video/scene.h`): strips of 16 pixels with a place, stretches of one colour, and the
text. That is 7,000 to 17,000 strips for a picture.

- `runtime::SceneOutput` is where `SmoothScreen` sends such a list instead of finished pixels. It is not part of the HAL: a platform
  without it works as before.
- `src/platform/sdl3/card.h` draws the list with SDL_GPU, in one call, into a picture of 1 to 8 times the game's size, and that into the
  window. Messages and the controls for fingers are drawn by SDL as ever, on a surface that is sent to the card when it changes.
- **Light** draws the actors once more without scenery and text, keeps what is bright and warm or white, and blurs it at a half, a
  quarter and an eighth of the game's size. It is added to what is darker, so that a fire keeps its drawing. Which strips are actors comes
  from the game: `log.places` of the smooth display knows the actor of every sprite.
- **Picture tube** works from the enlarged picture: soft along a line, a beam that gets wider with its brightness, three colours of
  phosphor.
- The card's programs are in `src/platform/sdl3/shaders/card.shader`, one source for both languages. `python tools/build_shaders.py`
  compiles them into `card_shaders.inc`, which is in the repository: only who changes them needs the compilers.

## How the sound works

The sound driver and the chip run as ever. The chip writes down what each of its 14 voices does (`VoiceParts`), and the driver says which
of them belong to a song (`voices_of_songs`). `SoundMixer` (`runtime/sound_mixer.h`) makes a sound of its own from this log:

- The chip plays samples of 18.5 kHz by repeating each value three times. That adds tones above 9 kHz that nobody recorded, but they are
  also what makes shots and voices crisp. **Soft samples** joins the values by a filter instead, which leaves 8 to 15 dB less above 9.5 kHz:
  they then sound like a file with a low bit rate. So it is off unless chosen. The long samples of ADPCM-B get a curve with it, in place of
  straight lines.
- Where the sum gets too loud, only the peak itself is rounded (`rounded`). The chip cuts it off. Nothing else is ever turned down for it.
- Sounds that a [mod](modding.md) replaces are effects like the others.

An online game that goes back plays some periods again. The mixer only takes the log of the period that is heard.

## What is checked

`python tools/check_engine.py` plays all six missions twice at once, with the new parts and without. In every display period work RAM, the
exact picture and the original's sound are the same. Every picture of the card, read back, is the one of the usual renderer, pixel for
pixel: exact, smooth, wide and both, at sizes from 1 to 8, with Direct3D 12 and Vulkan. The new sound as it is at first is the
chip's within 1 of 32,768, but for peaks from 28,000 on, and as strong above 9.5 kHz. `smooth_tests` and `sound_tests` do the same with synthetic data. `window_tests` compares windows of several shapes,
with messages and controls, changes between the renderers during play, and tries a computer without a suitable card.

On the development PC (Radeon RX 5600 XT) the program needs about a third of the processor time for the smooth and wide picture at 240
pictures a second. The plain picture needs a little more than before. The mixer takes 0.15 ms per period.

## Limits

- Light and picture tube are a matter of taste, and so are the numbers in `card.shader`: nothing of the original stands behind them.
- Tried on one graphics card, an AMD, on Windows. On Linux it was only tried with Vulkan's software driver, which gives the same pixels. For macOS the
  shaders are missing, so it goes back to the usual renderer.
- Screenshots (`--screenshot`, **F6**) show the usual picture, without light and picture tube.
- Light knows actors and scenery, not materials: a white shirt that is bright enough shines a little.
