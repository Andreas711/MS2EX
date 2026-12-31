# Runtime plan: from verified routines to a playable, portable game

## 1. Where the project actually is

**2026-12-25 power-on.** Launching the SDL build or pressing F5 starts like the machine: hardware test, NEO-GEO logo,
attract sequence, no credit. `python tools/check_power_on.py` compares that with MAME from the first period to the end of
the attract sequence. Key F2 or `--missions` gives the host's quick start instead: the title with one credit, where Start
pauses the countdown for a six-mission picker. Timeout goes to Soldier Select for Mission 1.
`python tools/check_native_boot.py` exercises the title, menu, four soldiers, six area records and
Mission 1 input. The 1,500-period opening checks are silent, with no movement after soldier confirmation.
The saved-state paths below describe historical comparisons and offline verification only.

**2026-12-19 merge:** the M3 display path (the LSPC model and pixel-exact reference renderer in
`mslug2_video`, `GameSession` in `mslug2_runtime`, the HAL and the SDL3 front end `MSlug2`) is
merged with the M1 handler work; see "M3 delivered" under Status. `MSlug2` plays native frames
from cartridge power-on with live input. The frame runner has asked nothing of the heap since
2026-12-31; its work-RAM copies still have to go before it meets the portable runtime constraints.

**2026-12-19 playthrough integration:** the laser and heavy-machine-gun fire entries now route their
enemy-in-reach branches into the existing knife state, preventing a live-player stop. The Continue name-tag
setup and draw paths are translated, with synthetic tests for the glyph and palette states. A silent native
run using the recorded pad inputs, followed by Start during Continue, returned the player to an active state
and remained running for 300 further display periods (`tools/check_native_continue.py`). The Start and MVS
credit behavior has not yet been compared with a MAME Continue capture. The SDL executable also finds its
local cartridge files when launched from its build directory.

**2026-12-24 Mission 1 survey:** 72 silent cold-boot runs of random Mission 1 play (seeds 100 to 171, 6,000
periods each) had 51 survivors. After translating the remaining rebel states, the timed mine, Fio's dropped glasses
and the crouch entry, 46 of the first 48 of those seeds survived. The other two reached the high-score name entry
`0x0CC218`, which is now translated too. A finished game now returns to the system ROM, which the
session answers as recorded in MAME (attract sequence, logo, coins and credits). Random play in Missions 2 to 6 still stops
between periods 916 and 2,132 (40 runs, seeds 200 to 207).

What is native and verified against MAME:

- In an earlier Mission 1 actor census, 96.6% of actor-frames (449,644 of 465,628) dispatched to native C++ handlers. Every one
  was checked against MAME on complete work RAM.
- The frame scheduler pieces: the VBlank interrupt and game tick (`0x000EDE`, `0x001450`), the LSPC timer
  interrupt, the root-frame actor pieces (`0x0015BA..`), input polling (`0x078772..`), the mission event
  scripts and director, and the USER entry dispatcher (`0x000848`).

What is missing for a playable game:

1. **The frame loop is not yet runtime-grade.** `MSlug2` boots from the cartridge. The
   runner's allocation and work-RAM copying do not meet the runtime requirements (M2).
2. **Two display paths coexist.** The M3 reference renderer is the one the game uses and is pixel-exact on
   captured periods; the `mslug2_display` compositor is a separate, not yet pixel-exact consumer.
3. **Native boot** matches MAME from power-on. What the system ROM shows is reproduced from recordings, not translated.
4. **Untranslated or bounded gameplay paths**, including paths not exercised in the recorded Mission 1 run.
5. **Sound** plays since 2026-12-25 (M6). Its cost on small hardware is not measured.

Per-handler coverage went up steadily without producing anything playable, because items 1 and 2 were never
built. This plan makes the whole-frame runner the backbone. From M1 onward, progress is measured as
**consecutive frames played natively and matching MAME**, not as handler coverage.

## Ground rules

- Native renderers that interpret the game's own display data are allowed; CPU emulation stays banned.
- Widescreen: render-only by default; widened logic as an opt-in mode that changes gameplay.
- Audio: translate the Z80 driver and synthesize YM2610 output natively, after silent Mission 1 play works.
- Captured states remain available to offline verification tools only.

