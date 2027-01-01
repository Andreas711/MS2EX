# AGENTS.md — Developer & AI Agent Guide for MS2EX

**Resume here.** Read [the current handoff](docs/handoff.md) before editing.
Check the live branch and changes with `python tools/dev.py status`. Treat the
handoff as a dated baseline and refresh it after meaningful work.

Welcome to the **MS2EX** codebase. This document defines the engineering principles, binary ROM formats, reconstruction methodology, and verification workflows for human contributors and AI agents working on this project.

---

## 1. Prime Directives & Constraints

1. **Strictly No CPU Emulation:**
   - This project is a **ROM-led source-level reconstruction into portable native C++20**. The plan and milestones are in [`docs/runtime-plan.md`](docs/runtime-plan.md).
   - **Never** add or link a Motorola 68000 or Z80 CPU emulator (Musashi, Cyclone, etc.), or a third-party Neo Geo / YM2610 emulator. Game code, including the Z80 sound driver, is translated to C++, never interpreted.
   - **Allowed:** native display renderers that turn the game's own display data (sprite control blocks, fix-layer cells, palette RAM, scroll and raster events) into pixels, and, after silent Mission 1 play works, native YM2610 output synthesis (FM, ADPCM-A/B) driven by the translated Z80 driver. These are HAL backends, not part of the game core.
   - MAME may only be invoked externally by standalone Python verification scripts under `tools/` to capture disposable reference traces (`build/`). A Mission 1 RAM state recorded from the user's own ROM may serve as a **dev-only** start state under `build/` until the native boot path (M4) works; it is never committed or shipped.

2. **No Approximations or Guessed Tables:**
   - **Never** invent sprite indices, animation timers, physics constants, or state transitions without tracing and fingerprinting the corresponding 68000 code or ROM data table in `241-p1.be.bin` / `241-p2.be.bin`.
   - Every new routine or ROM data table added to `mslug2_recomp_core` must have:
     1. Its exact P1 byte span and SHA-256 fingerprint registered in [`tools/recomp_registry.jsonl`](tools/recomp_registry.jsonl) and verified by `tools/audit_recomp.py`.
     2. Its evidence classification (`OBSERVED`, `SYNTHETIC`, or `REFERENCE_ONLY`) recorded in that registry, with [`docs/reconstruction-progress.md`](docs/reconstruction-progress.md) regenerated via `python tools/recomp_progress.py`.
     3. Explicit documentation of its P1 range, contract, preconditions, and unknowns in [`docs/reconstruction.md`](docs/reconstruction.md).
     4. Unit tests in [`tools/recomp_tests.cpp`](tools/recomp_tests.cpp) or [`tools/stage/`](tools/stage/) and CLI exposure in [`tools/recomp_probe.cpp`](tools/recomp_probe.cpp) when used by reference checks.

3. **Strict BYO-ROM Policy (No Copyrighted Assets):**
   - **Never** commit, track, or stage files in `ROM/` or `build/` or any binary ROM/capture formats (`*.zip`, `*.p1`, `*.sp2`, `*.s1`, `*.c1`–`*.c4`, `*.m1`, `*.v1`–`*.v2`, `*.bin`, `*.bmp`, `*.png`). The only exceptions are the README's screenshots in `docs/images/`.
   - Always run `git status` before finishing a task to verify no binary assets or temporary captures exist outside ignored directories.

4. **Silent Automated Work:**
   - Keep all automated tests, viewers, and MAME reference runs silent (`-sound none` for MAME, no audio device initialization in automated tools). Do not audition or run interactive audio tests during automated tasks.

5. **Compiler, Target & Performance Requirements:**
   - Target Platforms: **portable**. The game core (`mslug2_recomp_core`) is platform-free C++20 (no OS, SDL or windowing headers). Platform code lives behind the HAL (video, input, audio, clock, storage). Backends: SDL3 (Windows/Linux/Android/macOS) first, then RP2350 (Raspberry Pi Pico 2) and others.
   - Performance: the core must fit hardware comparable to the original Neo Geo, down to an RP2350 (2x Cortex-M33 at 150 MHz, 520 KiB SRAM). The frame path must not allocate on the heap or copy work RAM. Verification snapshots belong in the test harness, not in the runtime.
   - Accuracy: accurate mode (320x224 at 59.185 Hz, logic matching MAME frame for frame, no mods) is the default. Enhancements (widescreen, 120/240 Hz interpolation, mod packs) live in renderers and mod layers and never change accurate-mode logic. Widened-logic widescreen is an opt-in mode.
   - Language Standard: **C++20** (`/std:c++20` or `-std=c++20`).
   - Build Toolchain: CMake 3.25+; Visual Studio 2022 (MSVC) on Windows, GCC on Linux, the NDK's Clang for Android.

