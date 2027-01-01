# MS2EX

**Metal Slug 2, rebuilt from its own ROM as a native game for Windows, Linux and Android.**

![Mission 3 in the wide picture: Marco jumps between two tanks on the train](docs/images/widescreen.png)

Welcome! MS2EX plays the arcade game *Metal Slug 2* without an emulator. Its program has been translated, routine by routine, from
the original machine code to C++, and so has the program of its sound chip. What you play is the original game: the same enemies at
the same moments, the same scores, the same music, even the same slowdown when the screen is full of explosions.

On top of that come a few things the arcade machine never had. They are all off until you want them.

- **Wide picture:** fills your whole window with more of the stage, without black bars.
- **Smooth movement** at your screen's rate, whatever it is: 60, 120, 144, 165 or 240 Hz.
- **No slowdown**, at the press of a key.
- **Two players online**, directly from one computer to the other.
- **Light and picture tube**, experimental: explosions shine on what is around them, or the game looks as it did on an arcade screen.
- **Nothing vanishes**, experimental: the arcade machine drops parts of cars and soldiers when too much is going on at once. Here they can stay whole.
- **Music and effects apart**, experimental: a volume for each of them, and a little echo if you like.
- **Four players** at one computer, as a mod: two more soldiers with their own lives, weapons and scores.
- **Mods:** change values, texts, colours, pictures, sounds and rules with a text file.
- **Mission select:** start with any of the six missions.

> **You need your own copy of the game.** This repository contains no ROM files, graphics or sounds of Metal Slug 2, only the screenshots
> on this page, and we cannot help you find them.

## Screenshots

The same moment as on the arcade machine and in the wide picture (**F9**):

| Arcade | Wide |
| :---: | :---: |
| <img src="docs/images/compare-original.png" alt="Mission 1 as on the arcade machine, with black sides" width="400"> | <img src="docs/images/compare-wide.png" alt="The same moment in the wide picture, with more of the desert and the market" width="400"> |

All six missions fill the window:

| | |
| :---: | :---: |
| <img src="docs/images/mission-1.png" alt="Mission 1: the three towers fire rockets" width="400"><br>Mission 1 | <img src="docs/images/mission-2.png" alt="Mission 2: a fight at the ruins by night" width="400"><br>Mission 2 |
| <img src="docs/images/mission-3.png" alt="Mission 3: a boat under the railway bridge fires rockets" width="400"><br>Mission 3 | <img src="docs/images/mission-4.png" alt="Mission 4: an explosion in the market street" width="400"><br>Mission 4 |
| <img src="docs/images/mission-5.png" alt="Mission 5: helicopter and soldiers in the city" width="400"><br>Mission 5 | <img src="docs/images/mission-6.png" alt="Mission 6: rockets rise from the icy water" width="400"><br>Mission 6 |

The [new renderer](docs/new-engine.md) lets the graphics card draw the picture. By itself it looks the same as before; light and picture tube
are up to you:

| Without light | With light |
| :---: | :---: |
| <img src="docs/images/light-off.png" alt="Mission 2 by night: explosions between ruins, as on the arcade machine" width="400"> | <img src="docs/images/light-on.png" alt="The same moment with light: the explosions glow on the ruins around them" width="400"> |
| **Picture tube (a detail)** | **Sound (Escape, Options)** |
| <img src="docs/images/picture-tube.png" alt="Mission 6 enlarged: the lines and dots of an arcade screen over an explosion and a watchtower" width="400"> | <img src="docs/images/menu-sound.png" alt="The options of the sound: volume, new sound, music, effects, room echo, soft samples" width="400"> |