## 2. Architecture

```
            +---------------------------------------------+
            |  Game core (translated 68000 + Z80 code)    |  platform-free C++20
            |  in: pad state    out: display list, sound   |  no OS headers, no heap in the frame loop
            +----------------------+----------------------+
                                   | HAL interfaces
   +--------------+--------------+-+------------+---------------+-------------+
   | Video        | Input        | Audio        | Clock         | Storage     |
   | display list | Neo Geo pad  | commands ->  | 59.185 Hz     | ROM regions,|
   | -> pixels    | bits         | mixer        | logic pacing  | tile cache  |
   +------+-------+------+-------+------+-------+-------+-------+------+------+
          |              |              |               |              |
      backends: SDL3 (Windows / Linux / Android)  ->  RP2350 (Pico 2)  ->  others
```

- **Game core.** The translated routines, run in place on work RAM.
  - The frame runner now dispatches actors in place, without its previous 64 KiB copy per actor. Other
    translated handlers still take their own snapshots and must be converted; verification snapshots
    belong in the test harness.
  - The lists that translated code builds on its way (`FrameList`, `recomp/frame_list.h`) take their memory from a store that keeps it. A game that plays its first minutes a second time
    asks nothing of the heap (`heap_probe`), with the smooth and the wide display neither. The store holds about 700 KB, in Mission 6 950 KB, mostly for one list: the 80 KB that `emit_scene_sprite_reset` writes when a scene begins.
    On an RP2350 that list has to go to the display directly.
  - Target: no heap allocation and no copies of work RAM in the frame loop.
- **Display list.** Per frame, the core emits exactly what the game wrote for display: sprite control
  blocks, fix-layer cells, palette RAM, scroll and raster events. Each sprite is tagged with the actor that
  drew it, so the enhanced renderer can track it across frames.
- **Renderers.**
  - The *reference renderer* draws the display list at 320x224, pixel-exact. It is the accuracy baseline,
    compared against MAME frames.
  - The *enhanced renderer* adds widescreen, interpolation and scaling.
  - Neither affects game logic.
- **Audio.** Identical sound means translating the Z80 sound driver (`241-m1`) to C++ with the same method
  as the 68000 code. The YM2610's FM and ADPCM-A/B output is then synthesized natively. Done: `SoundDriver` in the core,
  `mslug2_audio` for the chip, `SoundSystem` in the runtime and `hal::AudioOutput` for the backends. A display period
  yields 938 or 939 stereo samples at 55,555.56 Hz. The backend converts the rate and evens out the clocks.
- **Storage.** P1/P2 are read directly. The 32 MiB of sprite tiles (C-ROM) is read through a tile cache, so
  small devices can stream from flash or SD.

## 3. Accuracy versus enhancements

- **Accurate mode** (the default): 320x224 at 59.185 Hz, and game logic that matches MAME frame for frame.
  Mods off.
- **High refresh (120/240 Hz).**
  - Logic stays at 59.185 Hz. Between two logic frames, the renderer interpolates the positions of sprites
    matched by owning actor, and the camera scroll.
  - Pixel-art animation frames are not blended.
  - Cost: up to one logic frame of display latency.
  - Turning it off gives the original output exactly.
- **Widescreen.** The game spawns and removes enemies at the original 320-px screen edges, and its camera
  logic assumes that width. So a true widescreen view and untouched logic cannot both be had:
  - *Render-only widescreen* keeps the logic identical and draws the extra columns that the game keeps ready in the
    video chip, and the sprites that it leaves out there ([widescreen.md](widescreen.md)). Enemies still appear and vanish at the old edges, now inside the visible area.
  - *Widened logic* moves the camera, spawn and cull edges. Enemies behave naturally at the new edges, but
    gameplay is no longer the original.
- **Moddability.**
  - Content: mod packs override data by its original ROM address or tile number (sprites, palettes, sounds,
    text, stage maps, tables), on top of the user's own ROM.
  - Engine: each translated routine is a named C++ function tied to a fingerprinted P1 span, so a mod can wrap
    or replace a specific routine.
  - With no mods loaded, the game is the original.

## 4. Raspberry Pi Pico 2 (RP2350) reality check