---

## 2. ROM Set Specifications (`mslug2.zip` / NGM-2410)

Extract `ROM/mslug2.zip` into `ROM/extracted/` using `python tools/extract_rom.py`:

| ROM File | Size | CRC32 | Purpose & Format |
| :--- | ---: | :--- | :--- |
| `241-p1.p1` / `241-p1.be.bin` | 1,048,576 | `0x2A53C5DA` | 68000 Program ROM 1 (1 MB). Big-endian `241-p1.be.bin` has SHA-256 `284c415001ec89f06c004102b5b395beb20730318acd17c5b956df4c66924d48`. |
| `241-p2.sp2` / `241-p2.be.bin` | 2,097,152 | `0x38883F44` | 68000 Banked Program ROM 2 (2 MB). MetaSprites (`0x000000..0x09D0DD`), Master Palettes & LUT (`0x100000..0x11BFFF`), Stage Tilemaps (`0x11C000..0x17FFFF`), and Animation Scripts (`0x1EC800+`). |
| `241-s1.s1` | 131,072 | `0xF3D32F0F` | Fix Layer 8x8 4bpp Tile ROM (4,096 tiles, 32 bytes/tile). |
| `241-c1.c1` .. `241-c4.c4` | 8,388,608 each | Various | Sprite Graphics C-ROMs (32 MB total, 262,144 16x16 4bpp planar tiles). |
| `241-m1.m1` | 131,072 | `0x94520EBD` | Z80 Sound Driver & YM2610 ADPCM-A Descriptor Table. |
| `241-v1.v1` & `241-v2.v2` | 4,194,304 each | Various | YM2610 ADPCM Audio Sample ROMs (8 MB total, 4-bit ADPCM-A). |

---

## 3. Architecture of `mslug2_recomp_core`

### 3.1 Core Modules (`include/mslug2/recomp/` & `src/recomp/`)

- **`rom_identity.h` / `rom_identity.cpp`**:
  - Defines the expected `241-p1.be.bin` byte size (`1,048,576`) and SHA-256 digest.
- **`cartridge.h` / `cartridge.cpp`**:
  - Reconstructs cartridge entry and system routines (`coin_sound_entry`, `demo_end_entry`, `poll_sound_status`, `dispatch_sound_command`, `enqueue_sound_command`, `init_sound_queue`, `submit_sound_request`, `handle_player_start`, `commit_pending_players`, `check_player_active_or_pending`, `request_players`, `mark_user_initialized`, `init_frame_state`).
  - Reconstructs player animation track initialization, pointer selection, script progression, clock/delay consumption, secondary offset composition, mirrored sprite X-origin calculation (`P1 0x07AD56..0x07AD63`), running state setup/tick/velocity, and jump velocity/phase/collision handoff routines.
- **`stage_data.h` / `stage_data.cpp`**:
  - Reconstructs P1 stage-map descriptors (`read_stage_map_descriptor`), P1 stage palette tables (`read_stage_palette_table`), P2 column-major 16x16 map cells (`read_stage_map_cell`), and P2 signed-offset master palette LUT conversion (`read_master_palette`, `translate_palette_word` centered at `P2 0x114000`).
  - Reconstructs sprite-map rectangle clipping (`clip_stage_map`, `P1 0x096C62..0x096CC7`), ordinary map cell upload plans (`plan_stage_map_upload`, `P1 0x096CCC..0x096D67`), map-window origin and layer setup (`stage_window_origin`, `setup_stage_layer`), and 4,096-byte terrain collision grid initialization, ROM uploads, and actor overlay plans (`clear_stage_terrain_grid`, `plan_stage_terrain_upload`, `plan_stage_terrain_clear`, `prepare_terrain_overlay`, `plan_terrain_overlay`, `apply_terrain_overlay_plan`).
