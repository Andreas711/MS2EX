# MS2EX on Android

The app is the same game as on a computer, with controls on the screen.

- **Needs:** Android 8 or newer and a 64-bit processor (ARM or x86), which most phones since 2017 have.
- **Asks for** no permission but the network, which only the online game uses.

## Installing

1. Download `MS2EX-…-android.apk` from the [releases page](https://github.com/Andreas711/MS2EX/releases/latest) with the phone and open it.
   Android asks whether the browser or file app may install apps, because this one does not come from a store.
2. Copy your own `mslug2.zip` (NGM-2410) to the phone, for example into `Download`.
3. Start MS2EX, tap **Choose the file** and pick `mslug2.zip`. The app checks it and keeps a copy, so you only do this once. You can
   pick a `neogeo.zip` at the same time; only the picture of the hardware test uses it.

A newer version is installed over the old one and keeps everything. Removing the app also removes its copy of the game and the high
scores.

## Controls

| On the screen | |
| :--- | :--- |
| The left half | A stick in eight directions. It begins under your thumb, wherever you put it down |
| **SHOOT**, **JUMP**, **BOMB** | The buttons A, B and C. A thumb between two of them presses both |
| **COIN**, **START** | Insert a coin, start |
| **MENU**, or the phone's own back | The menu below |

A gamepad works as on a computer, and its left shoulder button opens the menu. The controls on the screen go away as soon as it is used, and come back with a touch.

| Menu | |
| :--- | :--- |
| **CONTINUE** | Back to the game |
| **CHOOSE A MISSION** | The title with a credit and the mission menu |
| **START AGAIN** | Turn the machine off and on |
| **MODS** | [Mods](modding.md); a tap switches one on or off, **BACK** starts the game with them. The first four are of the program: steady speed, [smooth movement](smooth-display.md) at up to the screen's 90, 120 or 144 Hz, the [wide picture](widescreen.md) and [four players](modding.md#four-players), who need gamepads |
| **PLAY ONLINE** | [Two players over the network](online.md), also between a phone and a computer |
| **OPTIONS** | Picture, sound, lives, difficulty, gamepad buttons and more: [Playing](playing.md) |
| **QUIT** | Close the game |

A tap on **<** or **>** changes the chosen line, and a swipe moves through a longer list. The choices are remembered. If you leave the app and come back, the game has waited, with the menu open. An online game cannot
wait: when the other player has not heard from the phone for ten seconds, they can go on alone.

## Files

The app's folder on the phone is `Android/data/io.github.andreas711.ms2ex/files`. Many phones show it to a computer that is connected
with a USB cable.

| Folder | |
| :--- | :--- |
| `ROM` | The copy of `mslug2.zip` |
| `mods` | The mods: your own ones go here, too. The app puts its examples back if they are gone, and never changes a file that is there |
| `save` | High scores and choices |

## Building the app

You need the tools for a build on a computer ([README](../README.md#build-it-yourself)), Ninja, a JDK of version 17 or newer and Android's
SDK: platform 35, build tools 35 and NDK r28. Gradle and Android Studio are not needed. Build the game once for the
computer, which fetches SDL3, and then:

```powershell
python tools/make_apk.py --sdk C:\path\to\android-sdk
```

This writes `build/release/MS2EX-<version>-android.apk` and prints its SHA-256. Without `--key` it is signed with a key for tests that is made
in `build/`. Android only installs an update that has the same signature, so an app for other people needs a key of its own that is kept
for good: `--key FILE.jks` asks for its password. The key never belongs into the repository.

`--debug` makes an app that takes the options of [playing.md](playing.md), for tests:

```powershell
adb shell am start -n io.github.andreas711.ms2ex/.GameActivity --es args "'--missions --wide'"
```

What the game says, such as a stop, is in Android's log under the name `MS2EX`.

### Checking it

```powershell
python tools/check_android.py --serial emulator-5554
```

It runs the unit tests on that device, plays all six missions there and on this computer with the same presses, with the wide and the smooth
display, and an online game over a simulated network. Sound, pictures, work RAM and video RAM have to be the same. It needs a computer
build, the extracted ROM set, and the programs of the device in `build/android/<abi>`, which `make_apk.py` and a build of all targets
leave there.

### How it is made

- `src/platform/sdl3` is the same backend as on a computer. `phone.cpp` has what only a phone needs: choosing the game, unpacking the
  mods and the log. `android/` holds the manifest, the icon and `GameActivity.java`, which extends SDL's activity.
- `runtime/touch_controls.h` turns fingers into the pads of the machine, and `runtime/game_menu.h` is the menu of all platforms. Both are free of
  the platform and tested by `touch_tests` and `options_tests`. **`--touch`** shows them on a computer, for the mouse or a touch screen.
- `char` has no sign on ARM. Every Android build gets `-funsigned-char`, the emulator's x86 build as well, so that a test there says something about a
  phone. `-ffp-contract=off` is set for every compiler but MSVC: joined multiplications round differently, and two machines of an online game
  must not differ.