- **CPU.** Two Cortex-M33 cores at 150 MHz, against the original 12 MHz 68000 and 4 MHz Z80. Native code
  should have ample headroom for the game logic.
- **Memory.** 520 KiB SRAM. The game state fits: 64 KiB work RAM plus about 70 KiB of display state. The
  assets do not: P1+P2 are 3 MiB, sprite tiles 32 MiB, samples 8 MiB. A Pico 2 build needs external QSPI
  flash or PSRAM, or an SD card with a tile cache.
- **Video.** The RP2350's HSTX block can drive DVI directly. Drawing up to 96 sprites per scanline at
  320x224/60 Hz on the second core is the hardest part, and is not proven yet.
- **Feature tier.** The Pico 2 runs accurate mode. Widescreen and 240 Hz are PC-tier.
- **Budget check.** The core will be measured in time per frame on PC from M2 onward, so the budget is checked
  continuously rather than discovered at the end.

## Status

- **M1 in progress.** `run_native_frame_in_work_ram` (`src/recomp/frame_runner.cpp`) runs whole frames.
  `check_frame_lockstep.py` compares them with MAME on complete work RAM, single steps and chained runs
  (`--segments`).
- **Boundaries 1500..1699: all 199 frames run natively as one chain** and match MAME exactly, with no MAME
  state between frames. Translated for this: item pickups (weapons, food, score popups, score add), item drops,
  the grenade throw, rebel deaths (knock-back, collapse, gore, blood), rebel and soldier spawn set-ups with the
  floor snap `0x098822`, POW set-ups, and about a dozen smaller set-ups.