- **`motion.h` / `motion.cpp`**:
  - Reconstructs fixed-point object motion refresh and velocity advance (`refresh_motion`, `advance_motion`, `P1 0x002EDA..0x002F59`), coordinate reference rebasing (`rebase_motion`, `P1 0x098594..0x098643`), motion boundary clamping (`bound_motion`, `P1 0x0984B8..0x098593`), and player collision status flag commits (`apply_player_collision_status`, `P1 0x099E12..0x099E79`).
  - Reconstructs terrain collision grid indexing and lookup (`terrain_grid_offset`, `lookup_terrain_grid_cell`, `P1 0x0974BC..0x097569`), cell group remapping and decoding (`resolve_terrain_group`, `decode_terrain_cell`), surface orientation lookup (`terrain_surface_orientation`, `P1 0x0979D8..0x097A25`), horizontal and vertical shape distance dispatchers (`terrain_horizontal_shape`, `terrain_vertical_shape`), shape direction filtering (`filter_terrain_shape`), retained-shape velocity projection (`project_terrain_velocity`, `P1 0x097A26..0x097C91`), step splitting (`split_terrain_step`), per-axis solver paths (`advance_open_terrain_x`, `advance_shaped_terrain_x_same_cell`, `contact_terrain_x_at_surface`, `contact_terrain_y_at_surface`, `contact_terrain_y_same_cell`, `advance_shaped_terrain_y_same_cell`, `advance_terrain_x_across_empty`, `advance_terrain_x_across_cell`, `advance_terrain_y_across_cell`, `solve_terrain_x_bounded`, `solve_terrain_y_bounded`, `solve_terrain_x_step`, `solve_terrain_y_step`), the outer multi-step X/Y collision loop (`solve_terrain_collision`, `P1 0x098156..0x0981F1`), and post-loop ground-snap probe and status commit (`probe_terrain_ground_snap`, `commit_terrain_ground_snap`, `P1 0x09845C..0x098663`).

- **`game_picture.h` / `game_picture.cpp`**:
  - What the game wants to be seen, in its own terms: figures, planes, letters, hot air. The translated code fills it in if `CartridgeRam::picture` is set. No game code may read it, and it must not change what the game does or how many cycles it counts.

- **`campaign_*.cpp`, `campaign_actor.h`, `campaign_services.inc`** (`src/recomp/`):
  - Object states, animation callbacks and stage hooks of Missions 1 to 6 and the endings, named by address (`f_XXXXXX`), drafted by a private tool from the disassembly and compared with MAME. `campaign_dispatch.cpp` maps addresses to them. Read "Later missions" in [`docs/reconstruction.md`](docs/reconstruction.md) before changing them, and compare every change with `tools/check_actor_states_reference.py`.

### 3.2 Display & Runtime Layers (`src/video/`, `src/runtime/`, `src/platform/`)