The arcade machine can only show so much on one line. In a big explosion it drops parts of cars and soldiers, and so does MS2EX, unless you
switch on the [direct picture](docs/new-engine.md#how-the-direct-picture-works):

| As on the arcade machine | Direct picture |
| :---: | :---: |
| <img src="docs/images/direct-off.png" alt="Mission 5 during an explosion: the upper halves of a taxi and a truck are missing" width="400"> | <img src="docs/images/direct-on.png" alt="The same moment with the direct picture: taxi, truck and soldiers are whole" width="400"> |

With the [mod for four players](docs/modding.md#four-players), all four soldiers are in the game together:

<img src="docs/images/four-players.png" alt="Mission 1 with four players: Tarma on a truck, Eri, Fio and Marco in the market street, and the scores of all four" width="812">

The menus lie over the game, which waits behind them:

| Options (**Escape**) | Missions (**F2**) |
| :---: | :---: |
| <img src="docs/images/menu-options.png" alt="The options of the picture: smooth movement, wide picture, new renderer, light, picture tube, direct picture, full screen, window size" width="400"> | <img src="docs/images/menu-missions.png" alt="The mission menu over the title" width="400"> |
| **Mods (F4)** | **Online (F8)** |
| <img src="docs/images/menu-mods.png" alt="The mod menu with smooth movement, the wide picture, four players and double jump switched on" width="400"> | <img src="docs/images/menu-online.png" alt="The online menu: host a game, join a game" width="400"> |

## Get started

1. **Download** the newest version from the [releases page](https://github.com/Andreas711/MS2EX/releases/latest) and unpack it into a
   folder of its own: `MS2EX-…-windows-x64.zip` for Windows, `MS2EX-…-linux-x64.tar.gz` for Linux. For a phone, take `MS2EX-…-android.apk`
   and go on with [MS2EX on Android](docs/android.md).
2. **Add your game:** put your `mslug2.zip` (NGM-2410) into the folder `ROM`. It stays packed.
3. **Play:** start `MSlug2.exe` on Windows or `./MSlug2` on Linux.

- **Windows:** 64-bit Windows 10 or 11 (tested on 11). The program is not signed, so Windows may ask before it starts it for the first time.
- **Linux:** a 64-bit PC with glibc 2.38 or newer, such as Ubuntu 24.04, Debian 13 or Fedora 39.
- **Android:** version 8 or newer on a 64-bit processor. The controls are on the screen; the app asks for your `mslug2.zip`.

On a computer nothing has to be installed. If you would rather not run a download, [build it yourself](#build-it-yourself).

The game starts like the arcade machine, with a few seconds of hardware test. Insert a coin with **5** and press **Enter**, or press
**F2** to choose a mission right away. **Escape** opens the menu.

## Controls

| Key | Gamepad | |
| :--- | :--- | :--- |
| Arrows | D-pad or left stick | Move and aim |
| **Z** | Left button (X) | Shoot |
| **X** | Bottom button (A) | Jump |
| **C** | Right button (B) | Throw a grenade |
| **5** | Back | Insert a coin |
| **Enter** | Start | Start |
| **Escape** | Left shoulder (LB, L1) | The menu, with all options |

The first gamepad is player 1, the second one player 2. If player 1 plays on the keyboard, set **First gamepad of** to 2 under **Escape**,
**Options**, **Gamepad**. With the [mod for four players](docs/modding.md#four-players) the next two gamepads are players 3 and 4.

| Key | |
| :--- | :--- |
| **F2** | Choose a mission |
| **F3** | Slowdown off and on |
| **F4** | [Mods](docs/modding.md), four players, and the switches of **F3**, **F7** and **F9** |
| **F5** | Start again |
| **F7** | [Smooth movement](docs/smooth-display.md) |
| **F8** | [Play online](docs/online.md) |
| **F9** | [Wide picture](docs/widescreen.md) |
| **F11** | Full screen |
| **M** | Sound off and on |

Every key and button can be changed under **Escape**, **Options**, and the other players can have keys as well. Lives, difficulty, red blood,
volume, memory cards, light, picture tube, the direct picture and more are there, too: see [Playing](docs/playing.md).

## How close is it to the original?

Bots have played all six missions to the ending, in MS2EX and in MAME at the same time. Every one of the more than 300,000 frames had
exactly the same memory contents on both sides. The start of the machine, the attract sequence, the pictures and the sound are
compared as well, and so is almost every single branch of the program.

The slowdown is modelled from the time that the original's processor needs. About 99 of 100 frames take exactly as long as on the arcade
machine, and a whole mission normally comes out within 0.2 percent.

The wide picture, the new renderer, the direct picture, the new sound, the smooth movement and the online game only change what you see and hear and how the
controls get there, never the game. Mods can change it, as you like.

MAME is only used for these comparisons. There is no emulator inside of MS2EX.

**What to know before you play:** the Linux version is new. It passes the same comparisons as the Windows version and draws the same
pictures. So far it has only run in Ubuntu inside of Windows (WSL), not on a PC that runs Linux by itself, and not with a gamepad, so
please report what you find. The Android app is newer still: it passes the same comparisons on a virtual phone and has run on one real phone so
far. Nobody has tried macOS yet.
Playing online has been tested over simulated bad connections and between two computers in one home, not yet between two homes. Four players
have been tested in all six missions, but by bots: not yet by four people with gamepads. The new renderer has run on one graphics card so far,
with Direct3D 12 and Vulkan on Windows, and on Linux only with a software driver; if yours cannot do it, the game goes on with the usual picture. From version 0.4.0 on, you cannot play online with
0.3.0 or older, because the slowdown is closer to the original's: take the same version on both computers.

## Build it yourself

The first build also downloads [SDL3](https://www.libsdl.org/), which opens the window and plays the sound.

### Windows

You need [CMake 3.25](https://cmake.org/) or newer and [Visual Studio 2022](https://visualstudio.microsoft.com/) with *Desktop development
with C++*.

```powershell
git clone https://github.com/Andreas711/MS2EX.git
```

```powershell
cd MS2EX
```

```powershell
cmake -B build
```

```powershell
cmake --build build --config Release --target MSlug2
```

Make a folder `ROM` in there, put your `mslug2.zip` into it, and play:

```powershell
.\build\Release\MSlug2.exe
```

### Linux

You need CMake 3.25 or newer, Ninja, GCC with C++20 (tested with 15.2), about 2 GB of free memory for each compiler that runs at the same time, and the
headers of the window and sound systems. On Ubuntu and Debian:

```bash
sudo apt install git cmake ninja-build g++ pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxkbcommon-dev libwayland-dev libdecor-0-dev libegl-dev libgl-dev libgles-dev libdrm-dev libgbm-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
```

```bash
git clone https://github.com/Andreas711/MS2EX.git
```

```bash
cd MS2EX
```

```bash
cmake -B build -G Ninja
```

```bash
cmake --build build --target MSlug2
```

Make a folder `ROM` in there, put your `mslug2.zip` into it, and play:

```bash
./build/Release/MSlug2
```

### Android

See [Building the app](docs/android.md#building-the-app).

### Tests and tools

The tests and tools also need [Python 3.10](https://www.python.org/) or newer, and most of them the unpacked game: `python tools/extract_rom.py`.

## Take part

Found something that differs from the arcade game? Press **F6** at that moment. It saves the picture and the state of the game under
`build/`, which makes a mistake easy to follow. These files contain parts of the game, so please describe what you saw instead of
posting them.

If you would like to work on the code:

- [Developer guide](docs/infrastructure.md): building, tests and comparisons
- [Architecture and plans](docs/runtime-plan.md): how it fits together, and what is left, such as a Raspberry Pi Pico 2
- [Rules for contributors and AI agents](AGENTS.md)
- [Notes on every translated routine](docs/reconstruction.md) and the [inventory](docs/reconstruction-progress.md)

| Folder | |
| :--- | :--- |
| `src/recomp` | The game: the translated program, free of anything that belongs to a platform |
| `src/video`, `src/audio` | The picture and the sound chip |
| `src/runtime` | Sessions, mods, smooth and wide display, the new sound, online play |
| `src/platform/sdl3` | Window, the new renderer, sound, controls and network, and the Android app |
| `mods` | Example mods |
| `tools` | Tests, comparisons with MAME, mod tools |

## License

The code and documents of MS2EX are free to use, change and share under the [MIT License](LICENSE). It covers only what its contributors
have made. It gives no rights to *Metal Slug 2* itself, and it does not cover the screenshots in `docs/images`, which show the game's
graphics. SDL3, which the build downloads, has its own
[license](https://github.com/libsdl-org/SDL/blob/main/LICENSE.txt).

MS2EX is a fan project. It is not made, supported or approved by SNK. *Metal Slug* and *Neo Geo* are trademarks of SNK CORPORATION, and
the game, its graphics and its music belong to their owners. Please use only a ROM set that you are allowed to use.