- After switching whole-frame actor dispatch to in-place operation, and translating structure setup `0x0C1526`
  and child setups `0x0C1756` / `0x0C1866`, a silent lockstep run starting at boundary 1700 matched 186
  consecutive frames (excluding the established stack and terrain scratch areas). The POW handover and
  grenadier turn branch, prisoner setup `0x00ADEE`, cannon launch, and timer grant actor `0x08FD06` extended that
  chain to **548 frames** after translating effect setups `0x0056D0` / `0x0056DC` and recapturing an allocator
  interrupt. At boundary 2196, the interrupt occurred at `0x00232E`
  inside the object allocator with A6 = `0x1013EC`; that actor had already been visited by the native pass.
  The revised capture tracked the actual dispatched actor `0x101494`; all 40 overlapping snapshots matched
  the earlier replay exactly, with one corrected interrupt actor. Both replays matched the full recording;
  `tools/merge_lockstep_reference.py` validates their alignment, RAM and other inputs before combining them.
  At boundary `2248 -> 2249`, recording the actor-dispatch ordinal (`a@<ordinal>`) resolved an off-by-one sound
  dispatch timing difference (`0x105AF9` when `0x102844` was revisited after an earlier child spawn), and
  translating the structure breakup transitions (`0x0C166E..0x0C1743`, `0x0C17D6..0x0C1829`, `0x0C1D0A`,
  `0x053662..0x05368A`) extended the consecutive chain from boundary `1700` to 796 frames. Subsequently
  translating HUD header clear/redraw (`0x098F84` + `0x099340..0x099385`), stage-swap apply (`0x053692..0x0537D5`),
  ambusher controller/part/pop-up (`0x059844..0x05990F`, `0x05995A..0x0599DF`, `0x059A26..0x059A3D`), and
  destructible prop setup (`0x059CF2..0x059D7F`), wiring `0x08091C`/`0x08093E` into animation opcode `0x14`, and
  handling repeated VBlank interrupts inside the same long-running actor invocation (`frame_runner.cpp`) extended
  the consecutive chain from boundary `1700` to 883 frames, and translating SV-001 spawn/idle/arrow/smoke setup
  (`0x06ACFC`, `0x06AD62`, `0x06BBBA`, `0x0738F8`, `0x06BABE`) plus destructible prop destruction and rock/debris
  cascade (`0x059D90`, `0x059E1A`, `0x0CA7DC`, `0x0CA724`, `0x059ECC`, `0x059F54`, `0x05A03C`) extended the
  consecutive chain to **909 frames**. Next, translating the armoured breakable prop setup & overlays (`0x053E26`,
  `0x054026`, `0x0540C4`, `0x0540EA` destroyed-parent `0x09B664` clear), patrolling grenadier branch setup (`0x06711C`),
  charging rebel setup (`0x08C310`, `0x08C39C`, `0x08C442`, `0x08C496`), and rebel sunbathe/startle (`0x08CE16`,
  `0x08CBE6`, `0x08CE86`, `0x08C6B6`, `0x08C866`, `0x08E010`, `0x08E03A`, `0x08E0E2`, `0x08E112`, `0x08B736`) extended
  the consecutive chain to **945 frames** (`1700 -> 2645`, stopping at `0x103954` `0x06ADA2`), and clearing
  overrun wait VBlanks (`frame_runner.cpp`), SV-001 boarding/turret/player-ride (`0x0D4070`, `0x0D414A`, `0x06AE5A`,
  `0x06B594`, `0x094804`), charging rebel attack/death (`0x08C566`, `0x08B720`, `0x08C61A`), armoured prop destroy
  (`0x053FB2`, `0x054138`, `0x00631E`), and effect setups (`0x073C70`, `0x0D04F0`) extended that consecutive chain to
  **1255 frames** (`1700 -> 2955`, stopping at `0x103D44` `0x05DDB4`). Finally, clearing SV-001 bomb-crate vehicle checks
  (`0x0D41A8` inside `0x05D260`), auto-scenery setups (`0x053CEA`/`0x053CF0`), debris variant `0x0056B8`, prisoner alt setup
  `0x00AE3A`, the full centipede manager/head/body/destroy/blast setup chain (`0x0AC8F0`, `0x0AC9F8`, `0x0ACB6E`,
  `0x0ABE08`, `0x0ACDA2` -> `0x05E8F2` -> `0x0AD086` -> `0x0AD13E..0x0AD1B2` -> `0x005096`), and Mission 1 boss entry
  (`0x09F3C0` -> `0x0D7AA8`, `0x09F3D6` -> `0x0A1166` + `0x0A1222`, `0x0A022E`/`0x0A0238`, `0x0A0320`/`0x0A032A`,
  `0x0A061A`, `0x0A0040`) achieved **1999 unbroken consecutive frames (`1700 -> 3699`)** in **1 single run**.
  Subsequently translating the Mission 1 boss mid-fight paths — the boss door reinforcement state machine and
  wave/turret spawners (`0x0A005E..0x0A01E0`, `0x0A0E74`, `0x0A0936`, `0x0A09CC`/`0x0A0AD0`), boss hull
  damage-bit break & burst cascade (`0x09FE44`, `0x0A12BA`, `0x0A13CC`, `0x0A06AC`/`0x0A0850`, `0x09FFAA`/`0x09FFF2`),
  and the SV-001 exit check (`0x06B76A -> 0x0D410C -> 0x06AD62`) — cleared all 164 frames `3700..3863` cleanly,
  extending the unbroken native Mission 1 run from `1700` to **`3864` (`2,163` unbroken consecutive frames)**!
  The first debris setup matched twenty direct MAME dispatches. The three structure setups matched one, two
  and three direct MAME actor dispatches respectively. The runner still uses
  recorded interrupt and BIOS inputs and other handlers still allocate or copy RAM, so this does not establish
  independent playability.
- **Boundaries 1000..1499 (the historical Mission 1 fixture): 499 of 499 (100.0%)** match as single steps and as
  one unbroken 499-frame chain after fixing the `PC=0x002470` scheduler ordinal off-by-one in
  `tools/reference_frame_lockstep.lua` (`replay_20261219_140607_118783`).