- **`mslug2_video`** (`lspc.h`, `reference_renderer.h`): the LSPC register and VRAM model and the pixel-exact scanline renderer. Any change must keep `python tools/check_display_renderer.py` exact on every capture.
- **`direct_picture.h`** (same library): draws the core's `GamePicture` without that chip model, an option. Keep `python tools/check_direct_picture.py` passing after any change to either, and after new code in the core that writes to the video chip.
- **`mslug2_audio`** (`ym2610.h`): the native YM2610 synthesis. The Z80 driver that feeds it is `recomp/sound_driver.h` in the core. Any change to either must keep `python tools/check_sound_driver.py` passing.
- **`mslug2_runtime`** (`bios_system_io.h`, `game_session.h`, `sound_system.h`, `start_state.h`, `file_storage.h`): the BIOS input model, the session that runs native frames and raster interrupts, the sound CPU and chip, the dev start state and the ROM files.
- **Enhancements**, all off by default and never part of the core: mods (`mods.h`, `mod_rules.h`, `mod_files.h`, `mod_menu.h`; [`docs/modding.md`](docs/modding.md)), the
  smooth and the wide display (`smooth_display.h`, `smooth_screen.h`, `video/moving_picture.h`; [`docs/smooth-display.md`](docs/smooth-display.md), [`docs/widescreen.md`](docs/widescreen.md)), the online game (`rollback.h`,
  `session_machine.h`, `online_game.h`, `online_menu.h`; [`docs/online.md`](docs/online.md)), the new renderer, the direct picture and the new sound (`video/scene.h`, `src/platform/sdl3/card.h`, `video/direct_picture.h`, `sound_mixer.h`; [`docs/new-engine.md`](docs/new-engine.md)) and players 3 and 4 (`second_pair.h`; [`docs/modding.md`](docs/modding.md#four-players)). The smooth display and the online game rest on `GameSession::save` and `restore`: everything of a session that
  changes from period to period belongs into `SessionState` or `SoundState`. Checks: `check_mods.py`, `check_smooth_display.py` (also with `--wide`), `check_online_game.py`, `check_four_players.py`, `check_engine.py`, `check_direct_picture.py`.
- **Memory in the frame path**: lists of translated code are `FrameList` (`recomp/frame_list.h`), never `std::vector`. `heap_probe` fails if a second pass through the same play asks the heap for anything.
- **`include/mslug2/hal/`**: the interfaces a platform implements (`VideoOutput`, `AudioOutput`, `InputSource`, `Clock`, `Storage`, `TileSource`, `BackupMemory`, `Datagrams`).
- **`player_options.h`, `game_menu.h`** (runtime): every choice of the player and every key, under the names of the command line's options, and the menu that changes them (Escape). A new option belongs into the
  table of `player_options.cpp`: the menu, the command line and `save/options.txt` take it from there. Tests: `options_tests`.
- **`touch_controls.h`** (runtime): fingers instead of keys, on Android and with `--touch`. The app is described in [`docs/android.md`](docs/android.md); check: `check_android.py`.
- **`src/platform/sdl3/`**: the SDL3 backend and the `MSlug2` executable, on Android the app's library. It is the only one of these layers that may include SDL or OS headers.

---

## 4. Graphics & Hardware Mathematical Specs

### 4.1 Master Palettes & 68000 Signed LUT Formula (`P2 0x100000..0x11BFFF`)
- Raw palette words are stored in `P2 0x100000..0x113FFF` (linear 15-bit RGB555, `0x0000..0x7FFF`).
- SNK placed a 65,536-byte hardware color translation table at `P2 0x10C000..0x11BFFF` centered at **`P2 0x114000`**.
- The original 68000 routine (`P1 0x001B00..0x001B29`) doubles the raw word into a signed 16-bit displacement `int16_t(uint16_t(raw_word << 1))` and indexes relative to `P2 0x114000`:
  - `raw_word < 0x4000` -> `0x114000 .. 0x11BFFE`
  - `raw_word >= 0x4000` -> `0x10C000 .. 0x113FFE`

### 4.2 C-ROM 16x16 4bpp Sprite Tile Planes & P2 MetaSprites
- **Pair 1 (`C1` / `C2`):** Tiles `0x00000 .. 0x1FFFF`; **Pair 2 (`C3` / `C4`):** Tiles `0x20000 .. 0x3FFFF`.
- Odd ROMs (`C1`, `C3`) store bitplanes 0 and 1; Even ROMs (`C2`, `C4`) store bitplanes 2 and 3.
- Bytes `0..31` encode the right half (`X = 8..15`); bytes `32..63` encode the left half (`X = 0..7`).
- P2 MetaSprites (`P2 0x000000..0x09D0DD`) store `num_rects`, `attr_byte` (`(attr & 0x30) << 12` tile MSB), and sub-rectangles with signed `(rel_x, rel_y)`, `(width, height)` in 16x16 tiles, and column-major 16-bit tile LSBs.
- For horizontally mirrored sprites (`P1 0x07AD56..0x07AD63`), the original code complements the signed X offset before subtracting the rectangle width (`origin_x - rel_x - rect_w_px - 1`).

---

## 5. Build, Audit & Verification Workflow

Start with `python tools/dev.py status` and read [docs/infrastructure.md](docs/infrastructure.md).
Give each concurrent agent a separate Git worktree and its own real `build/` directory.
Use `python tools/dev.py protect` before large edits. Never instrument tracked source by
overwriting it and restoring an earlier copy. Use `tools/stage/groups.inc` and
`tools/stage/*.cpp` for stage tests. The original test runner remains `tools/stage_tests.cpp`.
Use `python tools/dev.py build`, `python tools/dev.py test` and `python tools/dev.py verify`.
Launch only the versioned executable listed in `build/launch/Release/current.json`.
Register new fingerprints and evidence once in `tools/recomp_registry.jsonl`, which supplies
the audit, progress and actor census scripts. Regenerate both progress reports and check
the dispatch labels against the newly built probe. Direct CMake invocations bypass
the CLI lease. Keep them separate from concurrent CLI operations.

### Building & Running Unit Tests
```powershell
python tools/dev.py build --jobs 4
python tools/dev.py test
python tools/dev.py verify
python tools/dev.py test --suite all
```

Use `python tools/dev.py build --headless` for a build without SDL3.
Use `python tools/dev.py build --configure` to enable SDL3 again.

### Playing Native Frames & Checking the Display
```powershell
# Record the dev start state and display references from a Mission 1 recording (silent MAME, output under build/):
python tools/capture_display_reference.py start --default-start 1000
python tools/capture_display_reference.py synthetic --inject
python tools/capture_display_reference.py b1500 --boundary 1500 --count 130

# Interactive play only, when requested. Use the versioned copy.
$launch = Get-Content -Raw build/launch/Release/current.json | ConvertFrom-Json
& $launch.executable

# Compare the renderer, and chained native frames, with MAME pixel by pixel:
python tools/check_display_renderer.py
python tools/check_native_display.py build/display_reference/b1500
```

### Auditing Source Fingerprints & Progress Inventory
```powershell
# Verify P1 SHA-256 and all fingerprinted routine/data spans:
python tools/audit_recomp.py

# Regenerate or check docs/reconstruction-progress.md:
python tools/recomp_progress.py
python tools/recomp_progress.py --check

# Verify ROM stage descriptors and palette tables via recomp_probe:
python tools/check_stage_rom.py
```
