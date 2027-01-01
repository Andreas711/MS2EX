# Developer handoff

Read [AGENTS.md](../AGENTS.md) first.

## Current direction

The display mismatch of 2026-12-23 is resolved and its task list outdated. **The mismatch is closed.**
The old slope-melee and upper-body recordings remain available as regression
coverage. Neither is assigned as an active bug.

### 2027-01-02: release 0.5.0

Holds the section below. All three downloads were tried as a player would: unpacked into a fresh folder, without and with `mslug2.zip`, and on a virtual phone as an update of the signed 0.4.0.

- **Android:** `check_android.py` passes. It plays Missions 2 and 5 with the direct picture as well now.
- **Linux:** the unit tests, `check_direct_picture.py --frames 1500`, `check_display_renderer.py`, `check_sound_driver.py`, `check_native_boot.py`, `check_mods.py`, `check_four_players.py --frames 1500`, `check_smooth_display.py --wide --frames 1500`, `check_online_game.py --frames 1500`, and `card_probe` with Vulkan's software driver: 600 pictures without a wrong pixel. `heap_probe` was not run there again, see below.
- **Online:** 0.5.0 and 0.4.0 played together on one computer, each as the host once, and had the same memory.
- **Found by the other compilers:** `mslug2_video` needs the core, and `CMakeLists.txt` did not say so; only the linker on Linux minds. And `direct_tests` took it for granted that the original clears the rest of every strip. Its count of strips begins with what the sorting left behind, so the one that it leaves out can come in any picture. The test clears that one itself now: 9,000 pictures of random figures, no difference.

### 2027-01-01: the picture without the video chip (0.5.0)

`--direct-picture`, and **Direct picture** in the menu, off by default: the picture comes from the game's own description of it instead of the model of the video chip. What it does, how it works and its limits: [new-engine.md](new-engine.md).

- The core tells `GamePicture` what is to be seen in the sprite list (`0x07A87E`, `0x07EC2C`, the VBlank flush), in the map and tile upload (`0x096C62`, `0x096CCC`, `0x096B50`), in the hot air (`0x053A9E`) and at the end of a scene (`0x0027F4`). Without `CartridgeRam::picture` it does exactly what it did.
- `ReferenceRenderer`, `MovingPicture` and `DirectPicture` share how a row of a tile becomes pixels (`src/video/tile_row.h`).
- **Two faults of the smooth and the wide display corrected on the way,** neither in the original's picture: strips of one figure beside the picture stood in the wrong order in every other picture, and after a change of scene columns that the game had put away, at x = 480, came back for a moment when hot air followed: the wide picture showed them at the left, the smooth one let them slide in (`MovingPicture::put_away_`).
- **Checked on Windows:** `check_direct_picture.py`, `check_engine.py` (also with the direct picture), all unit tests, `dev.py verify`, `check_display_renderer.py`, `check_full_play.py --frames 1500 --seed 31`, `check_power_on.py`, `check_native_boot.py`, `check_sound_driver.py`, `check_smooth_display.py --wide`, `check_mods.py`,
  `check_four_players.py`, `check_online_game.py` with one side drawing directly, `heap_probe` with `direct` and `direct-wide`: no request.
- **Not tried:** play by a person, and a real phone.
- **Next, if wanted:** mods with artwork that is sharper, has more colours or is transparent. `DirectPicture` is the place: it knows whole figures, not only strips.

### 2027-01-01: release 0.4.0

Holds everything below up to 0.3.0. All three downloads were tried as a player would: unpacked into a fresh folder, without and with `mslug2.zip`, and on a virtual phone as an update of the signed 0.3.0. `check_android.py` passes there. On Linux
the unit tests, `check_display_renderer.py`, `check_sound_driver.py`, `check_native_boot.py`, `check_mods.py`, `check_four_players.py`, `check_smooth_display.py --wide`, `check_online_game.py` pass, and `card_probe` with Vulkan's software driver: 400 pictures without a wrong pixel. Not tried: the new renderer on Linux with a graphics card, 0.4.0 on a real phone.

**Open:** with GCC's library `heap_probe` still finds requests in Missions 2 and 6, 36 and 10 of 32 bytes each in 1,500 periods of the game itself. They are probably the larger `std::function` objects named below; on Windows there are none.

### 2026-12-31: a new renderer and a new sound (0.4.0)

`--new-renderer`, `--light`, `--tube`, `--new-sound`, `--music`, `--effects`, `--room`, `--soft-samples`, and the same in the menu. Off by default. What they do, how they work and their limits: [new-engine.md](new-engine.md).

- Outside the core except for one read-only question, `SoundDriver::voices_of_songs`. `Ym2610::render` can write down its voices; without a log it does what it did. The HAL is unchanged.
- `MovingPicture::draw` and `read_scene` share how pieces are found (`visit_pieces`), so that one cannot forget what the other has.
- SDL 3.2.8 ignores where the picture begins in the first drawing of a new renderer: `set_presentation` sets the viewport as well. That also corrects the first picture of the usual renderer.
- **Checked:** `check_engine.py` (28,800 pictures and 14,400 periods of sound), all unit tests, `dev.py verify`, `check_display_renderer.py`, `check_sound_driver.py`, `check_smooth_display.py` with and without `--wide`,
  `check_mods.py`, `check_online_game.py`, `check_four_players.py`, `check_power_on.py`, `check_full_play.py` for all missions. Two real programs online with different renderers. Android's library builds; on Linux the changed files compile with GCC.
