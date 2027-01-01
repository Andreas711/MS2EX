# Developer infrastructure

For current priorities, read the [developer handoff](handoff.md). For playing, see the [README](../README.md) and [playing.md](playing.md).

## Using the tools

Run these commands at the root of the checkout. Use Python 3.10+ with SQLite FTS5,
CMake 3.25+ and a C++20 toolchain. The initial SDL3
build needs its source available. On Windows use Visual Studio 2022. Fresh
non-Windows configurations use Ninja Multi-Config. Windows x64 (MSVC), Linux x64 (GCC 15.2) and Android (Clang) are exercised, see "Linux" and "Android" below.

```powershell
python tools/dev.py status
python tools/dev.py protect
python tools/dev.py build --jobs 4
python tools/dev.py test --list --suite all
python tools/dev.py test recomp_stage.scheduler test_dev
python tools/dev.py verify
python tools/dev.py test --suite all --json
python tools/dev.py build --config Debug --target display_probe --target display_tests
python tools/dev.py test display_runtime --config Debug
python tools/dev.py diagnose --periods 600 --inputs '90:0:1,94:0:0,120:10,124:0'
python tools/dev.py replay --start boot --periods 600 --inputs '90:0:1,94:0:0,120:10,124:0'
python tools/dev.py benchmark --runs 3 --inputs '90:0:1,94:0:0,120:10,124:0'
python tools/dev.py index
python tools/dev.py search parse_stage_map --kind definition
python tools/dev.py search 08D2D8 --kind failure --limit 5 --json
```

Each subcommand accepts `--json`, `--config Debug|Release` and `--timeout N`
(seconds per child, capped by individual case deadlines). The timer covers elapsed
wall time. The timeout applies to process execution, excluding in-process work like
SQLite indexing. Results go to `build/dev/<command>.json`, full child output to
`build/dev/logs/<name>.log`, and unsuccessful runs with completed steps also get
timestamped JSON under `build/dev/failures/`. A later run replaces the latest
report and logs. Check stdout and exit status on usage errors or lease failures.
Exit codes are 0 for success, 1 for an assertion or replay failure, 2 for usage
or infrastructure, 3 for a timeout and 4 for compilation or linking failure.
A mixed suite reports the most serious category and preserves each result.

### Checking the start from power-on

`python tools/check_power_on.py` starts native play once at power-on, without input, and never sets it back to MAME's
state. It compares every picture of the hardware test, the logo and the first 50 periods of the attract sequence, the
system ROM's sound commands, and the complete work RAM after every logic frame of the first attract loop. A second loop starts from
other high scores and another random seed in the backup RAM, and two short recordings show the hardware test of a formatted and of a new memory card. It
makes the five recordings at the same time (some minutes, 850 MB) and deletes them when everything matches. It needs
`ROM/extracted/sfix.sfix`: `python tools/extract_rom.py --system-zip PATH/neogeo.zip`.

### Checking whole missions

`python tools/check_full_play.py` compares long play: all six missions, each from power-on into the next one, or to the
ending and back to the title, the attract loop without a touch, a coin in seven different frames of the title, and a coin and
a Start during play in a wait that begins just after its VBlank (`--coins`: only the last three). MAME plays a script of buttons once, silently. Native play then gets the same buttons and is
**never set back**. Work RAM and VRAM must agree at every wait of the frame root. Everything takes about nine minutes with
`--jobs 5`; recordings are deleted when everything matches (up to 250 MB each under `build/full_play/` until then).

- `--missions 3 --seed 7` plays one mission differently, `--players 2` with two players, `--frames N` for longer.
- `--report build/native_capture_report.txt` compares **what you played yourself**: press F6 in `MSlug2`, then run it. A stop's
  `build/native_stop_report.txt` works too. MAME starts from native play's state shortly after your first game began.
- A script of your own works too; the head of `tools/reference_full_play.lua` describes the format.

- `--settings difficulty=8,lives=5,blood=on` plays with other operator's settings. They go into the backup RAM of the original, where the system ROM's
  menu leaves them, and to native play. Names and values: `include/mslug2/runtime/operator_settings.h`.