- **Boundaries 1700..3699: 1999 of 1999 (100.0%, 0 unsupported, 0 byte diffs)** and **3700..5304 (the rest of the recording, through the boss and Mission 2 opening):
  1603 of 1604** frames match as single steps (all 24 boundaries `5280..5303` now match byte for byte; only the
  mid-actor VBlank sound-queue capture limit at `3952 -> 3953` remains): **4300 of 4301 Mission 1 frames overall (99.98%)**
  across `1000..1499`, `1500..1699`, `1700..3699`, and `3700..5304` (including the whole boss fight, its
  - 2026-12-19 batch 3: the "MISSION COMPLETE" banner (`0x06FE94..0x0702AB`): its controller, the letter set-ups and the
    big letter's launch.
  - 2026-12-19 batch 2: the POW tally (`0x051FCC..0x052F43`): the tally actor, the per-player tallies with their running
    prisoners, the rescued-name list, the points and vehicle bonus, the result line, and the banner fall-through fix.
  - 2026-12-19 batch: the boss defeat chain (`0x09F4EE..0x09F5DD` with `0x09F5F4`, `0x09F658`, `0x09F7CC`, their
    explosion, debris, smoke-vent, screen-flash and wreck-chunk actors, the wreck map via the new
    `draw_stage_layer_rect_and_sync_in_work_ram` = `0x096E7C`), mission complete (`0x08FB48`), the turret's destroyed
    tail (`0x0A0BA0`) and burst piece `0x03B730`, the director's mission-clear branch (`0x08F71C`) and clear sequence
    (`0x08F4AC..0x08F553`), the tank leap-off at mission complete (`0x094848`, `0x0949B4`), the player stop-pose
    entries (`0x0937EC..0x09381C`), the knife strike reading its box from a P2 script (shared
    `read_script_payload_*`), and up to 32 call-outs per animation tick (the boss limb poses run nine).
  - Done in this batch: enemy deaths (the shared class tables), the knife, aiming up and down, bomb crates (including while
    riding SV-001 via `0x0D41A8`), the player's dying fall, structure break-ups (`0x0C1AE2` gun breakup and
    `0x0C166E..0x0C1743` / `0x0C17D6` / `0x0C1D0A` sequence), stage-swap apply (`0x053692`), HUD header redraw (`0x098F84`),
    ambusher setup/pop-up (`0x059844..0x059A26`), destructible prop setup/destruction/debris (`0x059CF2`,
    `0x059D90..0x05A03C`, `0x0CA7DC`), armoured breakable prop setup/children/overlay clear (`0x053E26..0x054137`,
    `0x09B664`), SV-001 spawn/idle/arrow/smoke setup (`0x06ACFC`, `0x06AD62`, `0x06BABE`, `0x0738F8`), patrolling
    grenadier branch setup (`0x06711C`), charging rebel setup (`0x08C310..0x08C4AF`), rebel sunbathe/startle
    (`0x08CE16..0x08E1CF` with `0x08B736` and `0x09A18E`), SV-001 boarding and turret/rider entry (`0x0D4070`,
    `0x0D414A`, `0x06AE5A`, `0x06B594`, `0x094804`), charging rebel attack/death (`0x08C566`, `0x08B720`, `0x08C61A`),
    armoured prop destroy & map redraw (`0x053FB2`, `0x054138`, `0x00631E`), effect setups (`0x073C70`, `0x0D04F0`,
    `0x053CEA`/`0x053CF0`, `0x0056B8`), prisoner alt setup (`0x00AE3A`), centipede manager/head/body/destroy/blasts
    (`0x0AC8F0..0x0AD1EF`, `0x0ABE08`, `0x05E8F2`), Mission 1 boss entry (`0x09F3C0`, `0x0D7AA8`, `0x09F3D6`,
    `0x0A1166`, `0x0A1222`, `0x0A022E`/`0x0A0238`, `0x0A0320`/`0x0A032A`, `0x0A061A`, `0x0A0040`), overrun wait-VBlank
    queueing (`frame_runner.cpp`), the centipede's shots,
    animation callback wiring for `0x08091C`/`0x08093E`, and interrupt placement for VBlanks that land inside the
    palette update, after the scene hand-off, multiple times within one actor invocation, or with the flag already
    set before the wait.
  - Left: **1 capture limit across all 4,301 Mission 1 boundaries**: boundary `3952 -> 3953` (`105af9`, where the
    VBlank landed inside the player before the knife's hit sound was queued; fixing it needs the queue write index
    recorded with each interrupt). Stage advance (`0x08F54E` -> `0x08F15A` -> `0x08F3AC` -> `0x08F6AA`), credit display
    rising-edge (`0x08E5FC`), water wake (`0x076EAE`), lurking rebel melee (`0x071310`), and Continue / Game Over /
    Time Up are now translated. Idle and action `display_probe play` runs now survive all 3 player deaths, the
    Continue 9..0 countdown, the Game Over HUD, and the Game Over splash, stopping cleanly at title/attract teardown
    (`0x08EC88 -> 0x08ECEE`).