- **The first version of the new sound was a mistake:** its filter for the samples was always on and took away 8 to 15 dB above 9.5 kHz, which sounds like a low bit rate. Now nothing changes the sound unless chosen: the filter is the
  option **Soft samples**, the echo begins at 0, and instead of a limiter with 0.2 s of recovery only peaks are rounded. `check_engine.py` compares the strength above 9.5 kHz as well.
- **Not tried:** the sound by ear and long play by a person, other graphics cards, Linux and Vulkan there, a card that really gives up during play.
- **Found on the way and closed, a fault of the comparison:** `check_full_play.py --missions 5 --seed 9` differed in one byte, the credit digit in the corner (`VRAM 0x747D`) in logic frame 2.651. The script changes the controls at the frame
  root's wait. In frame 2.650 that wait began in line 42 of the picture, after the VBlank interrupt of the same period had read the coin slot (line 37). So MAME counted the coin in the next interrupt, when the next frame had drawn the
  credits. `display_probe follow` gave native play the new controls for the interrupt before, and native play showed the digit one frame early. The same with a Start: 755 bytes. Now that interrupt gets the controls from before the wait
  (`run_period`, `at_vblank`, for this tool only). The game's code and play are unchanged. `check_full_play.py --coins` has both cases (`late_coin`, `late_start`).
- `check_system_return.py` could stop with a Python error on new recordings: when the machine restarts at power-on, the first copy of `reference_system_return.lua` wrote the rest of its lines into the file of the second. Now it writes each line at once.

### 2026-12-31: new games compared, no heap in the frame path, the slowdown beside the rebels (0.4.0)

- **Accuracy:** twelve random games that were never played before, all missions, `--seed 1231 --players 2` and `--seed 1232`: 204,025 of 204,025 logic frames equal MAME's. With the final code
  again Missions 3 and 6 of seed 1232, Missions 1, 2, 4 and 5 of `--seed 1240 --frames 8000` and Mission 1 of `--seed 1250`: all exact. Then all six missions of `--seed 1251`: 102,013 of 102,013, and with the model's own lengths each mission takes the original's time to within 0.06 %, with 99.0 to 100 % of the frames at the right length.
- **No heap:** a period took 8 to 13 requests, up to 110 in one, nearly all for lists in the core. They are `FrameList` now (`recomp/frame_list.h`), whose memory is kept. `heap_probe` plays a mission twice: the second time without a single
  request, in all missions, also for 9,000 periods. The smooth and the wide display ask for nothing either (`heap_probe ... smooth`, `wide`). Not covered: the larger `std::function` objects that GCC's and Clang's libraries may put on the heap. The store keeps about 700 KB, too much for an RP2350
  ([runtime-plan.md](runtime-plan.md)).
- **Slowdown:** seed 1232 had only 80 % of Mission 6's frames at the right length. The player stood beside sunbathing rebels, whose cost was one average. Their code counts its cycles now, and so do the routines that they share with many others: is a
  player there, is one in reach, has the actor left the screen (`0x0022D4`, `0x0032A8`, `0x003400`, `0x003462`, `0x0030B2`, `0x003170`, `0x078678`, `0x08C6B6`, `0x08C848`, `0x08FC02`, `0x092882`, `0x09F1BC`). `check_branches.py --shared`
  compares each with MAME. It also found the scripts' calls of `0x04A606` 408 cycles short. The table was made again; 20 games are as good as before or better, one stuck game lost 1.5 points ("Original pacing" in [runtime-plan.md](runtime-plan.md) says why). The game's logic is unchanged.
  The figure of `check_full_play.py` was misleading besides: it went on comparing lengths after the two games had parted. Now it scores only frames that are still the same, and prints the difference in time: at most 0.23 % in these two games.
- **Mission 1 was too short with the slowdown,** by up to 0.73 % (`--seed 1240 --frames 8000`). Four things were not counted: the path scripts (`0x010DEC`, `0x011018`), a second native copy of the map drawing (`0x096C62`, called by `0x0A12BA`), the heat shimmer's
  part of the VBlank interrupt (`0x0537EC`), and 15 cycles of every raster interrupt. The table was made again with that game among its sources. The five recorded games of Mission 1 are now between 0.06 % short and 0.08 % long; `m1_1250`, played
  afterwards and kept out of the table, has exactly the original's 18,915 periods, with 98.7 % of the frames at the right length. Played on with the model's own lengths, seed 1240 went from 97.6 to 99.2 % (0.03 % short), seed 1250 has 98.8 % (0.02 % short). What is left there, in case somebody wants the rest: the start prompt (`0x099062`) writes its text uncounted, up to 6,200 cycles in one frame of 64.