Buttons belong to logic frames, not to display periods, so both sides see the same ones in the same frame. The scripts come from
`tools/play_scripts.cpp`, a machine player that follows the camera's script. It writes work RAM to get everywhere: health,
position, lives, and the mission to begin with. All those writes are in the script and reach the original in the same frame.
How long each frame takes is copied from the recording, because the boss tune's delay (P1 `0x00170E`) counts display periods.
The output says separately how often the pacing model alone would have been right, for the frames that stay the same with it, and how much longer or shorter the game would be.

A `DIFF` line in `build/full_play/NAME/follow.log` names the place `<entry>.<frame>` and the bytes as recorded/after the frame/before the next.
`display_probe follow ... <entry>.<frame>=FILE` saves native work RAM there.

### Checking the ROM as a graph

These two need no play. They answer "is there code we have not translated" and "which way out of which branch has been compared".

`python tools/rom_graph.py` (3 seconds) disassembles the player's ROM with MAME's `unidasm`, starting at the vectors and the cartridge header,
and follows every branch, call, jump table and address of code that stands in data. It fails if an instruction it reaches is in no
registered translation, or if data names something that looks like code and is not in the list of known exceptions at the head of the
script. `--sound` does the same for the Z80 program.

`python tools/check_branches.py` runs one frame of an actor, or one animation callback or stage hook, in silent MAME and natively from
the same work RAM, and compares complete work RAM, the video writes and the actor to go on with. MAME also records **which way each branch went**. The output
says how many of the graph's branch outcomes were taken in a run that was equal on both sides.

- A case is a line `ID PC A6 A0 IMAGE [OFFSET=BYTE]...`, hexadecimal: an image of 64 KiB of work RAM and changes to it. A0 is `-` for an
  actor's state. The images and cases are recorded from the player's own ROM and stay under `build/`. Without arguments the script takes
  `build/branches/cases/*.txt`.
- Run it once at a time: two runs write into the same folder and spoil each other's images.
- `--search SECONDS` looks for work RAM that takes a branch the other way. It needs `python tools/dev.py build --target branch_search` once: the
  core with counters on its edges, whose work RAM notes what was read. The search changes the numbers that a comparison has seen, or lets
  an actor live on by itself. What it finds goes through MAME like any other case. With `--each` it counts for every state and callback by
  itself, so that shared code is tried from every place that uses it.
- `--random COUNT` makes that many changed states for every routine, whichever branches they take, and `--platforms SEED` puts moving platforms
  at random beside the actors that use the terrain. Both look for wrong **combinations**: every branch by itself can be right and the
  result still wrong. The fault at moving platforms of 2026-12-26 was of that kind.
- `--items SEED` lets the players pick up every item of the ROM's table: with weapons, ammunition, vehicles, the coins' chain and their bouncing at
  random. The bots of the scripted games never collected two coins within 15 frames, so that chain had not been compared before.
- `--sprites SEED` draws every sprite of the ROM once, mirrored, shrunk, cut and with full lists at random.
- `--keep FILE` writes the fewest cases with the same coverage, `--missing FILE` the outcomes that are left, `--next FILE` where to search next.
- `--why [FILE]` says why nothing took the outcomes that are left, and writes those without a reason to FILE (`build/branches/open.txt`); about three minutes. It fails if MAME took
  one that is said to be impossible. Two sources:
  - `tools/prove_branches.py` works out from the ROM what every register, stack place and field of the actor can hold at every instruction, from every entry, and
    lists the ways that no work RAM opens. It knows nothing about other actors or global variables, so what it does not prove may still be impossible. It never claims a way that MAME took: the 25,740 taken
    ones were the test.
  - `tools/branch_reasons.txt` holds the reasons found by reading the code. Put a way there only if the code shows it.
- Whole games count too: `python tools/check_full_play.py --edges` records their branches under `build/branches/plays/`, for games that were exact.

A case that a search made up may be impossible in play. The report therefore separates `DIFF` (both ran, results differ), `native declines` (native play
stops with the address) `the original loses its ROM bank` (a full sprite list) and `only the original fails` (an address error or an endless loop in the original). Look at each `DIFF` before
calling it a fault; known ones are in [reconstruction.md](reconstruction.md), "Checked as a graph".

### Checking the system ROM's part