- What got it there earlier:
  - **Mid-frame VBlank interrupts** are placed where they landed: after the interrupted actor, before it in
    the scheduler loop, or inside the root's render (before or after its palette update).
  - **The terrain collision loop and both axis steps** (`0x097C92..0x0981F1`) are a straight translation.
  - **The water query** follows dynamic terrain records, using the exact D2/D3 that `0x077F98` leaves.
- **Timing finding.** The original's logic takes two or more VBlanks per frame: 30 Hz by design, slower when the
  68000 is overloaded. Native code finishes far sooner, so the original's slowdown has to be modelled: see
  "Original pacing" below. The placement of interrupts inside a logic frame is not reproduced in native play.

- **M3 delivered (display and platform half).** `MSlug2` opens an SDL3 window and plays native frames from
  cartridge startup with live keyboard and gamepad input, at 59.1856 Hz, silent. When a handler stops the game, the picture
  freezes and the window names the handler. How long it plays is up to the translated handlers (M1, M5).
  - **LSPC model and reference renderer** (`src/video/lspc.cpp`, `src/video/reference_renderer.cpp`): portable, line by
    line, no heap. Verified by `check_display_renderer.py` on MAME's VRAM, palettes and timed register writes: every
    captured display period matches MAME's pixels exactly. That covers 660 consecutive and 37 sampled Mission 1
    periods, 16 periods with the raster shimmer, and 24 synthetic scenes for shrinking, sticky chains, heights over 32
    tiles, the 96-sprite limit, auto-animation, flips, wrap-around and the shadow latch.
  - **Native frames on screen**: `check_native_display.py` chains native frames from boundary 1500 and compares RAM,
    VRAM and pictures. With the core of 2026-12-17 (the M1 handler work merged in), 226 chained frames match MAME's work
    RAM, and the picture is exact in all 225 periods in which the game code had finished. In periods in which the
    68000 was still running, 340 of 434 pictures are exact; the others differ only in the HUD rows, which MAME shows
    half redrawn.
  - **BIOS input** (`src/runtime/bios_system_io.cpp`): SYSTEM_IO's input block, repeat timers, status bytes and frame
    counter, checked on every interrupt of those 226 frames. Coins, credits,
    Start and the title clock match MAME in the sessions of `tools/check_system_return.py` (2026-12-24).
  - **System ROM** (`src/runtime/system_rom_display.cpp`, `GameSession`): the return after a game or the attract
    sequence, the NEO-GEO logo and the restart match MAME picture by picture; contract in `docs/reconstruction.md`.
  - **HAL** (`include/mslug2/hal/`): video, input, clock, storage, and the backup RAM and memory card (`BackupMemory`). `GameSession` (`src/runtime/`) connects it to the core
    and runs the raster interrupts along the beam, with latencies measured in MAME. In 6 of 7 shimmer states its
    first picture is exact; in the seventh one line is off.
  - **Timing**: `GameSession::set_pacing` chooses between a fixed two-VBlank cadence (30 Hz logic, no slowdown; the
    default of the class and of the probes, on which the older checks rely) and the original's pacing (the default of
    `MSlug2`; `--no-slowdown`, key F3 or the menu turns it off). It can change at any time: a frame that is held back is shown first.

### Original pacing (2026-12-25, counted since 2026-12-27)

The original's main loop waits until two VBlanks have passed since the frame began and the interrupt has taken the frame
over. A frame therefore takes `max(2, periods the 68000 needed)` periods. That is more than two in about a third of the
recorded play: in fades, in crowded scenes and while a stage is set up. A fixed cadence is 1 to 37 % too fast, and
everything that counts logic frames finishes early. It even cuts off the "Mission Complete" music, because
the fade after it takes four periods per logic frame in the original.

`OriginalPacing` (`src/runtime/original_pacing.cpp`) adds up what the original's 68000 would have spent on the frame that was
just computed, in cycles of its 12 MHz clock (264 lines x 768 = 202,752 per period):