- **Online:** a slowdown that differs gives another game from the same controls, so `kVersion` is 2. 0.4.0 and 0.3.0 refuse each other with a message. `check_online_game.py` gives its two real programs more time, since a
  busy computer made them miss the old limit.
- **Found on the way, a quirk of the original:** when the display list is full, `0x07A87E` returns without switching P2's bank back. The original then reads scripts in the second bank from the first and would run its random numbers from there. That
  needs more than 256 sprites or 380 columns of tiles in a frame; no game has come there. Native scripts and random numbers go on with the right bank; the map's upload follows the number at `0x100014`, as the original's would. `check_branches.py` lists such made-up cases as "the original loses its ROM bank", also when the work RAM image comes from after such a frame.

### 2026-12-31: faults looked for, and speed (0.4.0)

Read again, compiled with AddressSanitizer, given broken files and packets, and measured. The game's own code (`src/recomp`) is unchanged.

**Faults that were there in 0.3.0:**
- A mod whose `mod.txt` is not saved as UTF-8 and names a file with an umlaut ended the program without a word, as did `--save`, `--mods-dir` and others with letters that Windows' language does not have. The command
  line is UTF-8 on Windows, too (`SDL_main.h`), `to_path` and `shown` never throw, and what still goes wrong is shown in a window. A broken mod no longer keeps the others from loading.
- Operator settings with impossible bytes, from a damaged file or the other player of an online game, were read beyond the end of a table. `OperatorSettings::read` takes only what the menu could have set.
- A sprite that another line of a mod had written over could be read beyond the ROM. Rules whose names contain each other twice could take gigabytes (`kMostOps`). A ZIP of a few bytes could claim 4 GB.
- `options.txt` and other small files were written in place: switching off at that moment lost them. Now `write_file` writes a new file and renames it.
- After the graphics driver was exchanged or crashed (`SDL_EVENT_RENDER_DEVICE_LOST`) the window stayed black. When the window went to a screen of another rate, the smooth display kept the old one.
- Looking for the other player by name asked the name server again for each knock and held up the picture.
- The smooth display had room for fewer pieces per actor than a picture can have.

**Speed** on the development PC, 1,000 periods of random play, four runs each: an ordinary period 1.1 to 0.73 ms, the wide picture 3.7 to 2.6 ms, smooth and wide with four pictures of 896 lines about a third less. Drawing takes less, everything
else the same (0.23 ms). `ReferenceRenderer` draws a tile's 16 pixels at once, `MovingPicture` paints in bands that fit the processor's cache. Starting from the ZIP: unpacking 350 to 270 ms.
- Old against new: 1.98 million lines of random video memory, 10 thousand million scaled pixels, and whole games plain, smooth, wide and with four players give the same pictures.
- Against MAME: `check_full_play.py --seed 977 --frames 5000`, 30,012 logic frames of Missions 1 to 6 exact; `check_display_renderer.py`, `check_power_on.py`, `check_system_return.py`, `check_sound_driver.py` pass.
- Also: all unit tests, `check_mods.py`, `check_smooth_display.py` with and without `--wide`, `check_online_game.py`, `check_four_players.py`, `dev.py verify`. With AddressSanitizer: unit tests, random play
  of all missions, smooth, wide, four players, and 280,000 broken archives, options, settings, mods and online games without a fault.