`python tools/check_system_return.py` compares what the host does in place of the system
ROM with silent MAME: the return after a game and after the attract sequence, the logo,
coins, credits, Start and the title clock. It makes its captures on first use with
`tools/capture_system_return.py` (about 1 GB under `build/system_return/`, safe to delete)
and takes about a minute after that. Name cases, sessions or scenes to run only those.
The scenes and the case whose names begin with `card` have a memory card in the slot: saving, declining, a new card, loading and choosing a
mission, a second save, a damaged record, and the reminder of the card after a game. `--card new|empty|FILE` of the capture tool puts it in.
The scenes `tutorial`, `opening`, `play` and `demo2` compare work RAM and VRAM at every root wait of HOW TO PLAY, of
the Mission 1 opening, of random-button play and of the second attract demo with the high scores and title after it. A
frame that took the original more than two periods is played on its own from the state before it, and only its work RAM
is compared. The result line counts those as overruns. The system ROM's button, Start and coin bytes are compared
around the same VBlank there, everything else after the same logic frame. Buttons that change after the last VBlank the original saw before
a wait are left out of that run, and a coin still in the slot at its start counts as paid.
The scenes run through `GameSession`, as the game does, so they also find errors that the single-frame checks miss.
`--random solo:31 --random continues:32 --random two:33` plays new random buttons, coins and a second player. Three of
them take about five minutes, less when started side by side, and about 400 MB each. Raise the seeds to look for new
errors: the first ten found four, and the next three found two more.
`display_probe playsystem` prints the same variables for any native run.
`--random solo:11:2.1` starts in Mission 2, area 1. `--invincible` keeps the player alive, `--last N` sets the length, and
`--start STATE` plays from a saved 64 KiB start state, which is loaded into MAME through `--load` of
`capture_system_return.py`. That tool's `--pokes` sets single bytes. The delay before a boss tune is not compared, because
the original also counts its late periods there (`tune_delays`).

### Checking the sound

`python tools/check_sound_driver.py` compares the sound with silent MAME in about 15 seconds: the translated Z80 driver
with every register write of the original, the native YM2610 with MAME's output, and the sound commands of native play
with the game's. It makes its recordings on first use with `tools/capture_sound_reference.py` (650 MB under
`build/sound_reference/`, safe to delete, about two minutes). Name recordings to check only those.
Two of the recordings, `random_songs` and `random_effects`, write random values into the driver's voices and tracks, in both, to
reach what no song in the ROM reaches. `python tools/rom_graph.py --sound --missing` lists the branches no recording has taken.
Neither script nor `sound_probe` opens a sound device: MAME writes a file, and the probe compares numbers.

`sound_probe session ROM/extracted boot 3000 - build/out.pcm` writes the sound of a native run as 16-bit stereo.
`sound_probe synth ... --solo N` renders one voice of a recording alone, which finds the voice behind a difference.
The run may also start from a 64 KiB start state (`sound_probe session ROM/extracted STATE.bin 1000 - out.pcm`). It
prints a `COMMAND <period> <code>` line for every sound command and, when a sample starts, `SAMPLE` with its number;
`capture_sound_reference.py --session SCRIPT` records the same script in MAME for comparison.
`MSlug2` opens a sound device only in interactive play. `--periods`, `--unpaced` and `--capture-at` keep it silent, as does
`--silent`.

### Checking mods, smooth display, wide picture and online play

These parts are not the original's, so MAME has nothing to say about them. What is checked is that they leave the game alone, and that they
do what they promise. None of the checks needs MAME, a window or a sound device.