| Part | Cycles | Source |
| :--- | :--- | :--- |
| Palette update, sorting and output of the sprites, VBlank interrupt | counted along the path taken | instruction timing |
| What the actors share: movement through the terrain, animation, sprite lists, hit tests, map drawing, path scripts, palettes, objects, the player's HUD, where the players are, the screen's edges; the sunbathing rebels | counted along the path taken (`CartridgeRam::cycles`) | instruction timing; compared call by call with MAME (`check_branches.py --shared`) |
| The rest of an actor's frame | table by state: staying in it, leaving it, and for some states each sprite drawn | average measured in MAME |
| Raster interrupts | 1,149 each for the shimmer callback, 365 otherwise | measured |
| Frame root and scheduler; the interrupt's own code | 1,508; 4,480 | measured |

While the modelled work lasts, the frame's two "ready" flags in work RAM (`0x10C247` for the palettes, the staged list's own for
the sprites) are held back, so the translated interrupt and main loop wait as the original's do. Nothing else changes: a frame
computes the same with either pacing.

What this is not: a cycle count of everything. The code that belongs to one actor alone costs an average, from recordings with 3,089 actor
states. A state that no recording entered costs 730 besides what it counts, the median of the others.

`python tools/measure_frame_cost.py check` compares the length of every frame of 24 long games that native play has followed. Eleven of them (`KEPT_OUT`) were not used to make the table (figures of 2026-12-31):

| | Frames | With the original's length |
| :--- | ---: | ---: |
| 22 games in ordinary play | 349,254 | 99.30 % (98.7 to 100 % per game) |
| Nine of those, kept out | 140,037 | 99.30 % (98.7 to 100 % per game) |
| A game stuck in one place, kept out (`m6_1232`) | 21,896 | 97.1 % |
| Another one (`long_m6_hard`) | 21,847 | 92.2 % |
| All 24 games | 392,997 | 98.78 % |

In both stuck games the machine player stands beside two sunbathing rebels of Mission 6 (`0x08E03A`) for most of 22,000 frames, in a scene that needs almost exactly two periods, so an error of 0.5 % of a period shows. That state had one
average for costs between 3,600 and 7,650 cycles. Now its way through the tests, the spring that pulls it, its choice of a player and what they call are counted, and 820 to 870 cycles are left, for the random numbers and the difficulty. `m6_1232`
went from 86.7 to 97.1 %. `long_m6_hard` went from 93.7 to 92.2 %: there the rebels' error had hidden another one. `0x076EAE` (three of them in the scene) looks for the ground beneath it. Whether the original also looks at a moving
platform nearby, for 1,076 cycles, depends on D2 and D3, which the actor before it left behind. Native play does not know them. In the games that were tried, it looked in between a tenth and a third of these cases, so that no fixed answer is right.

Over a whole game of the 22 the model is between 0.17 % short and 0.08 % long, and nearly every other frame is one period off: its work ends close to a VBlank. Before the shared code counted its
cycles, one average per state gave 81 to 99 % per game, Mission 3 being the worst, and an earlier figure of 96.2 % came from short scenes only.

**Mission 1** came out short in every game, once by 0.73 %. A few hundred cycles missing in every frame do that where a scene needs almost exactly two periods. The causes, each found by comparing the frames'
parts with the recordings:

- The boss's train follows a path script (`0x0ACB1E`), up to 16 arc steps in a frame through `0x010DEC`, and one of the boss's parts (`0x0A0428`) draws a piece of the map in every frame through a second native copy of `0x096C62`. Neither counted its cycles:
  9,150 and 4,900 in a frame.
- The heat shimmer's part of the VBlank interrupt (`0x0537EC`) takes 1,800 to 2,100 cycles, for which nothing was added. It is counted along its path now.
- A raster interrupt was charged with 350 cycles. The recordings have 354, and the frame's other work takes 11 more for each one: the sprite output shows it, as its cycles are known exactly. With up to 145 interrupts in a frame that is 2,000 cycles.

The recorded Mission 1 games are between 0.06 % short and 0.08 % long now, and the one that was recorded last and kept out (`m1_1250`) has the original's length to the period.

**A whole game with the model's own lengths** (`check_full_play.py` prints it) can score lower than the frames one by one, for two reasons that are no fault of the model:

- A frame of three periods has its palettes copied in the second one. That leaves the next frame more time. In a scene of about two periods, frames of two and three then take turns, and the model does the same. One slip puts it in the opposite order,
  and it stays there until the scene changes: `m6_1232` has 93.3 % that way instead of 97.1 %, with 1,248 of 1,463 wrong frames next to one that is wrong the other way. All 22,002 frames equal the original's, and the game takes 0.23 % longer.
- The boss tune's delay (`0x00170E`) counts periods. If it ends in another logic frame, its slot is free for another object and the order of the random numbers changes. From there the two games differ. The check therefore scores
  only frames that are still the same: in Mission 3 with seed 1232 the first 8,208 of 16,002, with 98.6 % right and the game 0.04 % shorter.

**Joined-on frames.** If a coin interrupts the attract sequence in the first VBlank after a frame that was done early, the cartridge starts
again with a sprite list that was never shown: `0x07A802` clears the first list twice and the second one not at all. The frame root then has to wait at
`0x07F994` until a VBlank has shown that list. By then `0x10008D` is set too, so the root's own wait is over as it begins and the next frame joins on
at once, in the middle of a period. The game stays like that, a logic frame ahead of its picture, until the cartridge starts again.
Native play does the same (`list_wait_d0`, `finish_list_wait`, `overlaps_`). Such a frame is computed in two parts, the actors and then the
render, because the VBlank that shows the last frame lies between them. One difference is known: in the first such frame the original's
VBlank falls inside the actor that sets the sprite ranges (`0x07A84A`), native play runs all actors before it. `0x10920A..0x10920B`
then differ for one frame; every VBlank that shows a frame writes them before anything reads them, and VRAM agrees.

Checked against MAME besides: the attract loop's 834 sound commands over 12,300 periods come in the same order and within -3 to
+9 periods (350 periods apart after 1,250 with the fixed cadence). The end of Mission 1 from the same work RAM sends every sound command up to the next stage in the same period
(the jingle plays for 415 periods; with the fixed cadence it was stopped after 367).

To measure again: `measure_frame_cost.py record NAME --play FILE` records a script of `check_full_play.py` in silent MAME, `count` notes what native code counts by
itself, `table` writes the rest of every state's cost, `fit` prints the constants, `check` compares.

## 5. Milestones (in order)

1. **M1: Whole-frame runner (headless).** Run Mission 1 frame by frame on native code from a recorded start
   state. Each frame:
   - the VBlank interrupt;
   - the root frame;
   - the full actor pass.

   Compare complete work RAM with MAME after every frame, and report the first decline or divergence. This
   replaces per-handler sampling as the main regression, and it lists exactly what blocks play.
2. **M2: In-place core.** Remove the work-RAM copies and heap use from the frame path, and measure time per
   frame. The heap is out of the frame path since 2026-12-31 (`heap_probe`); copies remain in some handlers.
3. **M3: Display list, reference renderer, SDL3 HAL backend.** A window, controls, 60 Hz, no sound.
   **First playable Mission 1** (from the recorded start state).
4. **M4: Native boot.** Done on 2026-12-25: power-on, hardware test, logo and attract sequence match MAME. High scores and the memory
   card are kept since 2026-12-27. Other regions are open.
5. **M5: Remaining handlers.** Done on 2026-12-25: everything the game's stage, camera and animation scripts reach is native, and all
   six missions and the ending play through ([reconstruction.md](reconstruction.md), "Later missions").
6. **M6: Audio.** Done on 2026-12-25: the Z80 driver is translated and the YM2610 synthesized natively, both compared
   with MAME by `tools/check_sound_driver.py`. A song costs 0.18 ms per display period on the development PC. For the
   RP2350, estimate it as most of the second core until it is measured there.
7. **M7: Enhancements.** Done. Mods ([modding.md](modding.md)), interpolation to any picture rate ([smooth-display.md](smooth-display.md)) and
   two players over the network ([online.md](online.md)) since 2026-12-29, render-only widescreen ([widescreen.md](widescreen.md)) since
   2026-12-30. All are off by default, live in `src/runtime` and `src/video`, and leave accurate mode as it was. Widened logic, which
   would change the game, has not been begun.
8. **M8: RP2350 (Pico 2) backend.**