- Android's library builds. On Linux the changed files compile with GCC and `archive_tests` passes; the whole program was not built there.
- **Not tried:** a real driver crash and a real second screen (`window_tests` sends SDL's events), the packets' path to a real name server.

**Known and left:** leaving while the other player is still being called lets that one wait up to 20 seconds.

### 2026-12-31: the menu with all options

- **Escape** opens `GameMenu`, now the menu of every platform. It has all options of the command line but those for tests, and every key and button (`PlayerOptions`, one table).
  What is chosen there goes to `save/options.txt`; `save/display.txt` of version 0.2 is taken over once. The command line counts more and is not kept. Escape no longer closes the program.
- Player 2 can have keys on the keyboard. At first there are none.
- A gamepad opens the menu with its left shoulder button (`pad-menu`) and controls all of it. `window_tests` presses the buttons of SDL's virtual gamepad.
- SDL can announce one gamepad twice when it is connected while the program runs and its buttons have to be found out first. Up to 0.3.0 it then was players 1 and 2 at once. Now each is opened once (`test_connecting`).
  Tried with SDL's virtual gamepad, not with a real one.
- F3, F7 and F9 are also the first lines of the mod list. The window's title is only the name.
- The operator's settings, scores and the card are taken at each new game (`use_choices` in `main.cpp`). Automated runs read and write nothing of it.
- `options.txt` lies beside the ROM folder that was found, or in the current directory with `--roms`. **A test with real key presses needs `--roms` and a directory of its own**, or it changes the player's choices.

### 2026-12-31: Four players, a mod

`--four-players`, or the fourth line of the mod list (**F4**). For players: [modding.md](modding.md), "Four players". The code is `SecondPair` (`runtime/second_pair.h`).

- The game knows two players by fixed addresses: directors `0x1011F4`, `0x10129C`, actors `0x101494`, `0x10153C`, and 18 ranges of variables for exactly two (`kVariables`). The second pair has four ordinary places of the object
  list and a copy of these variables. While one of its actors runs, both pairs' records and variables have changed places, and every address of them in work RAM with them.
- Actors of nobody run for the nearer pair, a vehicle for its driver's. What such an actor does to all players at once is repeated for the other pair on a copy of work RAM.
- **The core only asks `NativeActorHost::runner` and `camera_players`.** Both are null without the mod; then no line of it runs.
- Its own solutions, not the original's: the lower display, "3UP" and "4UP" over new soldiers, the choice of a soldier 32 lines lower, a second round of the prisoner tally, rejoining after GAME OVER while others play.
- Everything that changes is in `SecondPair::State`, a part of `SessionSnapshot`. So the smooth display, going back and recordings work. Online games switch the mod off: packets carry two players.
- **Checked** by `check_four_players.py`: all areas of all missions with and without invincibility, vehicles, five special cases, smooth and wide display, copies, a recording of `MSlug2`. Longer games by the same bots
  ran through Missions 4 to 6, their endings and into a new game. All other checks run without the mod and give what they gave before.
- With four, at least 24 places of the object list stayed free where 30 did with two. With the original's slowdown, 3,000 frames took 8 % (Mission 1) and 17 % (Mission 3) longer.
- **Not tried:** four gamepads, and people. MAME cannot confirm any of it. Online play for four would need packets for four and a decision who waits for whom.

### 2026-12-31: Android

An app for Android 8 or newer, for ARM and x86 processors of 64 bits. What it does and how it is built: [android.md](android.md).

- New: `TouchControls` and `GameMenu` (runtime), `phone.cpp` and `android/` (SDL3 backend), `tools/make_apk.py`, `tools/check_android.py`, `touch_tests`. `--touch` tries the controls on a computer.
- Clang's library has no `from_chars` for floating point: `mods.cpp` reads seconds itself. One narrowing in `stage_data.cpp` became a cast.
- SDL tells only an event watch that the app is in front again, not the queue, and keeps the letterbox's viewport after its logical presentation is switched off.
- **Compared on a virtual phone** (Android 15, x86-64) with Windows: unit tests, 1,500 periods of each mission with wide and smooth display, an online game over a simulated
  network, 4,000 periods of sound, picture, work RAM and video RAM, and eight pictures of the logo are the same. A Windows host and the virtual phone played one online game with the same
  checksums. Every menu, the keyboard, leaving and coming back, turning the phone round, quitting and the choice of a wrong and a right ZIP file were tried by touch.
- **On a real phone** (ARM) an earlier build runs fine. **Not measured there:** its speed and the comparisons of `check_android.py`. Not tried: a gamepad. A camera cut-out was tried with Android's simulation of one.
- Published since 0.3.0. **Every version has to be signed with the same key**, which is kept outside of the repository.

### 2026-12-30: Linux

The programs build with GCC 15.2 on Linux x64 (Ubuntu 26.04 inside of WSL), with X11, Wayland, PulseAudio, PipeWire and ALSA in SDL3. How to build and pack them:
[infrastructure.md](infrastructure.md), "Linux" and "Making a release".

- The source needed small corrections only: jumps over an initialisation, `std::min`, `std::max` and `std::clamp` with two types, a hexadecimal number that ran into a `+`, a missing include.
  GCC and Clang get `-fwrapv`, since the 68000 and the translated code wrap around.
- `MSlug2` finds `libSDL3.so.0` beside itself and has the C++ runtime inside. It starts with glibc 2.38 or newer.
- Compared with the same tools as on Windows: the 103,938 logic frames of `check_full_play.py` are exact, and the 14,440 cases of `check_branches.py` give the same lines. Sound, renderer,
  power-on, native boot, return to the system ROM, smooth and wide display and online game pass. Pictures of `MSlug2` in an X11 window (Xvfb) equal those on Windows.
- A Linux host and a Windows guest played one online game on one computer with the same checksums.
- `MSlug2` also runs in a window of WSLg. **Not tried:** a computer that runs Linux by itself, a gamepad, Clang, an ARM processor.
- With GCC's address and undefined-behaviour sanitizers: the 14,440 branch cases, the 18 sound checks and the native boot of all six missions run without a report.

### 2026-12-30: first release

- The project is called **MS2EX**, its programs and libraries `MSlug2.exe` and `mslug2_*`.
- License: [MIT](../LICENSE).
- The [README](../README.md) is for visitors; the options are in [playing.md](playing.md).
- **Download:** `tools/make_release.py` packs a ZIP file that runs without Python or Visual C++ ([infrastructure.md](infrastructure.md), "Making a release"). `FileStorage` reads
  `mslug2.zip` as it is (`runtime/zip_file.h`, by checksum, so the names in it do not matter); `ROM/extracted` still comes first if it is there. If the game is missing, a
  message box names the folder. The C++ runtime is linked into the programs, and `SDL3.dll` is built without the folder names of the computer (`/d1trimfile`); the script
  refuses a file that breaks either.
- **Menus** (missions, mods, online): the letters keep their dark edge (pixel value 7 of the cartridge's fix tiles), which had been filled with the text's colour. They are drawn on a
  layer over any picture (`draw_layer`, `SmoothDisplay::show_menu`), so that the wide and the smooth display go on behind them. Before, an open menu brought back the original's
  picture, stretched to the window.
- **Screenshots** for the README are in `docs/images/`: pictures of `play_scripts wide` (seed 1), each pixel enlarged four times. The one with four players is period 6530 of `play_scripts four ROM/extracted 1 2 2300 5 SCRIPT wide,pictures=DIR:6530:1000`. After a change of a menu, make its picture anew. They are the only pictures of the game that belong
  in the repository.

### Completed 2026-12-30: the wide picture (M7)

This was the last open part of M7.
**F9**, `--wide`: 320 to 448 pixels on a line, as the window's shape asks for, always filling it. Off by default, remembered, together with smooth display,
mods and online play. The guide with the technical part is [widescreen.md](widescreen.md).

- The game's logic, work RAM and sound are untouched. `SpriteLog` keeps the strips and scenery columns that the game leaves out beside the picture, only while the wide display is on.
- The black columns 0 and 39 of the fix layer are left away. Wipes go on over the sides.
- Where the scenery ends, the view stays with the end and shows more of the other side (`MovingPicture::best_view`); where there is a little less scenery than the window
  needs, the window stretches the picture (Missions 1, 2 and 5, about 6 % at 16:9). Pictures that were painted for the original's screen (title, How to Play, Soldier Select) are not stretched: they stay in the
  middle, and their outermost strips go on to both sides (`View::continued`). A rule that also took the end of the ground plane for an end was tried and removed: ground with holes scrolls past in Missions 1 and 4, and the view jumped.
- `check_smooth_display.py` now fails for gaps of more than 12 pixels in over 2 % of the pictures. Before it failed for any gap in over 12 %, which the four scenery layers on the
  train of Mission 3 exceed with single pixels, with and without the wide picture.
- Looked at in samples of all six missions with bosses, stage changes, the attract loop, the ending, the credits and Game Over.
- Where a stage's map ends, the places of a scroll plane keep old columns. `shows_old_column` leaves them out (since 0.2.2): boss of Mission 1, end of Mission 2's last climb,
  end of Mission 5's first street. In 196,000 periods of nine games nothing else changed, and the original's picture not at all.
- **Known limits:** the game still puts in and takes away enemies by the old edges, and some shots end there. Widened logic would be a mode of its own that changes the game; not begun.
- **Not tried:** real play by a person in a window or full screen. The program ran silently in all modes (`--wide`, `--wide --smooth`, `--smooth`, none) and saved the right pictures.

Results:

- Against MAME: `check_full_play.py` 102,013 logic frames of Missions 1 to 6 with the ending exact, `check_power_on.py`, `check_system_return.py`, `check_display_renderer.py`,
  `check_sound_driver.py` PASS, `check_branches.py` 14,440 cases and `--sprites 1` 15,621 cases agree.
- The wide display beside a session without it, all six missions (255,078 periods): RAM, sound, the original's picture and the middle of the wide one equal in every period.
  Once play has begun the view jumps only where the scene changes.
- `smooth_tests`, `window_tests`, `check_smooth_display.py` with and without `--wide`, `check_mods.py`, `check_online_game.py`, registry, audit and `dev.py verify` PASS. Of the regression suite only
  the two old recordings `slope_melee` and `upper_body_2703` fail, with the same messages as before.

**Pace online** (since 0.2.3). In a game between two computers in one house, with 0.2.2, one of them ran at 97.3 % speed. The other one could wait for only 1.5 %, ran up to 10
periods ahead and had to go 4 to 10 periods back for every change of the other player's controls, which looked like jitter. Two changes:
- `OnlineGame::slow_down_ns` learns how much slower the other machine is and goes at its pace; the sound follows (`AudioOutput::set_speed`). `test_slow_machine` in `online_tests`.
- `FramePacer::leave_out` drops a picture when the next one is due already. Before, 2.4 late pictures a second on a 60 Hz screen with the smooth display slowed the whole game
  to 97.3 %; that this was the cause on that computer is likely, not measured. `test_late_pictures` in `smooth_tests`.

With 0.2.3 on both, the same two computers play smoothly. The packets are the same, so 0.2.0 to 0.3.0 play together.

Next candidates: an online game between two houses; the Linux version on a computer of its own; a Clang build and macOS; heap use in the frame path; M8 (RP2350); widened logic as a mode of its own.

### Completed 2026-12-29: mods, 240 Hz and online play (M7)

All three are off by default, and none is part of the core.

- **Mods** ([modding.md](modding.md)): `mods/<name>/mod.txt` with values, texts, colours, pictures, sounds and rules; **F4**, `--mods`. Five examples. `mod_tests`,
  `tools/check_mods.py`, `tools/mod_tool.py`.
- **Smooth display** ([smooth-display.md](smooth-display.md)): sprites and backgrounds between the game's 30 pictures per second, at the screen's rate; **F7**, `--smooth`, `--rate`.
  `smooth_tests`, `tools/check_smooth_display.py`.
- **Two players over the network** ([online.md](online.md)): directly from one computer to the other over UDP, with rollback; **F8**, `--host`, `--join`. `online_tests`,
  `tools/check_online_game.py`: all six missions, two machines up to 110 ms apart (one way) with loss and jitter, equal one machine in RAM, picture and sound. Two real programs have played on one
  computer. **Not tried:** two computers, a router, a gamepad in such a game, and how it feels.

For the last two a session can be copied: what changes from period to period is now in `SessionState` and `SoundState` (`GameSession::save`, `restore`).

Found on the way: the walk of a player who is a mummy (P1 `0x09334A`) never ends with left and right pressed at once, in the original's code as well. The keyboard never let that through, and online
input is filtered now too ([reconstruction.md](reconstruction.md)).

Results with the final code (launch copy `e401131323a525f5`):

- Against MAME, without mods: `check_full_play.py` Missions 1 to 6 (102,013 frames) and `--coins`, `check_system_return.py`, `check_power_on.py`, `check_sound_driver.py`, `check_display_renderer.py`,
  `check_branches.py`: everything exact, as before.
- `check_mods.py`, `check_smooth_display.py`, `check_online_game.py`, `mod_tests`, `smooth_tests`, `online_tests`, `rom_graph.py` and `dev.py verify` pass.
- `dev.py test --suite unit` and `--suite regression`: the same 3 failures as before (`slope_melee`, `upper_body_2703`, `test_compare_reference`).
- `check_power_on.py` needs about 1.2 GB free, and fails with an empty `FAIL:` without it.

### Completed 2026-12-29: the branches that nothing had compared

At the start 2,237 of the 26,788 ways out of a branch had no comparison with MAME. Now 1,048 are left (96.1 % compared), and
849 of those have a reason: proved from the ROM by the new `tools/prove_branches.py`, or read from the code and written down in `tools/branch_reasons.txt`.
**199 ways (0.7 %) have neither.** `python tools/check_branches.py --why` prints the reasons and writes the open ones to `build/branches/open.txt`
([infrastructure.md](infrastructure.md), "Checking the ROM as a graph"; [reconstruction.md](reconstruction.md), "Checked as a graph").

Faults found on the way, all fixed and tested: the redrawing of the windows under a menu window that closes (`0x07A428`), a stop when `0x011DBA` asks for the time left of an
animation that has just ended, and a stop at `0x0023B0` as an actor's state.

The last rounds (aimed walks, 6,680 states with several inputs changed at once) closed one or two ways each and showed no difference. More of the same is not worth the time. What could still help: a proof
that follows global variables and other actors, not only the actor itself.

Results with the final code (launch copy `1ce751083f2fd664`):

- `check_branches.py`: all 14,440 states agree. One state was dropped: its parent pointer led to an address where no hardware answers, and the original itself went one way or the other there.
- `check_full_play.py`: Missions 1 to 6 (102,013 frames) and the attract loop with coins, every frame exact. `check_system_return.py`, `check_power_on.py`, `check_display_renderer.py`,
  `check_sound_driver.py`, `rom_graph.py` and `dev.py verify` pass.
- `dev.py test --suite unit` and `--suite regression`: the same 3 failures as before (`slope_melee`, `upper_body_2703`, `test_compare_reference`).

### Completed 2026-12-28: the operator's settings

Nine launch options, `--lives`, `--difficulty`, `--continues`, `--play-time`, `--blood`, `--demo-sound`, `--how-to-play`,
`--show` and `--language`, set what the operator's menu of the system ROM would (`runtime/operator_settings.h`; [reconstruction.md](reconstruction.md), "Operator's settings"). The
defaults are unchanged. No game code had to change: it read the settings already. Reports and input scripts carry them as `0:difficulty=8`.

Whole games against MAME, with the same settings in its backup RAM (`check_full_play.py --settings`), every frame exact: nine games over Missions 1 to 6
(168,021 frames; difficulty 1, 2, 3, 7 and 8, lives 1, 9 and 99, red blood, the four languages, the endings in Portuguese, Spanish and Japanese), a Game Over with continues off (10,774),
the attract sequence without its sound and HOW TO PLAY (1,282) and a player's report with settings (6,482).

The slowdown model was wrong in 9 % of the frames of one of these games, a machine player stuck in one place of Mission 6: a scene on the edge of a period and an average that is 0.5 % of a
period too high ("Original pacing" in [runtime-plan.md](runtime-plan.md)). It is now one of the games that only judge the model, which brings the figure for all games from 99.17 to 98.82 %. The model is unchanged.

Not there: the menu itself, a file that keeps the settings, and the switches on the board (free play, test mode).

Also fixed: `play_scripts session` took a report's `0:card=` for a button. It now refuses sessions with a memory card, which `check_full_play.py --report` cannot compare.

### Completed 2026-12-28: the small gaps against the arcade machine

What became of each small difference that was left:

- **High scores** stay between launches: `save/mslug2.sav`, `--save FILE`, `--no-save`. `hal::BackupMemory` stands for the machine's backup RAM.
- **Slowdown**: 99.17 % of 318,671 recorded frames take exactly as many display periods as in MAME, 99.20 % in the seven games that the model has not seen (before: 81 to 99 % per game). The translated code now counts its own 68000 cycles where actors share it, and the table only holds
  the rest ("Original pacing" in [runtime-plan.md](runtime-plan.md)).
- **Memory card**: the load and save questions, stage select, the reminder after a game and the hardware test of a card equal MAME's in seven scenes, 2,767 frame root waits.
  `--card FILE`; no card is the default ([reconstruction.md](reconstruction.md), "Memory card and menus").
- **Heat shimmer**: no gap. Its phase depends on where the VBlank interrupts the 68000, and two sessions of the original differ in it as well.
- **"The operator's test menu"** was the wrong name. It is a debug menu of SNK's developers, which no machine that was sold can open. It and its rooms are translated and compared
  one state at a time. Native play does not run the pause it opens from. The operator's real menus belong to the system ROM and are not part of the game's code.

New files: `runtime/memory_card.*`, `hal/backup.h`, `recomp/campaign_menus.cpp`, `recomp/terrain.*`, `tools/memory_backup.h`.

Results with the final code:

- `check_full_play.py`: Missions 1 to 6 (102,015 frames), the attract loop (1,282) and a coin in seven frames of the title: every frame exact.
- `check_power_on.py`: 758 of 758 pictures, 1,220 of 1,220 logic frames of the first attract loop, 1,218 of 1,218 with other high scores, 32 of 32 pictures each with a formatted and a new card.
- `check_system_return.py`: all seven cases, four sessions and eleven scenes exact, the seven card scenes with 2,767 of 2,767 waits of the frame root among them. Seven waits in
  four scenes could not be compared, because the original's wait there was over before it began (late frames in a row), or the frame was too long.
- `check_branches.py`: the 13,751 states of the corpus agree. With the developers' menu in the graph that is 24,551 of 26,788 ways out of a branch (91.6 %). The shared routines
  with their cycles: 4,000 calls beside moving platforms and 15,621 drawings of every sprite without a difference (in 65 of the first both sides, or the original alone, fail); at random (`--shared 7`) 4 of 13,751 differ or are declined, all from states that play cannot hold
  ([reconstruction.md](reconstruction.md), "Terrain code block by block").
- `check_sound_driver.py`, `check_display_renderer.py`, `check_native_boot.py`, `rom_graph.py` and `dev.py verify` pass.
- `dev.py test`, all suites: the same 3 failures as before (`slope_melee`, `upper_body_2703`, `test_compare_reference`) with the same messages; everything else passes.

Not covered: the developers' menu has only been compared one state at a time; cards that are full, write-protected or pulled out during play; nobody has tried any of this by hand yet.

Next candidates: M7 of the runtime plan (240 Hz first, then widescreen and mods); GCC and Clang builds; heap use in the frame path (`EventScriptMachine` in `stage_data.cpp` keeps a
`std::vector`); M8. Free play and test mode, the switches on the board, are not supported.

### Completed 2026-12-26: the ROM checked as a graph, branch by branch

The ROM can be checked by its structure rather than by playing, in two steps
([infrastructure.md](infrastructure.md), "Checking the ROM as a graph"; results in [reconstruction.md](reconstruction.md), "Checked as a graph"):

1. **Is everything translated?** `python tools/rom_graph.py` follows every branch, call, table and pointer. 110,419 of 110,457 instructions are in registered
   translations. The other 38 are SNK's debug menu (translated since, see above), two pieces nothing names, and data that decodes as code. Outside the graph 3,530 bytes in 46 places look
   like code, but nothing leads to them.
2. **Does every branch go the right way?** `python tools/check_branches.py` runs single routines on work RAM made for the purpose, in silent MAME and natively, and
   counts which way each branch went in runs that were equal. 24,546 of 26,566 ways out of a branch (92.4 %) are compared;
   whole games alone reach 66.4 %. Of the other 2,020, 976 are in the actors' code, the rest in code or for sprite sizes that this game does not use.

Faults it led to, all fixed:

- **Moving platforms.** The terrain driver `0x0982E2` ended in the wrong frame of reference, so a player beside a platform's wall could land on it, or miss it, wrongly.
  Every branch by itself had agreed. A two-player game with a new seed showed it (Missions 3 and 4, from the 7,343rd and 8,867th frame on).
- **The last life's weapon** (`0x09000C`) with fewer than 30 free actors: the original goes on writing to the spare actor `0x1015E4`; native code left those writes out. Nothing draws that actor.
- **The visibility test** (`0x0030B2`, `0x003170`) takes the sign of a wrapped 16-bit difference. Native code compared signed numbers. This shows only more than 32,000 pixels away.
- **Work RAM** now wraps every index at 64 KiB (`WorkRam`), as the hardware does. Until then one list position could have led outside the array, though not in play.

What the graph cannot show, as the first fault proves: branches that are right one by one can be wrong together. `--platforms` and `--random` compare combinations.

| Check | Result |
|---|---|
| States from the branch search, for every state and callback by itself (`--each`) | 103,684: 55 differ |
| Random states (`--random 20`) | 74,012: 7 differ |
| Moving platforms at random (`--platforms`) | 35,000: none differs |
| Every sprite of the ROM (`--sprites`) | 15,621: none differs |
| Every item, picked up by either player, with the coins' chain (`--items`) | 70,000: none differs |
| Last aimed search, with tighter limits | 18,476: 5 differ, all in the memory card rooms |
| The corpus in `build/branches/cases` (one minute) | 13,751: all agree |
| Two-player games with new seeds 31 and 32, all six missions | twelve games, every frame exact |

Every kind of difference was looked at. Apart from the memory card rooms, none is a state that play can hold: full sprite lists, pointers that lead elsewhere, numbers beyond a
table ([reconstruction.md](reconstruction.md), "Differences that remain"). The search now avoids them. In about 2 % of the states the original itself crashes or
never ends; those say nothing about native code.

### Completed 2026-12-25: whole missions against MAME, and the slowdown measured again

`python tools/check_full_play.py` plays a script of buttons from power-on in silent MAME and natively, and compares work RAM and VRAM at
every wait of the frame root. Native play is **never set back**. A machine player (`tools/play_scripts.cpp`) makes the scripts; it writes health,
position and hits to work RAM, in both. Usage: [infrastructure.md](infrastructure.md).

Results with the final code (one entry of the frame root's wait = one logic frame; from power-on unless it says otherwise):

- `check_full_play.py`: Missions 1 to 6 (16,002 frames each, 22,003 for Mission 6 with the ending and the next game), the attract loop (1,282) and
  a coin in frames 2, 34, 35, 36, 61, 90 and 91 of the title: every frame exact.
- Twelve more games with seeds that had not been played before, one and two players, every mission: 204,024 of 204,024.
- Longer recordings, replayed: one game through all six missions and the ending 52,227 of 52,227; two players in Mission 6 30,003 of 30,003; a session like
  a person's, started from a saved state 16,465 of 16,465.
- `check_power_on.py`, `check_system_return.py`, `check_display_renderer.py`, `check_native_boot.py`, `check_sound_driver.py` and `dev.py verify`
  pass. `dev.py test --suite all`: the same 3 failures as before (`slope_melee`, `upper_body_2703`, `test_compare_reference`).

What these games do not show: the scripted player cannot be hurt for long and strikes enemies through work RAM, so it does not meet every state (a seed may spend
most of its frames in one area); pictures and sound are compared by the other checks, not here (VRAM is).

What it found, all fixed (details: "Found by long play" in [reconstruction.md](reconstruction.md)):

1. A rebel's spring used 0 instead of the follow centre's X while no player was on the field (`0x08C6D2`).
2. An actor that left while it had children went on with the rest of its state in the same frame (`0x002372`, `actor_left`). This was general:
   it concerned every state that runs another one.
3. A coin on every other frame of the title **stopped native play**. The wait for the previous sprite list (`0x07F994`) was missing.

Slowdown: the old "96.2 %" came from short scenes and did not hold for long play. The cost table is made from 82 recordings now, with a cost per sprite
for some states. In the twelve games above, which the table had not seen, 81 to 99 % of the frames got the original's length (Mission 3 is the worst). This was improved on 2026-12-27, see above.

Known and left as it is: two bytes in one frame after a coin in the first VBlank of the title ("Joined-on frames" there); how long a frame takes is copied from the recording in `check_full_play.py`, so that check says nothing about the slowdown.

Next candidates: more seeds (`--seed N`, `--players 2`), since seeds never played before found the second fault and the one at moving
platforms (above); then the list further below.

## Start a session

Run from the repository root in PowerShell.

```powershell
python tools/dev.py status
git log -5 --oneline
python tools/dev.py protect
python tools/dev.py build --jobs 4
python tools/dev.py test --list --suite all
```

Check any prior report you need before invoking `test`, including `--list`.
The CLI replaces `build/dev/test.json` on each successful invocation.
Test logs are in `build/dev/logs/`. Game reports are in `build/play_reports/`.
Check dates, input origin and build revision before interpreting a capture.
If a report predates the fix, verify the behavior on a fresh build.

## Working references

- [Developer workflow](infrastructure.md) covers worktrees, deployment,
  diagnostics, search, replay commands and exit codes. Keep one writer per
  worktree and its own `build/`. Never run `build/diagnose_stage_test.py`,
  which overwrites source files.
- [Regression fixtures](../tools/regressions.json) lists the required paths.
  Keep start states paired with their own inputs. Use cold boot for normal
  play and recorded states only for verification. Keep automated runs silent.
- [Runtime plan](runtime-plan.md) describes the
  intended milestones. Confirm outstanding work against current code with
  `python tools/dev.py search`, the [registry](../tools/recomp_registry.jsonl)
  and relevant tests. Document new ROM contracts in [reconstruction.md](reconstruction.md).
- After meaningful work, record the date, tested revision, scope, commands,
  observed results and next actionable step here. Remove obsolete priorities.
  Leave long-term measurements in the infrastructure report.