| Command | What | Time |
| --- | --- | --- |
| `build/Release/mod_tests.exe` | mod format, rules, menu, PNG and WAV readers, the places of players 3 and 4, with synthetic data | 1 s |
| `python tools/check_mods.py` | the real ROM set: every sprite, tile, letter and palette of four moments, all 284 sounds, the example mods | 1 min |
| `python tools/check_four_players.py` | the mod for four players: bots through all areas of all missions, joining, leaving and Game Over, smooth and wide display, copies of a session, a recording of the real program | 1 min |
| `build/Release/smooth_tests.exe` | the picture whose parts move, its wide sides, the view, pacing, copies of a session | 1 s |
| `build/Release/archive_tests.exe` | the reader for `mslug2.zip`: every cut and every flipped bit of a small archive. With `ROM/mslug2.zip ROM/extracted` also: both give the same game | 1 s |
| `build/Release/window_tests.exe` | the SDL3 window in several shapes, read back (SDL's dummy driver, for the new renderer hidden windows: nothing on the screen); not in a headless build | 15 s |
| `python tools/check_smooth_display.py` | all missions with and without the smooth display: RAM, sound and unmoved picture equal in every period; gaps | 1 min |
| `python tools/check_smooth_display.py --wide` | the same with the wide picture: its middle is the original's; where the scenery ends, where the view jumps | 2 min |
| `build/Release/direct_tests.exe` | the picture without the video chip: figures of all sizes, planes, letters, hot air, a full list, against the chip's model | 1 s |
| `python tools/check_direct_picture.py` | the [direct picture](new-engine.md) in all missions against the chip's model, pixel for pixel: also smooth, wide, with four players, changing during play; RAM and sound unchanged | 2 min |
| `python tools/check_engine.py` | the [new renderer and the new sound](new-engine.md) in all missions: the graphics card's pictures pixel for pixel, the voices added up; RAM, picture and sound of the game unchanged. Without a graphics card it skips the pictures | 90 s |
| `build/Release/heap_probe.exe ROM/extracted [MISSION] [PERIODS] [SEED] [game \| smooth \| wide \| direct \| direct-wide]` | whether the frame path asks for memory: random play of one mission (0: all), then the same again, which has to do without the heap. `smooth` and `wide` draw two pictures per period with that display as well | 3 s for all, with 3,000 periods |
| `python tools/build_shaders.py --check` | whether `card_shaders.inc` belongs to `card.shader` | 1 s |
| `build/Release/online_tests.exe` | a made-up game over bad networks: loss, damage, forgery, leaving, refusing | 1 s |
| `python tools/check_online_game.py` | all missions by two machines over simulated networks against one machine; two real programs on 127.0.0.1 | 1 min |

`python tools/mod_tool.py` helps to write mods ([modding.md](modding.md)). `display_probe playsmooth` writes smooth pictures of any
moment of an input script, `playwide` wide ones, `play_scripts wide` samples of a whole mission, `play_scripts direct ... "" FOLDER` the picture where the original's chip left out most, beside its own, `modmenu` and `onlinemenu` draw the menus. `MSlug2 --record FILE` writes every change of the controls at once,
which is what is left when the program hangs; `display_probe play ROM/extracted machine N @FILE out.bin` replays it (`boot` if it began with the
mission menu). The probe plays without slowdown unless the entry `0:slowdown=1` says otherwise. `0:four-players=1` switches the mod on.

If you need two copies of a session's state for something new, use `GameSession::save` and `restore`: they copy everything that
changes, and `smooth_tests` and the online check would show a member that was forgotten.

### Original pacing

`MSlug2` slows down where the original's 68000 did ([runtime-plan.md](runtime-plan.md), "Original pacing"); `--no-slowdown`
or key F3 during play turns that off, and every frame of play then takes two periods. Reports note the switches as
`<period>:slowdown=0` or `1` in the input script, which `display_probe` understands. A frame whose VBlank interrupt itself takes about a period also reads the buttons one VBlank later, as the
original does (`starts_late`). `display_probe` and `sound_probe` keep the fixed cadence unless `--original-pacing` comes before the
command. Much of the translated code counts its own cycles (`CartridgeRam::cycles`); a table holds the rest of each state. After a change to
`original_pacing.cpp` or to code that counts, run `python tools/measure_frame_cost.py check`. When **more** code counts, run `count`, `table` and `check`
in this order: `count` plays the long recordings natively and notes how much of each actor's cost is counted now. `fit` prints the constants of the
interrupt and the staging. The games in `KEPT_OUT` are not used for the table, only to judge it. `check_branches.py --platforms 1 --shared 1` (or `--shared 1` alone, without the moving platforms) compares the cycles that
the shared routines count with the original's, one call at a time. A routine that begins to count belongs into `SHARED` there and into `run_shared` in `branch_search.cpp`. Its
recordings are under `build/frame_cost` (safe to delete, one to two minutes of silent MAME each to make again).

### Finding and proving missing states

`python tools/play_survey.py --missions 1 --seeds 45` cold-boots silent runs with
seeded random pad input and tallies the handlers that stop them. It ranks what to
translate next. It does not compare anything with MAME.

A cold-booted run rarely gets past the first half of a mission. `--starts DIR` plays from every recorded start state
`start_*.bin` in a directory instead, and `--players 2` adds a second random player:
`python tools/play_survey.py --starts build/mission1_starts --periods 1200 --seeds 3 --players 2`.
The start states come from `capture_display_reference.py start --default-start N`. `--area N` begins in a later area of the
mission, and `--invincible` keeps the player alive so that a run gets further.

A script may begin with `0:save=HEX`, the high scores and random seed that a power-on finds, and `0:card=HEX`, the memory card in the slot (no digits: a new
one). An operator's setting is an entry of the same kind, `0:difficulty=8`. `MSlug2` writes all of them into its reports.
Input scripts of the probes are comma-separated: `period:pad[:start[:pad2]]` (hexadecimal bits) and
`period:address=byte`, a work RAM write. `@FILE` reads them from a file.

`display_probe playstates ROM/extracted boot PERIODS SCRIPT DIR PER_STATE` plays and keeps the work RAM right before an actor's
frame, up to PER_STATE images of every state. `display_probe crawl ROM/extracted LIST DIR CHAINS FRAMES PER_STATE SEED` varies the
actors of such images and follows them into states no run entered. `check_actor_states_reference.py --family captured
--images DIR` compares one frame from each image with MAME, and `--callbacks` does the same for animation callbacks
(`actorcallbackbatch` in `recomp_probe`). A frame that native play refuses is run in MAME anyway, and the report says whether the
original runs it or ends in a 68000 exception. Many older states have two translations: the
game runs the one in `campaign_*.cpp`, and `--second` compares only that.
`display_probe playboth` plays with both and reports frames in which they differ.

`python tools/check_actor_states_reference.py --image <ram.bin>:<actor hex>` does.
It enters each state of a family from captured work RAM, varies the actor's fields
by seed, and compares complete work RAM and video memory writes with silent MAME
for every frame. Use
`--family captured` to run an image's own actor, and `--state` and `--set` to pick
a state and its fields. `--family name` drives the high-score name entry with random
buttons, and `--family prop` the breakable prop `0x0657C4`. The families `hider`, `grenadier`, `vault`, `charger`, `segment`, `tank` and `turret`
drive Mission 1 states with fields that suit them, and `mission2` those of Mission 2, among them the player's mummy and fat forms. `--keep-declined DIR` saves the state before a frame that declines. Survey runs and play reports supply the images. Keep one
run near 2,000 frames, which takes about a minute with six MAME processes.

### Independent agents and recovery

1. Check `git status --short` and `git worktree list`. Assign one writer to
   each checkout for the entire task. Start from a reviewed commit with
   `git worktree add -b task/name ../MSlug-name HEAD`. This excludes local
   uncommitted edits. Arrange a reviewed handoff before depending on them.
2. Work inside the new checkout. Keep its own real `build/` and private
   capture outputs. Never share a writable cache, executable directory or source
   path. Supply local ROMs and any necessary reference fixtures independently.
3. Run `protect` before risky edits. The local manifest maps paths to content
   in `build/dev/objects/<sha256>`. For automated rewrites, prepare a separate
   candidate and run `python tools/dev.py replace tools/example.cpp build/candidate.cpp --sha256 <original-digest>`.
   The digest comes from the pre-edit manifest. For recovery, compare the saved
   object to the live source and reconcile any newer changes first. Never blindly
   restore a saved tree. Keep important backups independently of disposable builds.
4. Verify in the owning checkout, review the diff and agree on integration.
   Inspect ignored files too before requesting approval for any cleanup.
   No automatic commits, pruning or deletion. The OS lease covers cooperating
   commands for their lifetime. Editors, raw CMake and external scripts can bypass it.
   If interrupted, check for surviving compiler processes before rebuilding.

### Builds and replays

Use `build --target stage_tests` for local test edits and `build` for the full
developer set. Multiple `--target` flags are supported. `build --headless`
disables SDL in the cache. Use `build --configure` to enable it again. Neither
tests nor replays implicitly rebuild. Always rebuild the selected configuration
after a source change. For interactive play only, run the executable named by
`build/launch/Release/current.json` from the checkout root. A running version
keeps its directory, so the next build can go on while somebody plays. Leave
the old `build/agent-playable/` tree alone.

The comparisons with MAME need your own copy of it. They take it from `--mame`
and `--rompath`, from the environment variables `MSLUG_MAME` and
`MSLUG_MAME_ROMS`, or from the `PATH`.

Automated runs are headless and silent. Replays accept `--start boot`, `attract`
or a private start file, and `--inputs '@path/to/inputs.txt'` or inline
comma-separated period and hex input fields. See `tools/regressions.json` for
exact paths and requirements. Extract your own ROM set using
`python tools/extract_rom.py`. The Mission 1 recording, display references and
F6 reports are local verification inputs. Missing prerequisites are reported
as infrastructure failures. None of these assets belong in Git.

## The registry of translated code

`tools/recomp_registry.jsonl` lists every translated routine and table: id, kind, offset in the ROM, length, SHA-256 and evidence. It feeds
`audit_recomp.py`, `recomp_progress.py` and `actor_census.py`. Add one row per new span, document its contract and tests in
[reconstruction.md](reconstruction.md), rebuild the probe and run:

```powershell
python tools/check_registry.py --probe build/Release/recomp_probe.exe --sync
python tools/recomp_progress.py
python tools/generate_progress_html.py
python tools/dev.py verify
```

`--sync` adds missing dispatch labels only. Review the difference: it cannot tell a routine's provenance, contract or evidence.
`generate_progress_html.py` writes a page with a searchable list to `build/progress.html`.

## Making a release

```powershell
python tools/dev.py build
python tools/make_release.py
```

This writes `build/release/MS2EX-<version>-windows-x64.zip` and prints its SHA-256. The version is the one in `CMakeLists.txt`. The archive
holds the program, SDL3, the licenses, the example mods and a folder `ROM` with a note, never anything of the game. The C++ runtime is
linked into the programs (`CMAKE_MSVC_RUNTIME_LIBRARY`), so that they start on a computer without Visual C++; the script refuses a build that
needs it. Try the archive in an empty folder outside of the repository before you publish it: with and without a `mslug2.zip`.

`python tools/make_release.py --linux FOLDER` packs `MS2EX-<version>-linux-x64.tar.gz` from the folder with a Linux build's `MSlug2` and
`libSDL3.so.0`. It refuses programs that need glibc newer than 2.38 or a libstdc++ of the system. glibc links every function in its newest version,
so a newer glibc on the build computer can raise the limit again; `CMakeLists.txt` leaves out the five functions of 2.43 for that reason.

`python tools/make_apk.py --key FILE.jks` makes the Android app `MS2EX-<version>-android.apk` ([android.md](android.md), "Building the app"). Every version for
other people has to be signed with the same key, or phones refuse the update.

## Android

`make_apk.py` builds both processors under `build/android/<abi>` with the NDK, without Gradle. `check_android.py --serial DEVICE` compares a phone or an emulator with
this computer; run it after every change of the core, the renderer, the sound or the compiler's options. The emulator covers x86 only: the ARM program has to
be tried on a real phone.

## Linux

The programs build with GCC on Linux, too (the packages are in the [README](../README.md#linux)). `-fwrapv` is set for every compiler but MSVC, because the 68000 and the
translated code wrap around. The largest source file needs more than 1 GB of memory to compile: use few jobs on a small computer.

The checks accept the Linux programs with `--probe`, `--tool` and `--game`. MAME's recordings can come from another computer: `check_power_on.py` and
`check_full_play.py` keep them with `--keep`.

## Memory checking

A build of its own with AddressSanitizer finds reads and writes beyond the end of something. It is about ten times slower. In PowerShell, after an ordinary build has fetched SDL3:

```powershell
cmake -S . -B build/asan -G "Visual Studio 17 2022" -A x64 "-DFETCHCONTENT_SOURCE_DIR_SDL3=$PWD/build/_deps/sdl3-src" "-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc /fsanitize=address /Zi"
cmake --build build/asan --config Release --parallel 4
```

Its programs need `clang_rt.asan_dynamic-x86_64.dll` from the compiler's folder beside them, and more stack than usual: `editbin /STACK:33554432` for each. The checks take them with `--tool`, `--tools`,
`--probe` and `--game`, for example `python tools/check_four_players.py --tools build/asan/Release --frames 1000`.

## Known failures

Two cases of the regression suite, `slope_melee` and `upper_body_2703`, replay recordings of old builds whose input no longer leads to the same
place. They need files that are only on the computer where they were recorded, and are reported as missing elsewhere.
