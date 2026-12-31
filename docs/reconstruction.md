# ROM-led reconstruction

The `mslug2_recomp_core` target is a native C++20 reconstruction of *Metal Slug 2*
(`NGM-2410`) routines and data tables. Only fingerprinted, ROM-backed routines
and data readers belong in it.
No emulator or interpreter is linked into any target.

These notes grew with the translation, oldest first. Some name a script or the
`MSlug2StageViewer` that is no longer in the repository: early comparisons of one
routine with one recording. Their results still hold. Today
`tools/check_branches.py` compares every routine with MAME, branch by branch, and
`tools/check_full_play.py` whole missions ([infrastructure.md](infrastructure.md)).

## Scope of the first translation

The extracted, big-endian P1 used for these translations has SHA-256
`284c415001ec89f06c004102b5b395beb20730318acd17c5b956df4c66924d48`.
Run `python tools/audit_recomp.py` to check its identity and the translated
instruction ranges without storing ROM data in the repository.

| Entry | Original P1 range | Native behavior | Status |
| --- | --- | --- | --- |
| Coin sound callback | `0x000B96..0x000B9F` | Set work RAM byte at `0x10F002` to `0xFF`; return. | Byte write observed in MAME and compared with native code. |
| Demo end callback | `0x000BA0..0x000BA1` | Return. | Statically inspected; native RAM preservation tested. |
| Sound dispatcher | `0x002704..0x00274B` | Store the sound status, clear the coin flag's top bit, then send `0x0F` if that bit was set; otherwise send the next queued byte if available and advance the 32-entry read index. | Two queued commands and associated RAM values compared with MAME; all branches exercised by native tests. |
| Sound queue initialization | `0x00259C..0x0025D9` | Clear the queue indices and status bytes, enqueue `0x03`, clear the coin flag, and enqueue `0x0F` if it was set. | Statically inspected; both flag cases tested with synthetic RAM. |
| Sound queue producer | `0x0025DA..0x002623` | Suppress repeated commands below `0x20`, write a queue slot, and advance the write index unless full. On full, retain the written slot and reset the last-command byte to `0xFF`. | Ten observed high-numbered enqueue operations compared with MAME; other paths tested with synthetic RAM. |
| Sound request gate | `0x002624..0x0026B5` | Filter 16-bit requests according to their bytes and game/BIOS flags; for accepted requests enqueue the high byte followed by the low byte. | Ten observed accepted requests compared against MAME's queue and indices; filtered paths have synthetic tests. |
| Sound status polling | `0x0026DC..0x002703` | Update the previous-status byte on change and return either `0xFF` or a value derived from a new status with its high bit set. | Statically inspected and tested with synthetic RAM; not yet observed in MAME. |
| Player start and credit helper | `0x000A14..0x000AC9` | Filter requested players against mode, slots, and pending bits; in the applicable mode debit packed-BCD credits. | One MAME start event compared; credit debit is synthetically tested. |
| Commit player slots | `0x000ACA..0x000AF9` | Clear the four low pending bits, set the corresponding player slots, and copy the mode byte. | One nonzero MAME pending event compared; other masks synthetically tested. |
| Player active/pending check | `0x000AFA..0x000B53` | Return the original carry condition as a Boolean and update the permitted-player byte where applicable. | Statically inspected and synthetically tested. |
| Request players | `0x000B86..0x000B95` | Set the game mode and OR the supplied player bits into the pending byte. | Statically inspected and synthetically tested. |
| User initialization flag | `0x0013FA..0x001403` | Set work RAM byte `0x10FD8B` to `2`. | Statically inspected and synthetically tested. |
| Frame state initialization | `0x001404..0x001427` | Clear four frame-state bytes and initialize the stack pointer stored in RAM. | Two MAME initialization events compared with native output. |

These functions model their relevant RAM effects only. The coin callback also
changes 68000 condition codes; the native API currently does not represent them.
Its callers must be traced before assuming those flags are irrelevant. This is a
manual source-level translation of individual routines, not an automatic static
recompiler and not a completed translation of the game.

The dispatcher accepts the sound-port read as an argument and returns an
optional command for a future host sound interface. Pending queue reads with an
index outside `0..31` are rejected without modifying RAM; this is an explicit
native precondition rather than a translation of behavior on invalid indices.
The status/command port itself and 68000 condition codes are not modeled.
The MAME trace observed the queue branch, but did not exercise the dispatcher's
direct coin-flag branch; that branch currently has static and synthetic tests.
The producer rejects an out-of-range write index before modifying RAM. This is
also a native precondition, not evidence about original behavior for corrupt
state. MAME enqueue comparisons currently cover commands `>= 0x20`, comparing
the slot, write index, and last-command byte. Duplicate suppression, full-queue
behavior and queue initialization have not yet been observed in the reference.
The request gate takes the byte at `0xD00046` from the native host and rejects
an invalid write index before invoking the producer; it returns `processed`
even if the original full-queue rules prevented an index advance. The MAME
request comparison covered nine `0x10E1` requests and one `0x10E5` request,
not all guard combinations. The status poll returns only the original D0 low
byte; its upper bits and condition codes are not modeled.

Player-start credit handling accepts only valid packed BCD when a debit is
required; invalid BCD is rejected without modifying RAM. The MAME event used
the BIOS-controlled path, which skips the cartridge credit debit. The debit and
zero-credit branches have synthetic tests but have not been observed in MAME.
Player routine return values represent only documented low-byte or carry
results; other register and flag effects are not modeled.

`stage_data.cpp` separately parses the original 12-byte P1 stage-map descriptors
and terminated three-word palette records. It preserves the auxiliary address
and the `0xFF` palette entry without inventing semantics, rejects invalid
dimensions and out-of-bounds P2 ranges, and does not infer scroll behavior.
Eight descriptors and all 79 palette entries were checked against the supplied
P1. The two sky descriptors refer to the same offset but have different widths
(128 and 130 columns); the reconstruction does not assume they are equivalent.
The same module decodes individual column-major P2 cells while preserving raw
attributes, and translates master palette words through the original signed
ROM lookup. At the captured frame, all 105 nontransparent words in seven used
slots matched MAME palette RAM. A reference capture matched 220/220 sky cells, 120/120 dune cells,
and 159/160 foreground base-map cells. For the remaining cell, a MAME write tap
recorded the original tile uploader reading the replacement from P1 descriptor
`0x0531F6`, P2 CPU address `0x221B04`. This establishes one overlay source,
not the full overlay timing or composition rules.
The bounded clipping translation for P1 `0x096C62..0x096CC7` matched three
distinct rectangles captured during the reference run, including negative
coordinates. It returns no result for empty or unsupported input and restricts
dimensions to avoid unmodeled 16-bit arithmetic overflow; it is not a complete
translation of the sprite uploader.
The ordinary map upload path at P1 `0x096CCC..0x096D67` is represented as a
native cell plan. Three captured rectangles comprising 477 cells matched the
original's source tile words, attributes, and logical sprite/row destinations.
During a separate scripted movement trace, 39 distinct clipping cases and 39
complete uploads (179 cells) also matched. These observations cover the tested
opening scene and inputs, not every map or scrolling condition.
The initial map-window coordinate calculation at P1 `0x096EDC..0x096F0B`
is translated with explicit 32-bit wrapping and signed shifts. In the same
movement trace, 208 observed coordinate updates matched the native function.
The fixed-point position refresh and advance at P1 `0x002EDA..0x002F59` are
implemented separately, including parent offsets, fractional carries, and
per-frame previous-position bookkeeping. In the movement trace, 98 no-parent
updates matched the observed world coordinates, carry byte, previous
coordinates and frame stamp. The same trace captured 100 child-object refreshes
with a parent; their world and previous coordinates, carry byte and stamp also
matched, including 34 cases with a nonzero resulting carry byte. These are
observed scene cases rather than exhaustive validation of all motion states.
Layer setup at P1 `0x096A74..0x096AA9` normalizes the two signed 12-bit
offsets and records the descriptor and auxiliary addresses. Five observed
setups matched MAME; the auxiliary `-1` sentinel's row-bias calculation has
synthetic coverage but has not yet been observed in the reference trace.
The other uploader paths, source selection, scroll state, and actual native
rendering remain unimplemented in the reconstruction core. The plan deliberately
rejects inputs outside its documented bounds instead of emulating overflow.

`MSlug2StageViewer` is a separate, silent diagnostic executable. It draws a
fixed opening background with the new P1/P2 data and palette parsers and the
existing SDL tile decoder and display-color conversion. Its three starting layer positions are based on the MAME capture;
it substitutes the one foreground overlay cell observed in the capture, and
draws one fixed player pose matched to the same MAME frame. It does not
reproduce general overlay composition, run game logic, or use the upload plan
for scrolling. The viewer checks the
P1, P2 and C-ROM identities before drawing. Run it from the repository root, or use
`--snapshot build/stage_viewer.bmp` for a silent image capture.

The coin callback does **not**, by itself, prove that it increments credits or
plays a particular decoded sample.

## Verification

Build and run the portable native checks:

```powershell
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
python tools/audit_recomp.py
python tools/check_stage_rom.py
```

Run `ctest --test-dir build -C Release -R '^recomp_stage$'` to execute only
the graphics reconstruction tests. Automated native captures do not initialize
an audio device, and MAME reference scripts use `-sound none`.

With independently installed MAME and user-supplied game and BIOS ROMs:

```powershell
python tools/check_coin_reference.py --mame C:\path\to\mame.exe --rompath C:\path\to\roms
```

The tool checks the MAME archive's P1 against the audited image, audits the ROM
set with MAME, inserts a coin, records the original callback's RAM write,
selected sound-dispatch commands, queue writes, and accepted sound requests
using MAME taps, and compares them with the native routines for the observed
inputs. Request comparisons include all 32 queue bytes, the write index and the
last-command byte. The test checks only captured values,
not full RAM, CPU, BIOS, audio, or game behavior. Logs remain under ignored
`build/`.

Run `python tools/check_player_reference.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` to compare observed player-start, pending-slot,
and frame-initialization RAM effects. It verifies P1 identity and compares selected bytes, not the
complete machine state.

Run `python tools/check_stage_reference.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` to compare opening map cells and the observed
overlay source. This test reads the reference machine's video RAM by temporarily
changing its video-address register, so the MAME session is disposable; it
does not validate any frames after the dump. A screen snapshot is taken at the
same frame before reading video RAM. The test also captures the silent viewer
and compares the palette RAM words for all slots used by the captured cells,
then reports pixel differences in a background-only region. Those differences
remain nonzero, so matching map cells and palette words does not establish
pixel-perfect rendering.
The background-only pixel check permits a mean channel difference of 5/255;
this is a regression guard for that fixed region, not a whole-frame accuracy
threshold. The fixed player region has a separate 10/255 tolerance. Its two
source records, four active sprite columns, positions, and nontransparent
palette words are checked against the same MAME frame. This verifies only one
pose, not animation or input behavior.
In this capture the two P2 records are at file offsets `0x000040` and
`0x004DB8`, respectively; the latter corresponds to index 794 in the existing
sequential parser. This observation should not be generalized into an idle
animation mapping without tracing the original state and frame selection.
MAME traced those records to adjacent commands in an animation sequence at P2
file offset `0x1EF200` (CPU address `0x2EF200` during the trace). The native
reader accepts only the observed two-record layout and returns the following
word. The separate P1 `0x002A0E..0x002A35` track initializer stores the script
address and speed and clears its clock and two flags. In this particular trace
the timing word matched the number of game updates
spent on each pose; a bounded native cursor reproduced 24 consecutive observed
updates. The observed fixed-point animation speed was `0x0100`; the cursor does
not model other speeds or fractional timing. The corresponding visible sprites appeared four frames after their
animation reads in this capture. The viewer uses the reader for its fixed pose,
and screenshots at updates 0 and 5 are compared with those aligned frames. General sequence
selection, branching, and timing behavior remain unimplemented.
The separate increment at P1 `0x002B1A..0x002B31` clamps the speed at
`0x0800` and adds it to a wrapping 16-bit accumulator. Its surrounding gates
have not yet been translated into the cursor. The following bounded helper
subtracts a nonzero delay from the high byte when enough time is available,
preserving the fraction; sequence advancement and other control flow remain
separate.
The bounded table lookup at P1 `0x092A64..0x092A85` selects a sequence by
group and character, falling back to the character's first group for a zero
entry. At the observed lookup, MAME reported table base `0x0915D4`, group 0,
character 0, and selected `0x002EF200`. The fallback is synthetically tested
but was not observed in that capture. Only supported bounds are represented.
In the scripted rightward-movement trace, a second lookup at `0x091794` selected
`0x002EC8EA`, followed by a track initialization at speed `0x0100`. This
identifies the selected movement sequence but does not yet establish its full
semantics or native player input handling.
The following observed movement entry at P1 `0x0941C8..0x0941D9` changes the
animation speed to `0x0280` and sets object fields `0x8E` and `0x7E` to `1`
and `0x003F`. The native setup preserves these as named raw fields until their
broader roles are established.
P1 `0x09425A..0x09427F` selects a horizontal 16.16 running velocity of
`0x00030000`, or `0x00020000` for character-state value 2, and reverses it
when flag bit 0 is set. Reference traces cover both directions at magnitude
`0x00030000`; character-state value 2 has synthetic coverage. Input gating and player
position integration remain separate.
P1 `0x092B26..0x092BD3` masks a supplied input word pair and updates three
player flag bytes. Its native filter matched 301 forward-run and 298 leftward
observations; the forward run had three distinct input states. Other mask
branches have synthetic coverage. The original host-input acquisition and
selection of the input slot are not part of this helper.
P1 `0x0982E8..0x09832F` bounds each signed collision delta to
`[-0x01000000, 0x00FFFFFF]`; its native helper is bounded arithmetic only,
not the collision solver. The movement trace compares paired inputs and
outputs; the saturation boundaries themselves have synthetic coverage.
P1 `0x002F5A..0x002F99` converts positions and deltas between two parent
coordinate frames using current and previous parent positions; its native
helper preserves pointer-identity early return and wrapping arithmetic.
It matched 99 captured conversions from a non-null stationary parent to the
root frame. Moving-parent, destination-parent, and same-reference cases have
synthetic coverage only.
P1 `0x09823C..0x0982DF` bounds movement against a rectangle and sets four
boundary flags. A separate leftward reference run matched 100 bounds checks,
including 69 left-edge clips. The remaining three edge directions have
synthetic coverage only.
P1 `0x0941E0..0x0941ED` also saturates object byte `0x84` and performs an
arithmetic right shift on word `0x7E`; the bounded native tick keeps their raw
field names while their broader roles remain unverified.
The movement sequence also contains a repeated record with writes to fields
`0x72` and `0x75`, a sprite reference with raw attributes and signed offsets,
and a timing word. A bounded reader extracts those fields; original field writes in the motion trace are checked
against it. A separate bounded cursor translates the observed fractional clock
and `0x0800` loop in this sequence, matching 100 captured updates at speed
`0x0280`; other movement commands remain unsupported.
P1 `0x094E4C..0x094E7D` uses fields `0x70` and `0x72` as signed, optionally
mirrored offsets for a second animation track, adding them temporarily to four
position words and restoring the words after drawing. The native helper returns
the adjusted words while leaving restoration to its caller. The leftward MAME
capture exercises horizontal mirroring; vertical mirroring has synthetic tests.
The second track uses field `0x75` to select an eight-byte sprite record from
the table at P2 `0x1ECE9A`. P1 `0x002C76..0x002CB7` clamps an out-of-range
index to the final entry; the bounded native lookup preserves the raw sprite
attributes and signed offsets. The clamp has synthetic coverage, while the
movement trace checks 14 distinct indexed selections.
For both tracks, P1 `0x002BA2..0x002BEC` expands the signed frame offsets and
the low attribute bits, optionally mirrors them, and adds them to the current
position words. It also accounts for two fractional-carry bits. The bounded
native calculation is checked against the recorded values at original frame
dispatch.
Use `--pose-update N` to inspect a later update in this bounded sequence; the
viewer rejects unsupported commands instead of guessing how to proceed.
`--movement-update N` previews the reconstructed movement records and both
body components at the fixed player position captured on entry to movement. It
does not run player physics or camera movement. The first movement pose is
compared with MAME's aligned frame in the motion check.
Add `--movement-left` to use the captured left-facing pose and position; the
boundary check compares that pose with its aligned MAME frame. The original
mirrored sprite path uses a one-pixel horizontal bias, now applied by the
shared renderer and covered by this comparison.
The `build/stage_reference/viewer_comparison/report.html` report pairs the
pre-dump MAME image with the static viewer. Its whole-frame difference also
includes the HUD, which the viewer does not draw.

Run `python tools/check_stage_motion.py --mame C:\path\to\mame.exe --rompath
C:\path\to\roms` for a silent movement trace without a video-RAM dump. It
compares each observed clipped rectangle and all cells of each recorded upload.
Add `--reuse-capture` to recheck the existing ignored trace without starting
MAME; that mode does not independently establish the capture's provenance.
Collision-loop and ground-snap checks start from that capture's own 4,096-byte
terrain snapshot, replay subsequent grid writes in trace order and preserve an
immutable grid for each checked call. Captured grid reads are checked against
the replay at the time of the read. Older captures without their own snapshot
and start marker must be regenerated; later reads are not used to populate
earlier grids. `python tools/test_terrain_grid_replay.py` checks snapshot
isolation, byte lanes, atomic rejection of invalid writes and scenario
environment isolation without MAME. Reference wrappers clear inherited
scenario controls before setting their own, so controlled-state exercises do
not leak into ordinary captures.
Boundary flags and ground-snap inputs are captured directly rather than inferred
from coordinates or whether a bounds event occurred. Captures made before these
additional taps must be regenerated for loop and ground-snap comparisons.
Loop output positions, deltas and flags are also captured at the original
routine's return; the checker no longer reconstructs expected loop results
from intermediate solver events. Captures without these return traces must be
regenerated. Fresh running, jumping, leftward jumping and direction-sweep
captures matched all 435 recorded returns across those four scenarios. A
separate left-boundary run matched another 169 returns.

Run `python tools/check_stage_bounds.py --mame C:\path\to\mame.exe --rompath
C:\path\to\roms` for a silent leftward run that reaches and checks the left
movement boundary.
P1 `0x099E10..0x099E73` maps collision-result bits into two player flag bytes
and a conditional status byte. The native helper represents this commit step;
it matched 100 captured updates with status bytes `0x01` and `0x43`. Other
status branches have synthetic coverage. It does not implement the collision
solver that produces those bits.

P1 `0x09819A..0x0981ED` chooses a terrain solver based on the sign of an
accumulator, then resets and adjusts that accumulator using the solver's output
deltas and result byte. `terrain_collision_accumulator` translates only this
post-call accounting; its inputs must already contain the selected solver's
outputs. The two solver calls, loop termination, and surrounding terrain state
are not implemented. Both sign paths, resets and wrapping arithmetic have
synthetic tests. A silent movement capture compared 208 accounting iterations
(132 horizontal and 76 vertical selections, 17 distinct input/output cases)
with the native helper. Those observations do not validate the solvers.
`python tools/check_terrain_reference.py` rechecks the recorded bus trace;
generate a fresh capture with `tools/check_stage_motion.py` after changing its
reference taps. Reusing a trace does not establish its provenance.
The original terrain lookup at P1 `0x0974E2..0x0974FB` derives a byte offset
from the low coordinate words for either built-in terrain object. The bounded
native `terrain_grid_offset` translates that indexing arithmetic only; tile
interpretation and object selection are not implemented. A silent movement
capture matched 411 original grid reads (153 distinct coordinate/index cases),
including both byte lanes. All observed reads used the first built-in terrain
object; the other object and unobserved coordinates remain unverified.
P1 `0x097500..0x097567` interprets a built-in terrain byte using a group
supplied by an optional mapping table, its low-nibble shape and bit 4. The
native `resolve_terrain_group` applies an optional caller-supplied table and
rejects supplied tables shorter than eight bytes; a separate
`decode_terrain_cell` accepts the resolved group and represents the resulting
D7 value, low D6 byte and field `0x4366`. The native group resolver matched
411 forward and 383 leftward resolutions using the audited P1 mapping bytes;
the null-table path has synthetic coverage. The silent forward capture compared 411
returns (46 distinct cases), all using a remapping table at P1 `0x0531A6`.
The leftward capture additionally matched 383 decodes (19 distinct cases)
and 383 grid reads. Neither run set the special bit; special-bit and group-1
suppression paths have synthetic tests only. This is a cell decoder, not the
full collision solver or the terrain map loader.
The ROM-backed auxiliary upload path at P1 `0x096DCE..0x096E37` copies four
terrain bytes per map cell into a wrapping 64-by-64 grid in the terrain
object. `plan_stage_terrain` produces the P2 offsets, object-relative grid
offsets and byte values for bounded, nonempty clips using an auxiliary address
in the P2 bank. Sixteen original uploads comprising 1,152 bytes matched those
plans, including source, destination and value. `plan_stage_terrain_clear`
separately plans the original `-1` auxiliary path's zero writes; this variant
has synthetic tests only. The null auxiliary path, invalid/out-of-range inputs,
and broader object initialization are not represented by these plans.
`python tools/check_terrain_upload.py` rechecks the
captured reference; `check_stage_motion.py` runs the same check automatically.
P1 `0x09B6FE..0x09B733` conditionally overlays a terrain byte, preserving the
old group bits and applying the original overwrite mask and special bit.
Fifteen captured writes all used an empty old shape and the same replacement;
the mask-blocked and nonempty-shape cases have synthetic coverage only.
The separate coordinate calculation at P1 `0x09B6EA..0x09B6FD` matched all
15 recorded object-relative destinations. `prepare_terrain_overlay` translates
the preceding coordinate and rectangle setup at `0x09B688..0x09B6C5`; 16
recorded columns from two rectangles matched its initial coordinates, clipping
origin and dimensions. `plan_terrain_overlay` handles the subsequent bounded
rectangle iteration, clipping, source stride and overwrite rules; its complete
plans match both captured rectangles, including one clipped column. Zero-sized
and rectangles larger than 64 cells per side are rejected; unobserved overwrite
branches and other rectangle dimensions have synthetic coverage only.
Starting from an original 4,096-byte grid snapshot, the verified upload bytes
and these native overlay results replay to the complete original grid snapshot
at the end of the movement interval. The snapshot is an initial condition,
not evidence that every possible grid update is implemented.
`tools/check_terrain_grid.py` performs this replay using the captured trace.
Separately, `clear_stage_terrain_grid` translates P1 `0x096B3E..0x096B4F`.
The opening-stage reference records the original clear of all 4,096 bytes,
followed by one ROM-backed upload. Starting with deliberately nonzero native
memory, the native clear and that upload reproduce the entire original grid
at the opening scene without importing the captured initial grid. The original
clear was observed on already-zero memory; nonzero input has synthetic coverage.
`tools/check_stage_initial_grid.py` runs or rechecks this silent scenario.
`tools/check_stage_grid_chain.py` connects that native initial result to the
separately recorded movement interval after checking that the two captures
start from the same grid. It replays the verified uploads and overlays from
the native grid and matches all 4,096 final bytes. Both checks can reuse
existing ignored captures; reuse does not independently establish provenance.
The horizontal terrain-shape dispatcher beginning at P1 `0x097606` chooses a
fixed-point distance calculation from the decoded shape. The native
`terrain_horizontal_shape` covers indices `0x04..0x24`, returns the original
`0x80000000` no-intersection sentinel, and rejects unsupported indices. It
models D7 only, not D6 or condition codes. A forward reference capture matched
72 outputs (71 distinct cases), exercising eight of those nine indices; the
diagonal index `0x14` and range boundaries have synthetic tests only. The
fingerprint includes unimplemented dispatcher entries, so its span is not a
count of translated instructions. The native `terrain_vertical_shape` covers indices `0x04..0x34` of the separate
P1 `0x09782A..0x09799F` dispatcher (including `terrain_vertical_flat_ceiling` at
`0x097988..0x097993` for `0x30..0x34` and `terrain_vertical_flat_floor` at
`0x097994..0x09799F` for `0x2C`) and likewise returns D7 only. The running
capture matched 42 distinct slope evaluations plus vertical crossings into
`0x2C`, while `0x30..0x34` and other supported indices have synthetic coverage.
The horizontal and vertical solvers split a 16.16 movement delta into an
at-most-eight-pixel step and a remaining delta at P1 `0x097DDE..0x097E07`
and `0x098040..0x098067`. `split_terrain_step` matched 137 observed splits
(103 horizontal, 34 vertical); none required clipping. A separate scripted
jump capture matched 167 splits and exercised seven vertical clips, including
both positive and negative limits. Other axes, boundary combinations and the
wrapping remainder have synthetic coverage.
`project_terrain_velocity` covers P1 `0x097A26..0x097C91` (`terrain_velocity_projection`),
the retained-shape velocity projection helper invoked when `filter_terrain_shape`
(`0x09756E`) does not clear a shape. It reads the four camera-boundary clamp
bytes at `0x10C376..0x10C379` (`0x4376..0x4379(a5)`) and cell group `0x10C36A`,
handles the vertical `0x097C82` wrapper (`shape == 0x003C`), zero-delta and
`0xFFFF` boundary-clamp early returns, `group == 4` overrides, upward-right
(`0x04..0x10`) and downward-right (`0x18..0x24`) gentle slopes (both boundary-clamped
single-axis projections and unclamped $(\pm 4, 1)$ dot-product series approximations
of $1/17$), 45-degree slopes (`0x14`, `0x28`), flat floors (`0x2C..0x30`), flat
ceilings (`0x34`), and vertical walls (`0x3C..0x44`).
`advance_open_terrain_x` covers the narrower horizontal solver path where the
current shape is zero and an at-most-eight-pixel step stays in the same cell.
It returns the updated position and remaining delta and rejects all other
cases. Thirty-six captured calls matched position, remaining X delta, D7 and
the unchanged Y and collision flags. The derived direction byte is statically
translated but was not independently compared in those calls.
`advance_terrain_x_across_empty` covers the adjacent horizontal crossing path at
P1 `0x097E24..0x097E75` when the current shape is zero, an at-most-eight-pixel
step crosses a cell boundary, the decoded destination cell value is zero, and
marker byte `0x10C368` is not `1`. It returns the updated X position, remaining
X delta, zero D7 result, cleared shape, and destination collision flags. Twelve
distinct running calls, 37 rightward jump calls, 4 leftward jump calls, and 29
jump-sweep calls matched the recorded position, remaining delta, return value,
unchanged Y state, and flags. Nonzero destination values, `0x0038` / `0x003C`
special-shape branches, and `0x10C368 == 1` transitions are rejected.
`advance_terrain_x_across_cell` extends that horizontal cell-crossing path
through P1 `0x097E94..0x097F3D` (`terrain_horizontal_crossing_shape` and
`terrain_horizontal_crossing_backup`): starting from either an empty cell or a
supported shape (`0x04..0x24`) cleared by the `0x097CAE..0x097CBF` guard, it
handles crossings into an empty cell, into a supported destination shape
(`0x04..0x24`) whose surface calculation at the new X coordinate returns
`0x80000000`, a behind-entry distance, or a cleared direction filter
(`0x097EC0..0x097ECA`), and into a retained destination shape that backs up to
the cell boundary (`x & ~0x7FFFF` or `(x & ~0x7FFFF) - 1`), re-decodes the
previous cell (`0x097ED2..0x097F37`), and projects velocity via `0x097A26`
(`0x097F38..0x097F3D`). It matched all 40 of 40 distinct horizontal crossing
calls in the running capture, all 45 of 45 in the rightward jump capture, all
11 of 11 in the leftward jump capture, and all 41 of 41 in the jump-sweep capture.
`advance_shaped_terrain_x_same_cell` covers the non-contact horizontal step path
for supported shapes `0x04..0x24`: when `terrain_horizontal_shape` returns the
`0x80000000` no-intersection sentinel or a signed distance with the opposite sign
to `dx` at P1 `0x097CAE..0x097CBF`, execution branches to `0x097DDE` to split
`dx`, advances `x` within the current cell at `0x097E0C..0x097E23`, pops the
preserved shape and remainder at `0x097E76..0x097E93`, and returns with `D7 = 0`.
Twenty-eight distinct running calls, 12 rightward jump calls, 14 leftward jump
calls, and 15 jump-sweep calls matched the updated position, remaining X delta,
zero result, and unchanged Y and collision flags. Same-direction surface
distances and cell-boundary crossings from shaped cells are rejected.
`contact_terrain_x_at_surface` covers a third bounded horizontal path: a supported
horizontal shape already at contact whose direction filter clears that shape.
It leaves position and deltas unchanged and returns the filtered flags; 27
distinct running calls, 4 rightward jump calls, and 12 jump-sweep calls matched
those observed effects. Cases with a nonzero contact distance, a retained shape,
or unsupported shape indices are rejected.
`contact_terrain_x_same_cell` covers the bounded P1 `0x097CE4..0x097D6F`
path where a supported slope (`0x04..0x24`) lies in the direction of movement,
the nonzero contact distance is shorter than the remaining X delta, contact
stays in the same cell and the direction filter returns a cleared shape. It
advances X to contact, reduces the remaining X delta, and returns the original
stored shape together with the filtered flags and direction; this path does not
write the filter result to the stored shape. The caller handles the solver
result `0xffffffff`. Cross-cell contacts, retained filter results, unsupported indices and non-contact
paths return `nullopt`; register and stack effects are external. A controlled
shifted-frame two-object MAME run matched the contact position, remainder,
cleared filter and flags. A separate dynamic-slope trace confirmed that the
stored slope remains present for the following solver steps. Reproduce with
`python tools/check_terrain_driver_multi_controlled.py --shift-frame
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`. The fingerprint
also includes branches outside this bounded contract.
`advance_shaped_terrain_x_short_same_cell` covers P1 `0x097D70..0x097DDD`
when a supported slope lies in the movement direction, the remaining X movement
does not pass its contact distance, and the endpoint stays in the same cell.
It advances X, clears the remaining X delta and retains the stored shape and
flags. Cross-cell and contact paths return `nullopt`. One controlled dynamic
slope case matched position, remainder and direction; other geometries remain
unverified. The fingerprint includes cross-cell instructions outside the
bounded contract.
`solve_terrain_x_step` also covers the retained-filter branch of P1
`0x097CE4..0x097D6F` when a nonzero slope contact remains in the same cell.
It advances X to contact, filters the remaining movement and, when the filter
retains the slope, applies the separately reconstructed velocity projection.
The stored shape remains unchanged and the solver reports `0xffffffff`.
Cross-cell contact, unsupported shapes and unresolved projection paths are
outside this bounded branch. A controlled silent MAME case matched the contact
position, projected movement, result, flags and retained stored shape for an
injected dynamic slope. Reproduce with
`python tools/check_dynamic_terrain_solver_controlled.py --retry --mame C:\path\to\mame.exe
--rompath C:\path\to\roms`. Its fingerprint duplicates the existing same-cell
contact range and does not add unique P1 bytes.
`advance_shaped_terrain_y_away_same_cell` covers the P1 `0x097F58..0x097F6D`
direction check and bounded same-cell path through `0x098040..0x098155`: a
supported slope's vertical distance points away from movement (or is the
sentinel), and the split Y step stays in-cell. It returns Y, remaining delta
and direction while the solver retains the stored shape and flags. One
controlled dynamic-slope trace matched the step between two captured X solver
calls. Cross-cell paths and other shapes remain outside the contract. Both
cases can be reproduced with `python tools/check_dynamic_terrain_solver_controlled.py
--slope --mame C:\path\to\mame.exe --rompath C:\path\to\roms`.
P1 `0x09756E..0x097605` filters a terrain shape based on signed movement
deltas, optionally clearing the shape and setting collision flag `0x0100`.
`filter_terrain_shape` preserves the original 32-bit wrapping arithmetic and
rejects unsupported dispatcher indices. Seventy-one captured calls matched,
covering eight shape indices and both a retained and cleared result; other
indices and arithmetic boundaries have synthetic coverage only.
`contact_terrain_y_at_surface` covers the vertical surface-contact check at
P1 `0x097F6E..0x097F91` (`terrain_vertical_surface`) when a supported slope
(`0x04..0x24`) is already at zero vertical distance in the direction of `dy`
and its direction filter clears the shape, leaving Y and `dy` unchanged and
returning `D7 = 0xffffffff`. One captured call in the running trace matched.
`contact_terrain_y_same_cell` composes the vertical shape distance and shape
filter for a bounded solver path: slope indices `0x04..0x24`, contact within
the current cell, and a filter that clears the shape. Forty-one distinct running
calls, 16 rightward jump calls, 18 leftward jump calls, and 20 jump-sweep calls
matched the returned position, remaining Y delta, D7, unchanged X state and
collision flags. The helper returns the filter result; the enclosing solver
retains the stored shape on this nonzero-distance path because the original does
not write that filter result back to the terrain-shape field. The filter result
and direction byte were not independently recorded at the solver return. Other
indices, crossings, retained shapes and no-contact outcomes are rejected.
`advance_shaped_terrain_y_same_cell` covers the non-contact vertical step branch
at P1 `0x097FF8..0x09800D` and `0x09803A..0x09803F` (`terrain_vertical_short_step`
and `terrain_vertical_short_return`) when a supported slope (`0x04..0x24`) has a
same-direction vertical surface distance further away than `dy` and `y + dy`
remains inside the current 8-pixel cell, returning `y + dy`, zero remaining Y
delta, and `D7 = 0`. One rightward jump call and one jump-sweep call matched.
`advance_terrain_y_across_cell` covers vertical cell-boundary crossings at P1
`0x098068..0x098155` (`terrain_vertical_crossing`), including crossings into an
empty destination cell (`0x098086..0x0980BD`), crossings into a supported
destination shape (`0x04..0x34`) whose vertical surface distance at the new Y
is opposite in sign to `0x10C364` or cleared by `filter_terrain_shape`
(`0x0980DA..0x0980EC`), and crossings into a retained destination shape that
backs up to the cell boundary (`y & ~0x7FFFF` or `(y & ~0x7FFFF) - 1`),
re-decodes the previous cell (`0x0980EE..0x09814F`), and projects velocity via
`0x097C82` (`0x098150..0x098155`). It matched all observed vertical cell
crossings across the four captures (1 in `stage_motion`, 2 in `stage_jump`,
2 in `stage_jump_left`, and 1 in `stage_jump_sweep`).
`solve_terrain_x_bounded` and `solve_terrain_y_bounded` compose the same-cell
per-axis paths, while `solve_terrain_x_step` and `solve_terrain_y_step`
(including `terrain_horizontal_entry` at `0x097C92..0x097CAD`,
`terrain_horizontal_distance_bias` at `0x097CC0..0x097CC7`, and
`terrain_vertical_entry` at `0x097F40..0x097F6D`) add cell-boundary crossings
and retained-shape velocity projection (`project_terrain_velocity`). Together,
`solve_terrain_x_step` and `solve_terrain_y_step` matched **100% of all distinct
per-axis solver calls** across all four reference traces: **175 of 175** in the
running capture (`stage_motion`), **126 of 126** in the rightward jump capture
(`stage_jump`), **97 of 97** in the leftward jump capture (`stage_jump_left`),
and **140 of 140** in the jump-sweep capture (`stage_jump_sweep`). These bounded
functions remain as unit-tested pieces; the collision loop no longer uses them.
`lookup_terrain_grid_cell` (`P1 0x0974BC..0x097569`, adding
`terrain_grid_lookup_dispatch` at `0x0974BC..0x0974E1` and the Mission 1 8-byte
group remap table at `P1 0x0531A6..0x0531AD`) combines null-pointer handling
(`0x0974C6: beq.w 0x09756A`), grid-object validation (`0x10C538` or `0x10D5BE`),
`terrain_grid_offset`, `resolve_terrain_group`, and `decode_terrain_cell`.
`terrain_surface_orientation` (`P1 0x0979D8..0x097A25`,
`terrain_surface_orientation_lookup` and `terrain_surface_orientation_table`)
returns the 16-bit surface orientation word for shape indices `0x00..0x44` in
steps of 4.
`solve_terrain_collision` (`P1 0x098156..0x0981F1`, adding
`terrain_collision_loop_entry` at `0x098156..0x098199` and
`terrain_collision_loop_tail` at `0x0981EE..0x0981F1`) is the complete outer
terrain collision loop. Since 2026-12-16 the loop and both axis steps
(`terrain_x_axis_step` `0x097C92..0x097F3F`, `terrain_y_axis_step`
`0x097F40..0x098155`) are a straight translation that looks cells up through a
callback (the grid, or a dynamic record's descriptor). Before that they were a
composition of the observed bounded paths listed below.
- Start: it decodes the starting cell at `(x >> 16, y >> 16)` into the current
  cell `0x10C36A`, sets the marker `0x10C368` for shape `0x38` and
  `flags |= 0x0200` for `0x3C`, and clears the accumulator `0x10C37A`.
- Loop: it steps X while the accumulator is non-negative and Y otherwise
  (accumulator `-= |dy|` / `+= |dx|`, cleared by a step that returns non-zero
  or empties its axis), until `dx == dy == 0`.
- Each step:
  - takes the shape distance (`0x097606` / `0x09782A`, now including the walls
    `0x3C/0x40/0x44`, which read `0x10C35C` and the direction flag `0x10C364`);
  - either stops at the surface, reaches it within the move, or moves on by
    at most one 8-px cell;
  - looks up a newly entered cell (`0x0974BC`), with the marker handling: the X
    steps clear masked shapes through `0x10C356` and set flag `0x20`;
  - filters the shape (`0x09756E`) and projects the remaining velocity
    (`0x097A26` / `0x097C82`).
- Results: the full unit suite's controlled marker cases pass unchanged. The
  terrain entry `0x099D6A` matches all 80 Mission 1 calls on full work RAM
  (earlier 78, with 2 wall shapes rejected). Across the four 100-frame reference captures, `solve_terrain_collision`
matched **100% of all multi-step collision loops**: **102 of 102** in
`stage_motion`, **102 of 102** in `stage_jump`, **129 of 129** in
`stage_jump_left`, and **102 of 102** in `stage_jump_sweep`.
`initialize_terrain_retry` reconstructs P1 `0x098350..0x098369`, immediately
after the first boundary check. It clears the previous-object pointer, sets
the two previous-delta sentinels to `0x80000000`, and sets the first-pass byte
to `0xff`. The caller must perform the preceding bounds check and maintain
the remaining shared collision state. Object traversal, retry decisions and
later updates to these fields are outside this helper's contract.
The silent running and left-boundary captures each matched all 100 observed
initializations; the final byte is recorded from the write bus, and the
earlier fields are read after their writes.
`drive_terrain_collision` reconstructs bounded zero- and single-object paths through
P1 `0x0982E2..0x098543`, using the separately fingerprinted motion, iterator,
terrain-loop and ground-probe routines. The caller must establish at most one
active built-in grid object and no selected dynamic object, and supply stable
grid data, reference frames, bounds and flags. Multiple objects, unsupported
solver paths and more than 16 collision passes return `nullopt`; the function
does not discover objects or validate the caller's dynamic-object precondition.
The fingerprint overlaps existing clamp, retry and ground-snap spans and is
not a claim that every branch in the range is implemented.

The checker pairs original driver entries and returns, replays terrain writes
up to each entry, and rejects captured calls with a changed grid, another
active built-in object or a selected dynamic candidate. For the supported
calls it compares returned position, delta, parent, flags, surface and boundary
flags: 100 running, 100 left-boundary, 47 rightward-jump, 47 leftward-jump and
48 direction-sweep calls matched. These are selected calls in the captured
opening scenarios, not full machine-state or complete-game coverage. The
empty-object path additionally matches one controlled silent MAME call: the
primary object is temporarily disabled, both built-in objects are observed
inactive, and the dynamic selector returns no object. This single case does
not establish coverage of all bounds and reference-frame combinations. A
separate controlled call disables the primary object and assigns its active
descriptor to the secondary object. The checker snapshots the secondary grid
and its reference frame, verifies that the secondary is selected and dynamic
selection is empty, and matches the native driver's returned values. This is
one injected scenario, not coverage of naturally active secondary terrain.
The
driver also has synthetic tests for an empty grid, moving reference frames, unsupported
object counts and inconsistent bounds inputs. Movement, boundary and jump
wrappers require the driver trace; older captures must be regenerated.
`drive_two_builtin_terrain_collision` composes the P1 `0x0982E2..0x098543`
collision and retry loop with the built-in ground probe for exactly two
caller-supplied built-in objects in ROM-list order. The caller must establish
that both are active and no dynamic object is selected on any pass, and supply
stable grids, group table, frames, bounds and configuration fields. It carries
motion and flags between objects, repeats the bounded retry loop when required,
and reports pass order and final position, delta, parent, flags, surface and
boundary flags. It rejects other object orders, differing group tables,
unsupported solver or ground paths and more than 16 solver passes. Discovery,
dynamic-object solving, evolving memory and machine side effects remain
external. An empty-grid two-object path and invalid ordering have synthetic
coverage. The fingerprint overlaps the existing driver range and adds no
unique P1 bytes. One controlled silent MAME call activated the secondary
built-in with the primary object's grid and reference frame. Both original
and native drivers processed primary then secondary and returned identical
position, delta, parent, flags, surface and boundary flags. The checker verifies
empty dynamic selection, stable grids and restoration of altered state. This
is one injected case. A second controlled case shifts the secondary object's
current and previous X frame by one pixel; both solver-pass positions and flags,
and the final return fields, matched the original. A third case shifts only
the secondary object's current X frame by one pixel, representing movement
between frames; pass order, positions, flags and final return fields matched.
Other geometries and multi-pass retry paths remain unverified. Reproduce with
`python tools/check_terrain_driver_multi_controlled.py --shift-frame
--mame C:\path\to\mame.exe --rompath C:\path\to\roms` (omit `--shift-frame`
for the matching-frame case, or use `--moving-frame` for the moving-frame case).
`drive_checked_terrain_collision` composes the P1 `0x0982E2..0x098543`
bounded driver with the separately fingerprinted ROM-list iterator. The
caller supplies the ROM list, stable non-overlapping addressed ranges, the
dynamic-record base and up to two built-in grid snapshots and reference
frames. It requires all eight dynamic-record metadata pointers to be readable
and zero, discovers zero or one active built-in in list order, and dispatches
the existing bounded driver. Nonzero or missing metadata, multiple active
built-ins, a missing matching snapshot or unsupported solver paths return
`nullopt`. This deliberately stricter check does not resolve nonzero dynamic
descriptors, integrate multiple objects into the solver or reproduce machine
side effects. Empty and secondary-object paths, missing data, active dynamic
metadata and multiple built-ins have synthetic tests. The fingerprint overlaps
the existing driver span and adds no unique P1 bytes.
One controlled silent MAME call disabled the primary built-in and enabled the
secondary. The captured eight metadata pointers were zero and write taps
reported no changes during the call. The native checked composition matched
the original's position, delta, parent, flags, surface and boundary flags. The
grid and object links are captured or restored by the reference exercise.
This is one injected case. Reproduce with `python tools/check_terrain_secondary_controlled.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`.
`drive_discovered_terrain_collision` composes P1 `0x0982E2..0x098543`
with the separately fingerprinted built-in and dynamic iterators, dynamic
descriptor lookup and bounded ground scan. The caller supplies the P1 object
list, stable addressed ranges, a nonzero dynamic-record base, actor identity,
two ordered built-in snapshots, their shared group table and the input frames
and collision configuration. It discovers candidates for each sweep, rebases
motion, runs the corresponding bounded collision loop, carries flags and
retry state, and scans ground before returning the final state. The loop ends
at the object that began the unchanged run, never simply at the end of the
list: after a round without a change the original starts the list again
(`0x098402`, `0x09844A`) and leaves at `0x098386`. The ground snap at
`0x0984B2` tests the sign of the vertical movement in that object's frame. Until
2026-12-26 native code stopped in the frame of the last object. With a moving
platform in the list the sign could then be the opposite one, and an actor
beside its wall landed on it or missed it wrongly. Unresolved
memory, malformed object inputs, unsupported loop or ground paths and inconsistent
tables return `nullopt`; the rounds are not limited, and `passes` records the
first 16. It does not model
evolving memory or machine side effects. A synthetic case exercises two
built-ins followed by an open dynamic object and rejects missing descriptor
data. Its fingerprint overlaps the existing driver range and does not imply
complete coverage of the original routine. One controlled silent MAME case
enabled two built-ins, then injected an open dynamic object immediately before
the original reached dynamic selection. Using the captured records as stable
input, the native driver matched the original's three solver-pass objects,
positions and flags, and its returned position, delta, parent, flags, surface
and boundary flags. Separate injected open-cell crossing and slope cases also
matched pass order and final state. The exercise restores the injected object,
descriptor, secondary grid and frame. A fourth controlled case zeroed movement
and the built-in grids, then supplied a flat dynamic surface. The original and
native drivers both selected the dynamic object as the grounded parent and
matched the pass and return fields. A fifth case cleared the built-in grids and
gave the actor horizontal movement into an injected dynamic slope. The dynamic
contact changed the requested movement; the original and native drivers both
revisited the two built-ins and dynamic object, matching all six solver passes
and final state. The exercise restores both grids and temporary object data.
These are controlled cases, not a general gameplay or retry-path guarantee. Reproduce with
`python tools/check_dynamic_terrain_solver_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms`, adding `--cross-cell`, `--slope`, `--ground-parent` or `--retry`
for the other cases.
`finish_player_collision` covers P1 `0x099E74..0x099E93`. It returns bits
8..23 of the surface value, calls the separately reconstructed motion refresh,
and reports whether status byte `+0x13` bit 6 requests the original `0x003094`
follow-up. The caller supplies the collision status, node, parent and frame
stamp, stores the returned word at `+0x6a`, and invokes the follow-up when requested;
the helper does not reproduce saved registers or call that routine. The
movement reference matched 100 surface stores and follow-up decisions; the
recorded decisions all requested the follow-up. Refresh has its own separate
reference checks. Synthetic tests cover both decisions and a nontrivial
surface word.
`player_collision_followup` covers P1 `0x003094..0x0030B1`, reached by the
handoff when status bit 6 is set. Given the actor's words at `+0x64` and
`+0x40`, it returns a proposed word write to `+0x1e` only when the high nibble
of the first word is `8`; the subtraction wraps to 16 bits. The caller must
apply that optional write to its actor state. It does not model the original
scratch-register or condition-code side effects. Both the unchanged path and
the write, including wraparound, have synthetic tests. All 100 paired calls in
the silent running capture performed a write and matched the native result;
the unchanged path has not yet been observed in that capture.
`disable_terrain_bounds` covers P1 `0x09745E..0x09746B`, returning zero for
collision fields `0x435c` and `0x435f`, in that order; the caller applies the writes and
retains other state. It has static and synthetic evidence only.
`setup_terrain_bounds` covers P1 `0x09746C..0x0974BB`: it clears field
`0x435c`, sets `0x435f` to `0xff`, selects the first player's, second player's
or fallback bounds source, and returns its four words for the caller to store
at `0x436e..0x4375`. The caller supplies the three source addresses and words,
and for other actors supplies the low-byte result of the external classifier
at `0x0D43DE`; this helper neither calls it nor reads memory. It does not
model register or condition-code side effects. Player two and external
classifier outcomes have synthetic tests. One hundred running calls matched
the source address, configuration bytes and copied words. All three supplied
source addresses happened to be equal in this capture, so it does not
distinguish the selection branches. A separate controlled run uses distinct
source addresses to check those branches.
`classify_terrain_actor` covers P1 `0x0D43DE..0x0D43FB`. It compares the low
16 bits of the actor address with the caller-supplied registry words at
`A5+0x6882` and `A5+0x68a6`, in that order, and returns `0`, `1` or `0xff`.
Only the low result byte is modeled; registers and condition codes are not.
`setup_terrain_bounds_for_actor` composes that classifier with bounds setup;
P1 `0x097478..0x09749B` fingerprints its selection and call site and overlaps
the existing bounds-setup fingerprint. The caller must supply the registry
words and all three source addresses and values. Both helpers have synthetic
coverage, including equal registry words, unmatched actors, and the direct
player-address bypass. Four controlled reference calls matched the classifier
and source-copy composition for first match, second match, no match and equal
registry entries. The disposable reference run restores the altered actor,
registry, pointers and bounds after each call. These are injected states, not
ordinary gameplay observations. Reproduce with `python tools/check_terrain_bounds_controlled.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`.
`read_dynamic_terrain_cell` reconstructs P1 `0x098BC6..0x098C0F` for a
caller-supplied dynamic-object descriptor and signed 16-bit pixel coordinates.
The first two descriptor bytes are signed cell offsets, followed by unsigned
width, height, special and group bytes; cell data begins at offset 10 in
row-major order with the vertical row inverted. Arithmetic follows the
original wrapping word operations. The helper requires at least 10 bytes and
returns `nullopt` for missing selected cell data or a cell index whose signed
word offset would point before the supplied descriptor. On an out-of-bounds
lookup the raw packed cell is zero but the special byte retains the width,
matching the original register behavior.
`decode_dynamic_terrain_cell` covers the dynamic branch of P1
`0x0974BC..0x097569`: it applies group-1 suppression, special collision flags,
the `0x435a` gate and the original tile scaling. It returns `nullopt` instead
of executing the original trap for a tile index at least `0x12`. Descriptor
pointer resolution, signed negative indexed reads, register/stack effects and
integration into the surface scanner are outside these two helpers' contracts.
Four controlled silent MAME calls matched raw and decoded outputs for normal,
out-of-bounds, group-1 suppression and special-flag cases. The disposable run
restores the temporary object link, descriptor bytes, collision flags and
object register after each call. Signed-coordinate, row ordering, truncated
input, negative-index rejection and trapped-index behavior also have synthetic
tests. Run `python tools/check_dynamic_terrain_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` to reproduce the controlled checks.
`read_dynamic_terrain_cell_from_ranges` covers the same P1
`0x098BC6..0x098C0F` lookup with the descriptor pointer read from object offset
`0x26`. The caller supplies non-overlapping addressed memory ranges containing
the pointer, descriptor header and selected cell. Missing or wrapping ranges,
null pointers and signed negative indexed accesses return `nullopt`; machine
register and memory effects are outside the contract. Split ranges, missing
data and invalid addresses have synthetic tests.
`probe_dynamic_terrain_surface` composes that lookup and dynamic decoding with
the bounded P1 `0x098664..0x09876F` single-object surface scan. The caller
supplies an already selected dynamic object, its local coordinates, prior best
surface, flags, collision fields and memory ranges. It returns the new best
and flags or `nullopt` for unsupported or unresolved paths; it does not select
objects, rebase coordinates or model machine side effects. One controlled
silent MAME scan injected an object selected by the original iterator after two
built-ins; the dynamic object replaced the prior best and the final distance,
object, cell, shape and flags matched. The checker verifies selection,
exhaustion and restoration of modified state. This is an injected case, not a
gameplay observation. Reproduce with `python tools/check_surface_dynamic_selected.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`. Both fingerprints
overlap existing ranges and add no unique P1 bytes.
`probe_selected_dynamic_surfaces` composes the built-in scan, dynamic selector,
frame rebasing and dynamic surface probe over stable caller-supplied ranges. It
requires exactly one selected dynamic object followed by selector exhaustion;
missing records, descriptor data, unsupported probe paths or a second selected
object return `nullopt`. It returns the final best and flags, built-in list,
selected dynamic object and final selector index. It does not model evolving
memory, machine side effects or the full collision driver. The composition is
fingerprinted at P1 `0x098664..0x09876F`, with its iterator, selector, lookup
and frame-rebase components covered by their separate fingerprints.
One controlled silent MAME case matched both built-in addresses, the selected
dynamic address, final surface fields and exhausted selector index, using
captured candidate records, object frames and descriptor data. The selected
object was injected; multiple selected objects have synthetic rejection
coverage. Reproduce with `python tools/check_surface_dynamic_selected.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`. The fingerprint
overlaps existing ranges and adds no unique P1 bytes.
`probe_multi_dynamic_surfaces` composes the P1 `0x098664..0x09876F` surface
scan with the separately fingerprinted iterator and selector. After the
built-ins it repeatedly selects from the eight dynamic slots, rebases into each
selected object's current frame, carries the best surface and flags forward,
and stops when the selector is exhausted. The caller supplies stable readable
memory ranges, a nonzero dynamic-record base, frames, grids and descriptor data. Unresolved data, unsupported
lookup and shape paths, and invalid iteration return `nullopt`. It reports
the selected object order and final iterator index, without reproducing machine
side effects or the full collision driver. Zero, one and two selected objects
and missing descriptor data have synthetic coverage, as does a scan of all
eight slots. One controlled silent MAME scan selected two injected objects in
distinct frames after two built-ins: the second replaced the first on an equal
distance, and native object order, final surface fields and exhausted index
matched. The altered records, descriptor and grid are restored after the scan.
Reproduce with `python tools/check_surface_dynamic_selected.py --multi
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`. This injected case
does not establish behavior across all gameplay paths. Its fingerprint overlaps
existing spans and adds no unique P1 bytes.
`probe_checked_terrain_surfaces` composes the P1 `0x098664..0x09876F`
built-in scan and P1 `0x098A7E..0x098BC5` dynamic fallback. The caller supplies
the same ROM list, addressed link ranges, stable grids and object frames as
the discovered built-in probe, plus the addressed dynamic records, actor slot
and actor reference. After the built-in scan it forms the original swept bounds
using the last object's current and previous frame, then runs the bounded
dynamic selector. It returns the result only when selection is exhausted
without selecting a dynamic object; missing data, unsupported paths or a
selected dynamic object return `nullopt`. It does not integrate the separate
dynamic-object probe, full machine side effects or evolving memory. Selected and
unresolved dynamic cases have synthetic tests. In one controlled two-built-in
scan, all eight captured dynamic records had null metadata; the native sweep,
exhausted selector index and final scan result matched the original. The check
verifies the recorded headers against the memory snapshot and rejects any
selected dynamic object. This is one controlled case, not evidence for
dynamic-object collision. Reproduce silently with
`python tools/check_surface_multi_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms --shift-reference --check-dynamic`.
Its fingerprints overlap existing scan and selector spans.
`probe_discovered_builtin_surfaces` composes the bounded P1
`0x098664..0x09876F` scan with the built-in list and pointer checks at P1
`0x0981FE..0x09823B`. The caller supplies the fingerprinted three-entry ROM
list, non-overlapping addressed byte ranges containing the links and targets,
the initial position and optional parent reference, stable grid snapshots and
current frames for any selected built-in objects, a shared group table, and
collision fields. It discovers active built-ins in list order, scans them,
and returns the selected list and fallback cursor alongside the best surface
and flags. The caller must establish that dynamic selection is empty and pass
that fact explicitly; false, missing selected data, invalid links, duplicate or
unsupported available objects and unsupported probe paths return `nullopt`.
It does not execute the dynamic selector or reproduce machine side effects.
One controlled MAME scan with two distinct object frames matched the captured
link targets, traversal order, fallback cursor and scan return; the checker
also verifies the target bytes against the audited P1. Inactive-list and
missing-data paths have synthetic tests. Other geometries and selected dynamic
objects remain unverified. The two fingerprints overlap existing spans and add
no unique P1 bytes.

P1 `0x099DC2..0x099E03` prepares the player collision call by clearing shared
fields `0x4356` and `0x435B`, setting `0x435A` from player flag bit 5, and
clearing one-shot direction flags while optionally suppressing horizontal delta.
`prepare_player_collision` models only those values; the preceding player-state
adjustment, other registers and the collision call itself are separate. It
matched 52 preparations in the ordinary jump-sweep trace. Those observations
did not set the directional restriction bits or bit 5. A separate disposable
reference session explicitly supplies seven controlled states covering both
direction restrictions, their allowed directions, both restriction bits, and
bit 5; all matched the native results. These forced states are not evidence of
natural gameplay frequency. `tools/check_player_collision_prep.py` runs or
rechecks that silent session. The checker compares the resulting delta, player
flags and all three prepared shared fields.
The immediately preceding P1 `0x099D80..0x099DC1` conditionally adjusts the
player's `0x30` and `0x34` fields and clears flag bits 3 and 4. The native
`adjust_player_collision_start` accepts the preceding check's low word and
player flag bytes explicitly; it preserves wrapping 32-bit negation and signed
right shift. Six controlled reference states matched, covering sign and flag
gates, both reversal directions and zero velocity. The test deliberately sets
registers and RAM in a disposable MAME session; it does not establish natural
gameplay frequency. Extreme integer boundaries have synthetic coverage only.
Run `tools/check_player_collision_prep.py --start` with the MAME and ROM paths
to reproduce the silent controlled check. The preceding checks, condition
codes and subsequent collision call are not represented by this helper.
`prepare_player_collision_entry` composes the two helpers over P1
`0x099D80..0x099E03`. Six controlled reference cases matched both the
intermediate player fields and the values supplied to collision. This bounded
entry point takes the preceding check's result as input and does not invoke
that check, the collision solver, or model processor condition codes. Its
fingerprint overlaps the two component ranges and adds no unique P1 bytes to
the inventory.

`prepare_grounded_collision` covers the bounded P1 `0x099F06..0x099FAB`
preparation around the separately reconstructed surface scan. The caller
supplies the scan's distance and shape, the actor's speed and flag bytes, and
the P1 `0x099E9A..0x099EE1` shape-mask table. When the scan reports contact,
the caller must also supply the two register values returned by the original
projection at `0x2E0522`, reconstructed separately as `project_grounded_speed`.
The helper selects the mask, composes projected or unprojected movement, clears
the two one-shot direction bits and, when a restriction applies, clears both
movement components. Missing projection, out-of-range or unaligned table
access returns `nullopt`. Surface scanning, collision, the projection call,
machine register and memory effects remain external. Controlled synthetic
tests cover the selection and restriction branches; neither this span nor the
table implies implementation of the surrounding frame driver.
The silent reference check `tools/check_grounded_collision_preparation.py`
matched 97 naturally captured calls across nine shapes, including 29 nonzero
table masks. The projection inputs were recorded from the original routine;
restriction and alternative mask-selection branches have synthetic coverage
only. These observations do not establish full gameplay coverage.

`project_grounded_speed` translates P2 `0x1E0522..0x1E053D`, mapped at
CPU `0x2E0522` in the observed bank. It receives D0 speed, the low word of
D1 orientation and the big-endian P2 bytes starting at `0x1E0086`. It shifts
the orientation right by eight, doubles the result, and reads signed 16-bit
coefficients at that offset and offset plus `0x80`. It arithmetically shifts
speed right eight bits, multiplies the resulting low signed word by each
coefficient, and returns the two 32-bit products in the original D0/D1 order.
The maximum indexed data range is P2 `0x1E0086..0x1E0305`; a short supplied
span returns `nullopt`. The result does not model modified registers or
condition codes. The caller is responsible for the correct P2 bank and for
supplying the surface scan's orientation; this helper does not execute that
scan or the surrounding player frame driver.
The silent grounded-preparation capture matched all 97 projection outputs,
covering three distinct speed/orientation pairs. Negative speed and table
bounds have synthetic tests; other angles and extreme speed values have not
been compared with MAME. Run `tools/check_grounded_collision_preparation.py`
with the MAME and ROM paths (or `--reuse-capture` for an existing capture).

`prepare_grounded_collision_from_surface` composes the preceding P1 preparation
and P2 projection using the supplied surface distance, shape and orientation.
It invokes the P2 projection only for the contact sentinel `0xFFFFFFFF`, then
passes that result to the P1 preparation. The caller supplies the P1 mask and
P2 coefficient bytes and still owns surface scanning and the following
collision call. A missing indexed table value returns `nullopt`; the no-contact
path does not require either table. The P1 fingerprint overlaps the existing
preparation fingerprint and contributes no additional unique P1 bytes.
All 97 captured calls also matched through this composed path without passing
the original projection outputs into the native code. They cover three
speed/orientation pairs and contact only; no-contact and direction-restriction
branches remain covered by synthetic tests.

`prepare_grounded_single_surface` composes P1 surface scan
`0x098664..0x09876F` with grounded preparation `0x099F06..0x099FAB` and the
P2 projection at `0x1E0522`. The caller supplies one selected built-in object,
its object-local coordinates and stable 4,096-byte grid, terrain flags and
field `0x435F`, player speed and flag bytes, and the group, mask and
projection tables. The helper derives field `0x435A` from player flag bit 5,
scans the grid, then uses the returned distance, shape and orientation for the
grounded preparation. It returns the scan and prepared movement, or `nullopt`
when a required path or table entry is unsupported. The caller must establish
that no other built-in or dynamic object is selected; discovery, coordinate
rebasing, the following collision call and register side effects are outside
the contract. Its P1 fingerprint overlaps the prior grounded-preparation
span; the scan and P2 projection are separately fingerprinted.
The silent reference check matched 97 complete single-object scan and
preparation paths using the captured terrain grid and replayed grid writes.
These were natural contact cases in the opening; they do not establish
multi-object behavior or complete player-frame integration. Run
`tools/check_grounded_collision_preparation.py` with the MAME and ROM paths;
the capture includes its own terrain snapshot for `--reuse-capture`.

`drive_grounded_single_object_and_status` composes the bounded grounded
single-object scan and collision driver with P1 `0x099E04..0x099E73`. It
returns the collision output and applies the returned status byte to the
post-preparation player flags and the caller-supplied previous `0x58` byte.
The caller retains the same single-object, stable-grid and reference-frame
preconditions as the collision driver. Motion refresh, surface handoff,
follow-up work and player-frame dispatch remain external. The fingerprint
overlaps the existing status routine and adds 12 unique P1 bytes for the
collision call and result-store sequence. A silent trace matched 97 natural
paired grounded collision and status returns; this does not prove every status
bit combination or complete gameplay coverage.

`drive_grounded_single_object_and_handoff` extends the bounded path through
P1 `0x099E04..0x099E93` and the separately fingerprinted refresh routine.
It copies collision position and velocity into the supplied motion node,
updates the node with the supplied frame stamp and the parent returned by
collision, and returns the surface word and follow-up decision. The caller
must supply a parent address matching the collision result and matching parent
data; a mismatch returns `nullopt`. The conditional follow-up itself remains
external. Its P1 fingerprint overlaps the status and handoff fingerprints and
adds no unique P1 bytes. Ninety-seven natural silent reference paths matched
through position, velocity, node refresh, status and handoff; these observations
do not cover every parent or collision path.

`drive_grounded_single_object_post_collision` extends that composition through
P1 `0x099E04..0x099E99`, the separately fingerprinted follow-up at
`0x003094..0x0030B1`, and the phase adjustment at `0x099FB0..0x099FDB`.
The caller supplies actor words `0x64`, `0x40` and `0x1E`; the helper performs
the follow-up only when the handoff requests it, preserves `0x1E` when the
follow-up does not write, then applies the post-collision adjustment to `0x40`.
It retains the bounded single-object and supplied-parent preconditions. The
surrounding player-frame dispatcher and other actor fields remain external.
The new fingerprint overlaps existing status and handoff ranges and adds six
unique P1 bytes. Ninety-seven natural silent captures matched through the
follow-up and post-collision fields; all captured calls requested and executed
the follow-up and took the unchanged phase branch. Other branches retain their
separate synthetic or controlled checks.

`drive_discovered_grounded_status` composes the P1 built-in-object iterator,
dynamic fallback check and surface scan with grounded preparation, the checked
single-object collision driver and player-status commit. Its P1 preparation
fingerprint is `0x099F06..0x099FAF`; the iterator, scan, driver, status and P2
projection have their own fingerprints. The caller supplies a stable snapshot
of one available built-in object, the addressed object links and dynamic
records, actor identity, frame references and ROM tables. The checked driver
requires all eight dynamic metadata pointers to be readable and null and at
most one built-in object to be selected. Missing ranges, a selected dynamic
object, extra selected built-ins or unsupported solver paths return `nullopt`.
Motion refresh, follow-up and the player-frame dispatcher remain external.
Ninety-seven natural silent reference paths matched from object discovery
through player-status commit. The checker verifies captured link targets
against P1 and pairs all eight recorded dynamic headers before comparing the
native results. The two unrecorded padding bytes per record are not read by
this contract. Its fingerprint overlaps the existing preparation span and adds
no unique P1 bytes.

`drive_discovered_grounded_post_collision` composes checked object discovery
and grounded collision through player-status commit, motion refresh, surface
handoff, conditional follow-up and the post-collision word adjustment. Its
P1 fingerprint `0x099E04..0x099E99` overlaps the existing single-object
post-collision range. The caller must supply stable addressed data for one
available built-in object, no non-null dynamic metadata, the actor fields and
the parent data matching the collision result. Unsupported discovery, collision
or parent states return `nullopt`. Ninety-seven natural silent reference paths
matched this entire bounded composition. They do not establish support for
selected dynamic objects, multiple active built-ins, or the full player-frame
dispatcher.

The flat horizontal shape-table entries at P1 `0x097636..0x097641` branch
to the no-intersection sentinel at `0x0977BA..0x0977C1` for shapes `0x2C`,
`0x30` and `0x34`. The native horizontal shape lookup returns that sentinel,
allowing a bounded same-cell advance. The vertical short-step path also accepts
the already-decoded shapes through `0x34`, with the guard at
`0x097F6E..0x097F9B` and the previously fingerprinted short-step block. The
controlled selected-dynamic capture observed shape `0x2C` on both axes; the
other newly admitted indices have synthetic coverage only. Cell crossings,
contacts and other unhandled shapes retain their existing guards.

`drive_multi_grounded_status` composes the existing multi-object surface scan
and discovered collision driver with grounded preparation and status commit.
The caller supplies stable snapshots of both built-in objects, addressed
dynamic records and descriptors, actor identity, frame references and ROM
tables. The component routines return `nullopt` for unsupported selections,
solver paths, mismatched group tables or unavailable memory. Marker mask and
marker-path controls are passed through to each collision-loop invocation.
Ninety-seven natural silent reference paths matched the composition with one
built-in object active and no selected dynamic object. One controlled MAME
case also matched through status with both built-ins active, and another with
both built-ins and a selected dynamic object. Motion handoff and the player-frame
dispatcher remain external. Its P1 preparation fingerprint overlaps the
existing `0x099F06..0x099FAF` span and adds no unique P1 bytes.
Run `tools/check_grounded_multi_controlled.py` with the MAME and ROM paths to
reproduce the controlled two-object comparison; it temporarily enables and
restores the second built-in for the scan and collision phases.

`drive_multi_grounded_post_collision` extends the multi-object-capable grounded
composition through motion refresh, surface handoff, the conditional
follow-up and post-collision fields. The P1 fingerprint `0x099E04..0x099E99`
overlaps the existing post-collision span. Parent data must match the collision
result and all multi-object component preconditions still apply. Ninety-seven
natural captures matched with one active built-in and no selected dynamic
object; one controlled capture matched with two active built-ins and another
with both built-ins and one selected dynamic object through post-collision
state. The player-frame dispatcher remains external. Run
`tools/check_grounded_multi_controlled.py --dynamic` with the MAME and ROM
paths to reproduce the selected-dynamic comparison; its injected state is held
stable through collision and restored afterward.

`scan_inactive_interactions` covers the bounded no-eligible-object and
inhibited paths through `0x07844E..0x078477`, the loop tail
`0x0785BA..0x0785C9`, the jump at `0x0037EE..0x0037F3` and the inhibit
test at `0x098C3A..0x098C49`. The caller supplies the inhibit byte, 16 stable
registry slots and each non-null object's byte at offset `0x69`. A nonzero
inhibit clears only the low word of `D7` and preserves the supplied `D6`,
`A0` and `A4`. With inhibit clear, every non-null entry whose object byte
equals its slot index is an eligible object and causes `nullopt`; otherwise
the scan returns `D6=16`, `D7=0`, `A0` equal to the final slot pointer and
`A4=0x106406`. It does not model condition codes or stack bus writes. Other
registers and memory are outside the returned contract. Synthetic tests cover
inhibition, empty slots, an ineligible object and rejection of an eligible
object; collision and writes involving an eligible object remain unknown.
One hundred natural opening callbacks with a clear inhibit byte and all 16
slots empty matched the returned `D6`, `D7`, `A0` and `A4` and preserved the
player's flags byte. This does not observe the inhibited or nonempty paths.

`interaction_vertical_check` reconstructs only the vertical component of
the eligible-object block at P1 `0x078478..0x0784DF`. The caller supplies the
actor's `0x34` and `0x40` longs, the optional parent's `0x18 - 0x20` delta,
the object's `0x40` and `0x48` longs, and descriptor words `0x06` and `0x0A`.
It returns `D1..D5` and whether either vertical separation branch was taken
or execution proceeds to the horizontal test. Both interval orderings compare
signed low words, while the final comparisons use signed longs. In particular,
the second descriptor `SWAP` leaves the first offset in `D2`'s low word.
Tests cover separation on either side, overlap and this retained low word.
Six controlled silent MAME cases matched `D1..D5`, covering both separation
paths, overlap, nonzero descriptor words and one parent-relative adjustment.
This does not establish all boundary or object states. The helper does not implement eligibility,
the horizontal component, collision flags, condition codes or memory effects,
and is not yet connected to the callback. Run
`tools/check_interaction_vertical_controlled.py` with the MAME and ROM paths
to reproduce the controlled comparison.

`interaction_horizontal_entry` covers P1 `0x0784E0..0x078515` once the
vertical check has passed. It takes the already parent-adjusted X velocity,
actor X, object X, object reference X, the object's flags byte, and descriptor
words at `0x04` and `0x08`. It returns `D0`, `D3`, `D4`, `D5` and whether the
unsigned descriptor-width comparison rejected the candidate. Object flag bit
zero negates all three long inputs before the calculation. `SWAP` preserves
both words and the descriptor-origin subtraction affects only the low word.
The helper does not change memory or model condition codes. If it does not
reject, the subsequent direction checks and collision-flag writes are external.
It is not yet integrated with the full callback. Seven controlled silent MAME
cases matched its register outputs across rejection and continuation, including
mirrored coordinates and word wraparound. The flags matched at the end of the
rejected path or immediately before the continuation path's later flag writes. Run
`tools/check_interaction_horizontal_controlled.py` with the MAME and ROM paths
to reproduce the comparison.

`interaction_horizontal_flags` covers P1 `0x078516..0x078599`, starting with
the registers produced by a non-rejected `interaction_horizontal_entry`.
It compares the low words of `D0` and `D5` to the signed descriptor midpoint,
uses signed `D3` and `D4` to choose whether to set bits `0x18` in the actor
and object flag bytes, and performs the original low-word origin subtraction
on `D5`. It rejects a previously rejected entry. The later descriptor-type
test (`0x07859A` onward), other registers, condition codes and memory writes
are outside the contract. The helper returns the resulting bytes rather than
mutating actor memory, and is not yet connected to the complete callback.
Seven controlled silent MAME cases matched `D5` and both flag bytes, covering
both directions, no change, both actors changing, and an object-only change.
Run `tools/check_interaction_flags_controlled.py` with the MAME and ROM paths
to reproduce the comparison.

`interaction_descriptor_check` covers P1 `0x07859A..0x0785B9`, after the
horizontal flag block. For descriptor types other than `1`, it preserves
`D0` and `D7`. For type `1`, it subtracts the object's `0x48` long from the
actor's `0x48` long, swaps the result's words, subtracts descriptor word
`0x06` from its low word and sets `D7` to `0xFFFFFFFF` if that word is at
least descriptor word `0x0A` in an unsigned comparison. It returns `D0` and
`D7` without modifying memory; condition codes and the surrounding callback
are outside its contract. Five controlled silent MAME cases matched `D0`, `D7`
and unchanged actor and object flags across type selection and the comparison
boundary. Unit tests additionally cover retained fractional bits. The helper
is not yet integrated; run `tools/check_interaction_descriptor_controlled.py`
with the MAME and ROM paths to reproduce the reference comparison.

`resolve_interaction_candidate` composes the eligible-object block at
`0x078478..0x0785B9`: it applies supplied parent X/Y deltas, performs the
vertical check, the horizontal entry and flag checks, and the descriptor-type
check. Inputs are snapshots of the actor, eligible object and descriptor;
the actor and object flag bytes must have distinct storage and the supplied
snapshots must remain stable for the call. The caller is responsible for
object discovery, eligibility and applying the returned flag bytes to memory.
It returns `D0..D5`, `D7`, both flags and the
exit path. Condition codes, other registers, stack activity and the enclosing
16-slot scan remain outside the contract. Its fingerprint overlaps the
individual helper spans, and must not be interpreted as additional unique ROM
coverage. Six controlled silent MAME cases matched all returned registers,
flags and exit paths, including vertical and horizontal rejection, an
object-only flag change and a descriptor result. These composition cases use
zero parent deltas; parent-relative arithmetic is covered separately. Run
`tools/check_interaction_candidate_controlled.py` with the MAME and ROM paths
to reproduce the comparison.

`scan_interaction_registry` composes P1 `0x07844E..0x0785C9` with the
separately fingerprinted inhibit test and eligible-object block. It accepts
the inhibit byte, actor address, 16 object-slot snapshots and the incoming
registers and actor flags. With inhibit set it clears only the low word of
`D7`; otherwise it scans in slot order, applies eligible candidates, carries
actor flags and `D7` forward, and returns the final `D0..D7`, `A0`, `A4` and
object flag bytes. It replaces each candidate snapshot's `D7` and actor flags
with the current scan state, and its object flags with the slot snapshot. The
caller applies returned bytes and must provide stable
actor, parent, object and descriptor snapshots with no descriptor or parent
memory aliasing the modified flag bytes. Addresses must be normalized so that
physical aliases are represented identically. Non-null actor and object records
must be disjoint, and eligible candidates must agree on actor motion fields.
The helper rejects overlapping records, missing eligible candidates and
inconsistent actor fields. Condition codes, other registers, stack activity
and memory writes are outside the contract. Six controlled silent MAME
single-eligible-object scans matched the returned registers and flag bytes. A
controlled two-object scan also matched, including propagation of actor flags
and `D7` across objects and distinct object flag outcomes. Synthetic tests cover
inhibition and rejected invalid snapshots; the span overlaps the previously
tracked interaction fingerprints. Run
`tools/check_interaction_candidate_controlled.py` and
`tools/check_interaction_registry_multi_controlled.py` with the MAME and ROM
paths to reproduce the comparisons.

`read_interaction_registry_snapshot` adapts the P1 `0x07844E..0x0785C9`
interaction scan to supplied, non-overlapping address ranges. It reads the
inhibit byte at `0x10C521`, the 16 registry records at `0x106386`, the actor
fields, parent displacement, non-null object slot and flag bytes, and the
eligible objects' position fields and six descriptor words. Descriptor ranges
may be in ROM or RAM. An optional X-velocity override represents the temporary
actor `0x30` value used by the grounded caller. This reader requires all
documented actor and parent fields even if the callback is inhibited or the
registry has no eligible objects; incomplete, overlapping or wrapping ranges
return `nullopt`. The returned snapshot must be kept consistent with the
memory used for the scan.

`apply_interaction_registry_flags` adapts the P1 `0x078524..0x078599` flag
writes to a caller-supplied mutable work-RAM range. It recomputes the bounded
scan's expected flag values, then verifies the inhibit byte, actor flag,
registry pointers, non-null object slot IDs, eligible descriptor pointers and
eligible object flags before making any writes. It returns false without
changing RAM on any mismatch or inaccessible address. Actor/object motion,
parent data and descriptor contents must remain stable between snapshot and
commit; those values are not revalidated. The caller must also respect the
scan's normalized-address and non-aliasing preconditions. Unit tests cover ROM
descriptors, the velocity override, ambiguous ranges and several stale-memory
failures without partial writes. A controlled two-object silent MAME capture
also matched when its actor, registry, object and descriptor bytes were read,
scanned and committed by these adapters. Run
`tools/check_interaction_registry_multi_controlled.py` with the MAME and ROM
paths to reproduce this case. These adapters do not invoke the grounded frame
driver.

`drive_grounded_bounded_entry_post` models P1 `0x099EEC..0x099F05` around the
separately reconstructed bounds setup, then calls the bounded multi-object
grounded path. The original temporarily places speed in actor field `0x30`,
calls the separate `0x07844E` interaction routine, restores field `0x30`, and
sets up terrain bounds. The helper reports the temporary and restored values,
selects bounds using the supplied actor and source snapshots, and returns the
subsequent bounded result. **The `0x07844E` interaction routine is not
invoked by this helper:** its inputs must already reflect all of that routine's
effects. Only the separate bounded inactive scan above is implemented; eligible
object interaction remains open. The caller must also satisfy the multi-object,
parent, stable-memory and ROM-table preconditions. Unsupported bounds or
downstream paths return `nullopt`. Ninety-seven natural MAME captures matched
the field restoration, selected bounds and downstream state after the external
callback. These captures do not verify the callback's implementation or its
effects; those remain supplied by the caller. Run
`tools/check_grounded_collision_preparation.py --entry` with the MAME and ROM
paths to reproduce the silent comparisons.

`drive_grounded_interaction_entry_post` composes the bounded interaction
registry scan with `drive_grounded_bounded_entry_post` over P1
`0x099EEC..0x099F05` and the separately fingerprinted component paths. It
models the temporary actor `0x30` value as `speed`, feeds the interaction's
resulting actor flags into grounded preparation, and returns the interaction
registers and per-object flag bytes alongside the grounded result. The caller
must apply the returned object flags and ensure the actor, parent and terrain
snapshots agree across both components. Object flag writes must not alias the
terrain snapshots or other inputs consumed by the grounded phase. Eligible
candidate X velocities must equal `speed`, and incoming registry actor flags
must equal the supplied `flags_13`; otherwise the helper returns `nullopt`.
All registry and grounded component preconditions still apply. Ninety-seven
natural MAME calls matched from the interaction scan through post-collision
state with an empty interaction registry. Five controlled cases also matched
end to end with an active interaction object: the original callback set actor
and object flags and the original grounded code consumed the actor flags.
These cases use a temporary, disjoint object at the player's live position;
its scratch storage is restored after the callback. Run
`tools/check_grounded_collision_preparation.py --entry` for the natural
comparison or `--active-entry` for the controlled active comparison, with the
MAME and ROM paths.

`plan_grounded_interaction_entry_from_memory` composes the registry snapshot
reader with `drive_grounded_interaction_entry_post` for P1
`0x099EEC..0x099F05` and the separately fingerprinted component paths. It reads
the interaction snapshot using the temporary `speed` override and verifies
that the memory actor `0x30` and `0x60` longs match `saved_field_30` and
`speed`. It returns the snapshot and the planned interaction and grounded
results without modifying memory; missing or inconsistent memory or an
unsupported component path returns `nullopt`. Interaction and terrain ranges,
actor/parent snapshots and non-aliasing assumptions must describe the same
stable original state. The caller still has to apply the complete grounded
state: applying only `apply_interaction_registry_flags` writes the intermediate
interaction flags, not the final actor state after grounded movement. The
planner itself performs no commit; the bounded atomic commit is described below.

`apply_grounded_interaction_entry_to_memory` covers `grounded_memory_entry_commit`
(`P1 0x099E0A..0x099E99`, adding no additional unique P1 bytes beyond existing
overlapping spans) and pairs with `plan_grounded_interaction_entry_from_memory`
(`grounded_memory_entry_planned`, now promoted to reference-observed). It
validates `[actor, actor + 0x6c)` work-RAM bounds and writes the planned actor
collision fields, surface word at `+0x6a..+0x6b`, and interaction object flag
bytes atomically on commit. Five active controlled grounded frames in
`build/grounded_active_interaction_reference/` matched silent MAME for both
memory planning (`groundedmemoryentrypost`) and atomic full-frame RAM commit
(`groundedmemorycommitpost`) via `python tools/check_grounded_collision_preparation.py --entry --active-entry --reuse-capture --mame dummy --rompath ROM`.

`drive_airborne_interaction_entry_post` covers `airborne_interaction_entry_post`
(`P1 0x099D74..0x099E99`, +12 unique P1 bytes `0x099D74..0x099D7F`). It
composes `adjust_player_collision_start`, `prepare_player_collision`, the
non-grounded interaction callback path, motion/status/handoff/follow-up, and
post-collision phase update. Running `python tools/check_airborne_entry_reference.py`
against `recomp_probe airborneemptyinteractionentrypost` matched all 157 captured
airborne jump frames across `stage_jump` (53/53), `stage_jump_left` (52/52),
and `stage_jump_sweep` (52/52); `stage_tests` covers active candidate
bounce/reversal and boundary rejections synthetically.

`drive_airborne_collision_wrapper` covers `airborne_collision_wrapper` (`P1
0x092BD6..0x092C11`, 60 bytes, +38 unique P1 bytes `0x092BD6..0x092BF9` and
`0x092C10..0x092C11`). It applies the optional mid-air facing toggle (`P1
0x092BEA`: when `(filtered_input_word & 0x0050) != 0` and `(flags_98 & 0x08) != 0`),
saves pre-collision `field_34`, invokes `drive_airborne_interaction_entry_post`,
and applies `player_jump_collision_field` (`P1 0x092BFA..0x092C0F`). Its
caller-supplied `filtered_input_word` and `flags_98` come from `P1 0x092B1C`,
which remains external. The mid-air facing toggle (`0x092BEA`) was never hit in
the recorded captures and has synthetic unit coverage in `stage_tests`, alongside
untriggered-toggle and register-mismatch rejections.

`player_jump_landing_transition` covers `player_jump_landing_transition` (`P1
0x09404A..0x094059`, +16 unique P1 bytes), transitioning the state handler to
`kPlayerJumpLandingHandler` (`0x0009387E`) when grounded bit 6 of `flags_13` is
set and retaining `current_handler` otherwise. `drive_player_jump_frame` covers
`player_jump_frame_step` (`P1 0x094002..0x094043`, 66 bytes, +4 unique P1 bytes
`0x094036..0x094039`), composing vertical easing (`0x093FEE`), horizontal
easing (`0x094002`), `drive_airborne_collision_wrapper`, `player_jump_phase_flag`,
and `player_jump_landing_transition`. Host input acquisition (`0x092B1C`),
animation tick (`0x002A4E`), and the common frame epilogue (`0x094A30`) remain
external. Running `python tools/check_airborne_entry_reference.py` via
`recomp_probe playerjumpframepost` matched all 157 captured airborne jump frames
across `stage_jump` (53/53, 2 landings), `stage_jump_left` (52/52, 1 landing),
and `stage_jump_sweep` (52/52, 2 landings), matching all 5 landing writes to
`0x0009387E`.

`dispatch_player_running_branch` covers `player_running_branch_dispatch` (`P1
0x0941E0..0x09427F`, 160 bytes, +108 unique P1 bytes `0x0941EE..0x094259`). It
composes `tick_player_movement`, the grounded bit-6 guard to
`kPlayerRunningFallHandler` (`0x00094074`), `filter_player_input` (`BSR
0x092B1C`), turn/skid (`0x0009409E`) vs. in-place facing flip (`field_96 == 2`),
stop deceleration (`0x0009390A`) vs. idle (`0x000938AE`), jump entry
(`0x00093FB0`), crouch (`0x00093BBE`), optional second-filter special branch
(`0x00093B08`, using flipped `flags_13`), and running velocity computation
(`player_running_velocity` -> `kPlayerRunningContinueAddress` `0x00094280`). Host
input buffer lookup (`0x09F192`) is supplied by the caller via `PlayerInputFilter`
with precondition `input.orientation == flags_13`. Running `python
tools/check_player_running_dispatch.py` matched all 247 captured running frames
across `stage_motion` (100/100 continue), `stage_jump` (47 continue + 2 jump
entries), `stage_jump_left` (45 continue + 1 turn/skid + 2 jump entries), and
`stage_jump_sweep` (48 continue + 2 jump entries). The fall, in-place flip,
stop-decel/idle, crouch, and special second-filter branches have synthetic unit
coverage in `stage_tests` only.

The Mission 1 player state-transition helpers connect animation setup, running,
running-jump, turn/skid, landing recovery, and idle branch dispatch across eight
additional fingerprinted P1 spans (`player_upper_state_reset` `0x092A48..0x092A63`
synthetic; the remaining seven reference-observed via
`python tools/check_player_state_transitions.py`):
- `reset_player_upper_state` (`player_upper_state_reset`, `P1 0x092A48..0x092A63`,
  28 bytes, `SYNTHETIC`): pure four-field upper-body reset (`field_96 = 0`,
  `field_8e = 0xFF`, `field_8f = 0xFF`, `field_7a = 0x00094EF0`). Covered
  synthetically by `stage_tests`.
- `select_and_init_player_animation` (`player_animation_select_init`, `P1
  0x092A64..0x092A93`, 48 bytes): composes `select_player_animation` with
  `initialize_player_animation` (`P1 0x002A0E`, speed `0x0100`). Matched all 24
  recorded animation selection/init pairs (`stage_motion` 1, `stage_jump` 7,
  `stage_jump_left` 9, `stage_jump_sweep` 7); zero-entry fallback and out-of-range
  rejections have synthetic tests.
- `enter_player_running_jump` (`player_running_jump_entry`, `P1 0x093FB0..0x093FC1`,
  18 bytes, composed with `make_player_jump_setup` `0x093FDC..0x093FE9`): selects
  and initializes the running-jump script from `kPlayerRunningJumpAnimTable`
  (`0x091814`), sets `field_8e = 3`, and initializes vertical jump velocity
  `0x000A9000` and handler `0x00093FEA`. Matched all 6 running-jump entries across
  `stage_jump` (2), `stage_jump_left` (2), and `stage_jump_sweep` (2).
- `enter_player_running` (`player_running_entry`, `P1 0x0941B4..0x0941DF`, 44
  bytes): selects and initializes the running animation from
  `kPlayerRunningAnimTable` (`0x091794`), applies `make_player_movement_setup`
  (overwriting track speed to `0x0280`), sets `field_50 = 0x000F7714` and
  `field_75 = 0`, and continues to `0x000941E0`. Matched all 11 running entries
  across `stage_motion` (1), `stage_jump` (3), `stage_jump_left` (4), and
  `stage_jump_sweep` (3).
- `enter_player_running_turn` (`player_running_turn_entry`, `P1 0x09409E..0x0940FF`,
  98 bytes): models `field_96 == 1` (`0x00094140` before facing flip), `BCHG #0`
  on `flags_13`, `field_96 == 2` (`0x000941B4`), signed `field_90 > 0` animation
  table selection (`0x090F14` vs. `0x090ED4`), `reset_player_upper_state`,
  directional `field_60`, and continuation `0x00094100`. Matched the recorded turn
  entry in `stage_jump_left` (flipping `flags_13` `0x40 -> 0x41` with script
  `0x002EDAE0` and `field_60 = 0xFFFD0000`); `field_96 == 1`, `field_96 == 2`, and
  positive/negative `field_90` branches have synthetic coverage only.
- `dispatch_player_turn_branch` (`player_turn_branch_dispatch`, `P1
  0x094100..0x094125`, 38 bytes): checks `input.orientation == flags_13`,
  ungrounded bit 6 (`0x00094074`), `field_96 != 0` (`0x000941B4`), and filtered
  input (`0x00093FB0` jump / `0x00093BBE` crouch / fall-through `0x00094126`).
  Matched both turn frames in `stage_jump_left` (`0x00094126`); other branches
  have synthetic coverage only.
- `dispatch_player_landing_idle_handoff` (`player_landing_idle_handoff`, `P1
  0x0938FA..0x093909`, 16 bytes) and `dispatch_player_idle_branch`
  (`player_idle_branch_dispatch`, `P1 0x093966..0x0939B1`, 76 bytes): connect
  landing recovery (`0x000938FA`) to standing/idle branch dispatch
  (`0x00093966`) and transitions back to `enter_player_running` (`0x000941B4`).
  Matched all 5 captured landing-to-idle-to-run transitions (`stage_jump` 2,
  `stage_jump_left` 1, `stage_jump_sweep` 2); idle setup (`0x0009393C`), standing
  jump (`0x00093FC2`), crouch (`0x00093BBE`), special (`0x00093B08`), fall
  (`0x00094074`), and idle continue (`0x000939B2`) branches have synthetic
  coverage only. Host input lookup (`0x09F192`), animation frame execution
  (`0x002A4E`), and the common player epilogue (`0x094A30`) remain external.

The core player animation script VM timing/action routines and remaining entry/turn
completion handlers add seven fingerprinted P1 spans (`player_animation_timing_step`,
`player_animation_write_byte_action`, `player_animation_write_word_action`, and
`player_landing_recovery_entry` reference-observed; `player_turn_completion_transition`,
`player_standing_jump_entry`, and `player_fall_entry` static/synthetic):
- `step_player_animation_timing` (`player_animation_timing_step`, `P1
  0x002AF0..0x002B75`, 134 bytes, `OBSERVED`): executes opcode `0x00` timing and
  delay consumption, skip-flag pass checks (`DB07`/`DB08`), `0x28` end-marker
  carry (`ORI #1, CCR`), and multi-pass loop continuation (`BNE 0x002A80`).
- `decode_player_animation_action` (`player_animation_write_byte_action`, `P1
  0x002D70..0x002D91`, 34 bytes; `player_animation_write_word_action`, `P1
  0x002D92..0x002DB3`, 34 bytes, `OBSERVED`): decodes P2 opcode `0x34` actor byte
  writes and opcode `0x38` actor big-endian word writes, gating side effects on
  `pass_count == 0` while advancing the P2 script offset by 4 bytes. Together
  with `step_player_animation_timing`, `python tools/check_player_animation_vm.py`
  matched all 418 `REFERENCE_PLAYER_ACTION` writes (204 byte writes, 214 word
  writes), 400 clock steps, and 343 delay consumes across all four captures
  (including multi-consume frames and the `0x28` end-marker carry at `0x2EDAF2` in
  `stage_jump_left`). Skip-flag pass checks (`DB07 != 0`), speed clamping
  (`0x0800`), `delay == 0`, and `pass_count > 0` action suppression retain
  synthetic unit coverage in `stage_tests`; outer script opcode loop (`0x002A64`),
  sprite frame submission (`0x04`), sound actions (`0x3C`), and jump commands
  (`0x08`) remain external.
- `enter_player_landing_recovery` (`player_landing_recovery_entry`, `P1
  0x0938AE..0x0938F9`, 76 bytes, `OBSERVED`): branches to `0x0009390A` when signed
  `field_90 > 0` or `field_96 != 0`; otherwise clears `field_90`, initializes
  `kPlayerLandingRecoveryAnimTable` (`0x090E94`), calls
  `reset_player_upper_state`, clears bit 5 of `flags_98`, zeroes `field_60`, and
  continues to `0x000938FA`. `python tools/check_player_state_transitions.py`
  matched all 6 captured landing recovery entries across `stage_jump` (2),
  `stage_jump_left` (2), and `stage_jump_sweep` (2); signed `field_90 > 0` and
  `field_96 != 0` deceleration paths have synthetic coverage in `stage_tests`.
- `player_turn_completion_transition` (`P1 0x094132..0x09413B`, 10 bytes,
  `SYNTHETIC`), `enter_player_standing_jump` (`player_standing_jump_entry`, `P1
  0x093FC2..0x093FDB`, 26 bytes, `SYNTHETIC`), and `enter_player_fall`
  (`player_fall_entry`, `P1 0x094074..0x094099`, 38 bytes, `SYNTHETIC`): cover
  turn-completion handoff back to `0x000941B4` on animation finish, standing jump
  setup (`kPlayerStandingJumpAnimTable` `0x0917D4`, `field_50 = 0x000F772C`), and
  ledge-fall setup (`0x0917D4`, `field_78 = 0xFF`, `field_76 = 0` ->
  `0x00093FEA`). Unit-tested synthetically in `stage_tests`.

`rebase_terrain_surface_position` covers P1 `0x09869C..0x0986B5`. It adds the
optional source frame's current position and subtracts the destination frame's
current position with wrapping 32-bit arithmetic. Previous positions and
velocities are not used; the caller supplies the frame values. In one controlled
MAME scan, conversion from the player's parent to the first object and then to a
distinct second object matched both captured local positions. Absent sources and
wraparound have synthetic tests. Its fingerprint overlaps the probe span.
`probe_builtin_terrain_surfaces_world` composes that conversion and the bounded
P1 `0x098664..0x09876F` probe for zero, one or both built-in objects in original
list order. It consumes caller-supplied frames, stable grids, a shared group table
and flags; object discovery, selected dynamic objects and machine side effects
remain external. One controlled scan with a parent and distinct object frames
matched the original return and carried flags. Additional frame combinations
and dynamic objects remain unverified. Reproduce with
`python tools/check_surface_multi_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms --shift-reference`. Its fingerprint duplicates the
existing bounded probe span.
`probe_builtin_terrain_surfaces` composes the bounded P1 `0x098664..0x09876F`
surface scan for zero, one or both built-in objects in original list order.
The caller supplies each object's local coordinates and stable grid, a shared
group table, initial flags and collision fields, and must establish that no
dynamic object is selected. Flags and the best surface carry between objects;
duplicate, reversed or unsupported objects return `nullopt`. Coordinate-frame
conversion, object discovery, dynamic objects and register, stack and other
state effects remain external. One controlled silent MAME scan with two
equal-distance built-in objects matched the original's inputs, carried flags,
second-object tie replacement and final returned fields. The run temporarily
copies the primary grid and reference coordinates to the secondary object,
then verifies restoration of that grid and its modified fields. Empty lists,
invalid order and duplicate objects have synthetic coverage. Other two-object
geometries are not yet reference-verified. Run
`python tools/check_surface_multi_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` to reproduce it silently. Its fingerprint
duplicates the single-object span and adds no unique P1 bytes.
`probe_single_terrain_surface` reconstructs the bounded one-built-in-object
path through P1 `0x098664..0x09876F`. The caller supplies object-local fixed
point coordinates, flags, collision fields, a stable 4,096-byte grid and any
group table, and must establish that no other built-in or dynamic object is
selected. It combines the existing cell lookup, shape filtering, vertical
distance, sample and best-result routines and returns the best distance,
object, surface, shape and final flags. Other object types or unsupported
lookup, filter, shape and orientation paths return `nullopt`. Coordinate-frame
conversion, object iteration, registers, stack and other state side effects
are outside its contract. The movement checker snapshots the replayed grid at
the first lookup and rejects writes during the scan or other selected objects;
100 original calls matched the five returned fields. Empty grids, consecutive
solid cells and invalid object types have synthetic tests. Other game
situations remain unverified. Its fingerprint overlaps the
previous scan components.
`initialize_terrain_surface_scan` covers P1 `0x098664..0x09868B`. It returns
the initial best distance `0x80000000`, object `0`, surface `0x4000`, shape
`0`, horizontal and vertical probe deltas `0` and `0xfff80000`, and direction
byte `0xff`. The caller stores these fields and initializes the separately
reconstructed terrain iterator. Register, stack and unrelated state effects
are outside its contract. One hundred running initializations matched the
original stored fields and probe deltas before object traversal.
`apply_terrain_surface_sample` composes the sample decision and best-result
update at P1 `0x0986CE..0x098755`. The caller supplies the initial or prior
best, selected object and already evaluated samples; an unsupported selected shape or
missing required second sample returns `nullopt`. Cell lookup, filtering,
distance evaluation, iterator control, register and memory side effects are
outside this bounded composition. Its fingerprint overlaps the two component
fingerprints and adds no unique bytes. One hundred single-object running scan
results matched the composition. Skip branches have synthetic coverage;
object discovery and reference-frame conversion remain unimplemented in this
composition.
`choose_terrain_surface_sample` covers P1 `0x0986CE..0x098727` of the
pre-collision surface scan. Given the filtered first cell and its evaluated
distance, it returns that cell when the distance is unsigned-greater than
`0x80000000`. Otherwise the caller must supply the filtered cell below and
its distance; two consecutive shape-`0x3c` cells skip the candidate, while
other second-cell distances are adjusted by eight pixels except for the
sentinel. A missing required second sample returns `nullopt`. The caller owns
cell lookup, filtering, distance evaluation, coordinates, registers and other
side effects; a skipped result's sample is not meaningful. The running trace
matched 71 first-cell and 29 second-cell choices. Sentinel, consecutive-solid
skip and wrapping cases have synthetic tests only.
`select_terrain_surface` covers the best-candidate update at P1
`0x098728..0x098755` in the pre-collision surface scan. It retains the prior
result for distance `0x80000000` or an unsigned distance smaller than the
current best; a greater or equal distance selects the candidate, preserving
its group and replacing its shape with the separately reconstructed orientation.
The caller supplies an already-evaluated distance, cell and object. Unsupported
selected shape indices return `nullopt`; candidate discovery, distance
evaluation, initial scan state, machine registers and scan side effects remain
outside this helper. Sentinel, equal-distance and invalid-shape behavior have
synthetic tests. The silent running capture matched 100 complete scan returns,
each with one evaluated candidate; it does not establish multi-candidate or
tie coverage.
`terrain_post_loop` covers P1 `0x098394..0x0983B1`: given the saved origin,
the solver's returned position, its shape and the collision flags, it restores
the origin and computes wrapping 32-bit actual deltas, setting flag `0x0200`
for shape `0x003c`. The caller supplies the saved state and solver result;
the following delta comparison and retry branches are not part of this helper.
The silent running capture matched all 102 observed post-loop results and the
left-boundary capture matched all 169. The shape-marker branch and wrapping
cases also have synthetic unit coverage.
`decide_terrain_retry` covers P1 `0x0983B2..0x0983F1`: it compares the
actual and requested movement, updates collision flag `0x0002`, the previous
object pointer and the first-pass byte, and reports the branch to the bounds
stop when either boundary word is `0xffff`. The caller supplies the saved
requested deltas, current object, boundary flags and existing retry state;
traversal, the stop handler and later retry decisions remain outside its
contract. All 102 running decisions and 169 left-boundary decisions matched,
including 71 changed-movement cases across both captures. Neither ordinary
capture reached the boundary-stop branch. A separate disposable run with
deliberately injected requested movement and boundary words reached and
matched each of the two stop conditions; these are controlled states, not
ordinary gameplay observations. Run `python tools/check_terrain_retry_controlled.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms` for that silent check.
Older captures without the driver taps must be regenerated for these checks.
`terrain_sweep_bounds` covers P1 `0x098AA4..0x098ACF` in the terrain-object
selector. It forms a 32-bit wrapping end position from the start and delta,
adds a supplied reference's previous position to the start and its current
position to the end when present, and orders each axis using signed
comparisons. The caller supplies any reference explicitly; object iteration,
candidate filtering and overlap checks are not included. Three parent-relative
calls in the running capture and eight in the latest left-boundary capture matched
the original. No-parent,
signed-boundary and wraparound cases have synthetic unit coverage.
`terrain_candidate_overlaps` covers P1 `0x098B36..0x098B9B` for one
already-eligible candidate. It builds bounds from the candidate's current and
previous positions and the descriptor's signed 8-pixel offsets, then applies
the original signed overlap comparisons and unsigned size arithmetic,
including the byte-wrapping height increment. The caller must validate the
descriptor and perform the preceding slot, metadata-pointer and ancestry
filters; selection iteration is outside this function. A disposable reference
run injected two overlapping candidates (one with a negative horizontal
offset) and one separated candidate; all three decisions matched. The run
restores the overwritten object and scratch memory and, for accepted cases,
prevents the modified candidate from being used afterward. These are controlled
states rather than observed ordinary gameplay. Boundary equality and the
wrapping height have synthetic tests only.
Run `python tools/check_terrain_candidate_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` for the silent controlled check.
`read_terrain_candidate_header` reads the parent pointer at offset `0x10`,
the current and previous coordinates at `0x14..0x23`, and the metadata pointer
at `0x26` from a big-endian object record. P1 `0x098AE2..0x098B5D` fingerprints
the code using those fields. The caller must provide at least `0x2a` bytes and
resolve or validate the returned pointers separately; the parser does not
follow links. Its output matched two records from the controlled two-object
reference scan, and truncated and byte-order cases have unit coverage. Its
fingerprint is entirely within the selector range, adding no unique P1 bytes.
`resolve_terrain_candidate` uses the same P1 `0x098AE2..0x098B5D` field and
parent-link evidence to assemble a selector candidate from caller-supplied
addressed byte ranges. The ranges must be non-overlapping, stay within the
32-bit address space and contain every requested byte; missing, ambiguous or
wrapping reads fail. A null metadata pointer produces an absent descriptor
without following parent links. Otherwise the caller must supply the four
descriptor bytes and each link needed to decode up to four ancestors, even
when a later selector filter would skip the object. The ranges are borrowed;
this helper neither maps Neo Geo hardware nor dereferences host pointers.
Two controlled reference records and their captured descriptors resolved to
the expected fields with null parents; a separate controlled four-link chain
also matched the captured record and link bytes. Split ranges and error paths
have synthetic unit coverage. The fingerprint duplicates the header range
and adds no unique P1 bytes.
`select_terrain_candidate_from_ranges` composes the bounded resolver with the
selector over records at the original `0x2c`-byte stride. It skips the actor's
slot before reading it, resolves candidates in scan order, stops reading after
a match and returns `nullopt` for data it cannot resolve. The resolver's
conservative pointer preconditions still apply, including to candidates later
discarded by ancestry filtering. An initial index of 8 or greater returns
without reading ranges. The captured two-object controlled scan matched the
range-backed selector's result and next index. Separate controlled checks
matched a self-skip without supplying that record and a four-link ancestry skip
using captured link bytes; missing-data and address-overflow behavior have
synthetic coverage. This composition duplicates the
`0x098A7E..0x098BC5` selector fingerprint and adds no unique P1 bytes.
`resolve_builtin_terrain_link` reconstructs the pointer checks at P1
`0x098220..0x098233` for one built-in terrain object. It reads the big-endian
pointer at object `+0x2c`; if it is nonzero, it reads that object's target at
`+4`. Either zero denotes an inactive entry. The caller supplies validated,
non-overlapping byte ranges and receives `nullopt` for missing or wrapping
reads. The running trace supplied 704 observations of two distinct links,
one with a nonzero target and one with a zero target; both matched. A zero
metadata pointer and invalid-range cases have synthetic tests. List iteration
and the dynamic fallback are outside this helper.
`next_builtin_terrain_object` reconstructs the built-in list traversal at P1
`0x09820C..0x09823B` using the fingerprinted three-longword table at
`0x0981F2..0x0981FD`. The caller provides the table bytes, readable object
ranges and a cursor aligned to one of its entries. The table must end with a
zero longword. Inactive links are skipped; a nonzero target returns that object
and the advanced cursor, while the zero entry reports dynamic fallback without
running the dynamic selector. Missing data, malformed tables and invalid
cursors return `nullopt`. The silent running trace matched 704 calls, including
402 object returns and 302 fallbacks. Synthetic tests cover null metadata,
malformed tables and missing or invalid inputs. The list's data fingerprint
is tracked separately from instruction spans.
`initialize_terrain_iterator` composes P1 `0x0981FE..0x09820B` and its jump
target `0x098A76..0x098A7D`: it resets the built-in cursor to `0x0981F2` and
the dynamic index to zero. It returns those two values without modifying other
collision state; the caller owns their storage and subsequent iteration. The
silent running trace matched all 402 recorded reset pairs. Both disjoint P1
spans are fingerprinted separately.
`next_terrain_object_from_ranges` composes this built-in traversal with the
range-backed dynamic selector at P1 `0x098A7E..0x098BC5`. The caller supplies
the current list cursor, dynamic index, dynamic-record base, actor state and
readable ranges. An active built-in object leaves the dynamic index unchanged;
fallback runs the dynamic selector and returns its next index. Missing data
returns `nullopt`; caller-owned iterator initialization and the resolver's
conservative pointer preconditions remain outside this function. A controlled
reference trace matched an inactive built-in object followed by dynamic
fallback, rejection of one dynamic candidate and selection of the next.
The built-in-only and exhausted paths have synthetic unit coverage. Both P1
spans are already fingerprinted; this composition adds no unique P1 bytes.
`select_terrain_candidate` provides a bounded composition of the selector at
P1 `0x098A7E..0x098BC5` over eight already-decoded slots. It skips the actor's
own slot, absent descriptors and candidates whose first four parent links
contain the actor reference, then selects the first overlapping candidate and
returns the next scan index. Exhausted scans return index 8; an initial index
at or above 8 is preserved. The caller supplies the swept bounds and must
resolve and validate descriptors and parent links; raw pointer traversal,
register/stack effects and selection-list initialization are not modeled.
Three empty-slot traversals in the ordinary running trace and eight in the
left-boundary trace matched the native selector's result and next index.
Separate controlled states with overlapping candidates also matched self-slot,
first-ancestor and fourth-ancestor skips. The controlled run restores its
temporary object, actor-slot and scratch values after each skip. Run
`python tools/check_terrain_filter_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms` to reproduce it silently. Three additional
controlled cases matched eligible selection or exhaustion and the resulting
scan index, including one with a negative descriptor offset. For accepted
cases, the selected pointer is captured before the reference script clears it
to prevent the temporary object from affecting subsequent gameplay. The
overlap helper is also checked separately. An additional controlled scan
matched the rejection of a first candidate followed by selection of a second;
both object records and scratch bytes are restored before the reference run
continues. Reproduce it silently with `python tools/check_terrain_multicandidate_controlled.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms`. Its fingerprint overlaps
the separately counted sweep and overlap ranges and must not be treated as
328 additional unique bytes.
`probe_builtin_ground_surfaces_world` composes the built-in-object path of P1
`0x098544..0x098663` over zero, one or two ordered caller-supplied objects.
The caller supplies the initial position and optional parent frame, stable grid
snapshots and current object frames, flags and collision fields, and must
establish that dynamic selection is empty. It rebases position for each object,
probes current and lower cells, carries flags, and retains the earlier surface
when eligible distances are equal. Missing/unsupported cell paths, unknown
objects, non-list order, duplicate objects and the unmodeled `0x20` collision
flag path return `nullopt`. Object discovery, dynamic objects, iterator effects
and evolving memory remain external. The fingerprint overlaps the existing
ground probe and adds no unique P1 bytes. An equal-distance tie and rejection
paths have synthetic tests. One controlled silent MAME scan temporarily enabled
the secondary object with the primary object's grid and current frame. Both
objects produced the same eligible distance, the original retained the primary,
and native distance, object, cell, shape and flags matched. The checker confirms
that dynamic selection was empty, neither grid changed during the scan and
modified state was restored. This is one injected case; other geometries and
dynamic-object ground probes remain unverified. Reproduce with
`python tools/check_ground_multi_controlled.py --mame C:\path\to\mame.exe
--rompath C:\path\to\roms`.
`probe_dynamic_ground_surface` composes one already selected dynamic object
into the P1 `0x098544..0x098663` ground scan. The caller supplies the prior
best surface, object-local coordinates, flags, collision fields and stable
addressed ranges containing the descriptor pointer and data. It returns the
new best and flags; ties retain the prior object. Missing or invalid descriptor
data, trapped tile indices, unsupported shape paths and built-in object
addresses return `nullopt`. With collision flag `0x20` the first cell counts as
empty and the cell 8 pixels below decides. Selection, frame rebasing, the full
iterator and machine effects remain external. One controlled silent MAME case
selected an injected dynamic object after two built-ins. Its ground distance
tied the previous best, so the previous object remained selected, while the
dynamic descriptor set collision flag `0x08`; native outputs matched. Temporary
record, descriptor, grid and built-in changes were restored. Missing data,
unsupported inputs and tie retention have synthetic tests. Reproduce with
`python tools/check_ground_multi_controlled.py --dynamic --mame C:\path\to\mame.exe
--rompath C:\path\to\roms`. The fingerprint overlaps the existing ground scan
and adds no unique P1 bytes.
`probe_discovered_ground_surfaces` composes P1 `0x098544..0x098663` with the
separately fingerprinted built-in list and dynamic selector. The caller supplies
the P1 list, stable addressed ranges, a nonzero dynamic-record base, actor slot
and reference, the initial position and frame, and up to two built-in grid and
frame snapshots. It scans discovered built-ins in order, then resolves and
scans selected dynamic objects, recalculating the swept bounds and rebasing
coordinates on each selection. It carries the best ground result and flags,
retains earlier equal-distance results, and returns discovery order and the
exhausted dynamic index. Missing or ambiguous data, unsupported lookup/shape
paths, invalid object lists and the collision `0x20` flag path return `nullopt`.
The function does not emulate machine side effects, evolving memory, or the
full collision driver. One- and two-dynamic-object paths and missing descriptor
data have synthetic coverage. In one controlled silent MAME scan, two built-ins
were followed by one injected dynamic object. Captured records, frames and
descriptor data produced the same discovered object order, final ground
surface, flags and exhausted selector index in native code. The dynamic object
tied the earlier best and changed a collision flag. The exercise restores its
temporary changes. Reproduce with `python tools/check_ground_multi_controlled.py
--dynamic --mame C:\path\to\mame.exe --rompath C:\path\to\roms`. This is
one injected case, not evidence for multiple selected dynamic objects or all
gameplay paths. Its fingerprint overlaps the existing ground scan and adds no
unique P1 bytes.
`solve_dynamic_terrain_collision` composes the P1 `0x098156..0x0981F1`
collision loop with the separately fingerprinted dynamic descriptor lookup and
decode. The caller supplies an already selected dynamic object, object-local
position and movement, flags and collision fields including the initial
`0x4364` direction byte, and stable addressed ranges
for its descriptor pointer and data. Each cell read resolves those ranges;
missing or ambiguous bytes, invalid object addresses, trapped descriptor tiles,
unsupported axis-solver paths or more than 64 steps return `nullopt`. Object
selection, frame conversion, the outer driver, evolving memory and machine
side effects remain external. An open dynamic cell with a collision flag and
missing-data rejection have synthetic coverage. When no axis step runs, the
initial direction is preserved. The stationary dynamic-ground reference case
confirmed preservation of an incoming `0xff` direction byte. The fingerprint spans the
original loop and overlaps previously fingerprinted subranges; it does not
claim that all axis solver branches are implemented. One controlled silent MAME
case selected an injected dynamic object after two built-ins and moved through
an open descriptor cell. Native position, remaining deltas, accumulator,
group, shape, flags, boundary flags, marker and direction matched the original;
the descriptor set collision flag `0x08`. A second controlled case started
seven pixels into the descriptor and crossed an X cell boundary. The original
read both cells, and the same returned fields matched native code. A third
controlled case exercised a dynamic slope, including contact and subsequent
same-cell movement; its loop state matched after correcting stored-shape handling.
A synthetic test also verifies rejection when the destination cell byte is
missing. The cases restore the injected record and descriptor. They do not
establish coverage of all slopes, crossing shapes or outer-driver paths.
Reproduce with `python tools/check_dynamic_terrain_solver_controlled.py
--mame C:\path\to\mame.exe --rompath C:\path\to\roms` (add `--cross-cell`
for the boundary case or `--slope` for the slope case).
`probe_terrain_ground_snap` (`P1 0x098544..0x098663`, `terrain_ground_snap_probe`)
and `commit_terrain_ground_snap` (`P1 0x09845C..0x098543`,
`terrain_ground_snap_commit`) reconstruct the post-loop ground-snap probe,
surface orientation lookup, and `apply_player_collision_status` handoff: when
`field_435b != 0` and `(flags & 0x0041) == 0`, `probe_terrain_ground_snap`
evaluates the vertical surface distance at `(x, y)` and optionally one cell
below (`y - 0x00080000`), snapping downward when a surface within `0..7`
whole pixels (`(distance >> 16) + 8 > 0` for the cell below) is retained by
`filter_terrain_shape` with `dy = -0x00080000`. Across all four 100-frame
captures (`400` frames total), `commit_terrain_ground_snap` matched **100 of 100**
frames in each capture (including the 3 active ground-snap frames in
`stage_motion`, `stage_jump`, and `stage_jump_sweep`, and all post-snap
positions entering the next frame).
`python tools/check_stage_jump.py --mame C:\path\to\mame.exe --rompath
C:\path\to\roms` captures a separate silent jumping scenario and checks terrain
decoding, shape calculations, supported solver cases and ROM-backed uploads.
Add `--left` to hold left instead; that boundary scenario exercises the
leftward vertical slope-contact path (`0x04..0x14`) and shaped horizontal
same-cell advances without triggering terrain uploads or horizontal surface
stops.
Add `--sweep` to change directions during a jump; it checks neutral, left,
right and simultaneous left/right filtered inputs.
Its `--reuse-capture` mode checks only an existing ignored capture and does not
establish its provenance.
The jump state at P1 `0x093FEE..0x093FFD` eases object field `0x34`
toward a fixed target, while `0x094002..0x094035` eases field `0x30` toward
a target selected by the filtered directional input. Native helpers matched
53 writes to each field in the rightward jump capture, plus 52 writes to each
in the leftward capture. A separate direction sweep also compares neutral and
simultaneous left/right inputs. These are raw state updates, not a complete jump state machine or
proof that the fields alone represent final player position.
The preceding P1 `0x093FDC..0x093FE9` writes the starting field `0x34` and
the jump-state continuation. `make_player_jump_setup` matched both fields in
two observed entries; preceding animation and input choices are separate.
P1 `0x09403A..0x094043` sets field `0x76` from a signed comparison against the
high word of field `0x34`. The native flag calculation matched 52 observed
writes in the direction sweep, including both flag values.
P1 `0x092BFA..0x092C0F` conditionally preserves the collision routine's
field `0x34` result or restores/clears the pre-collision value. The bounded
native handoff matched 52 captured calls, including positive and negative saved
values. The collision-flag branch that clears the field has synthetic coverage
only; the collision routine invoked before the handoff remains separate.
The native `begin_player_jump_motion` and `finish_player_jump_motion` compose
these updates around an explicitly supplied collision result. The direction
sweep matched 52 complete observed handoffs, including the eased fields and
phase flag. The test supplies the collision output from the reference trace;
it does not verify a complete native collision or jump state machine.

`drive_grounded_single_object` composes that bounded single-object scan and
preparation with the single-object collision driver at P1
`0x0982E2..0x098543`; the P1 preparation fingerprint includes the call at
`0x099FAC..0x099FAF`, and the scan, driver and P2 projection have separate
fingerprints. The caller supplies the scan position in object-local space,
the driver's parent-frame input, references and bounds, the same stable grid
and ROM tables, and must establish that exactly this built-in object is
selected throughout both operations with no dynamic object. Prepared movement
and fields `0x435A`/`0x435B` feed the driver. The original terrain solver reads
prepared `0x4356` in the marker paths at P1 `0x097D36`, `0x097DB4`,
`0x097E52` and `0x097F16`. The native path supports a limited open-cell
marker transition as described below, and rejects other marker-dependent
cases it cannot represent. It can also proceed with nonzero masks if no marker
is encountered.
Unsupported scan or solver paths also return `nullopt`. Object discovery, player status updates, the
post-collision adjustment, and register/condition-code side effects remain
external; this is not a complete player frame driver.
The remaining marker-dependent mask behavior is guarded conservatively.
The silent captured reference matched 97 natural single-object paths through
collision, including 29 with a nonzero mask and no encountered marker. The
bounded initial-marker and crossing cases are documented below.

`transition_terrain_marker` translates the horizontal lookup block at P1
`0x097D10..0x097D51`. It takes the decoded D7 cell, byte `0x4368`, longword
`0x4356` and word `0x4366`, returning the updated cell, marker and flags.
Shape `0x38` sets marker 1 and clears the cell's low word. Otherwise marker 1
becomes 2; for a nonzero mask the low shape word is divided by four, used as
the 68000 register bit index modulo 32, and multiplied by four again. A set
bit clears the low shape word and sets flag `0x20`. The cell's high word is
preserved. The original D4 and condition codes are outside this contract.
The transition is also used in the bounded open-cell collision path described
below. Its fingerprint is contained in
an already inventoried solver span and adds no unique P1 bytes. Synthetic
tests cover both marker states, set and clear bits, zero mask, bit-index
wrapping and low-word truncation. Six controlled cases matched a silent MAME
capture, including those branches and boundaries. The check temporarily
substitutes the decoded cell and shared fields at a horizontal lookup return;
it restores the cell, marker, mask and flags after capturing the transition.
These controlled inputs do not establish natural gameplay frequency. Run
`tools/check_terrain_marker_controlled.py` with the MAME and ROM paths, or
use `--reuse-capture` for the recorded run.

`transition_terrain_vertical_marker` covers P1 `0x098016..0x098031`. A
vertical lookup of shape `0x38` clears the cell's low word and sets marker 1;
any other shape leaves the cell intact and clears the marker. Both branches
preserve the cell's upper word and the supplied terrain flags. This block
does not consult the horizontal mask. Registers and condition codes are
outside the contract. Controlled silent MAME loop cases exercised both marker
and ordinary destinations; synthetic tests also check upper-word and flag
preservation.

`terrain_open_marker_collision_loop` extends the separately fingerprinted
P1 collision loop `0x098156..0x098199` with the horizontal marker block. It
supports a crossing from shape 0 when the existing horizontal step solver can
handle the transformed destination, including entering `0x38`, a later
mask-selected shape being cleared, or an unmasked shape being retained.
The marker byte, terrain flags, shape and upper cell group are carried forward.
For a loop starting in a marker cell, horizontal, vertical or mixed-axis
motion can remain in the cell or cross into a supported destination; the initial
shape is retained until a crossing. A vertical lookup uses the separate
vertical marker transition. A bounded horizontal backup lookup applies the
marker transition to the backup cell; other unhandled marker-dependent
paths remain unsupported. The
grounded single-object driver enables this
bounded path with its prepared mask; the caller still has the same object,
grid and frame preconditions. The fingerprint overlaps the existing loop
entry and adds no unique P1 bytes. Fourteen controlled silent MAME cases matched:
two enter a marker then clear or retain the destination shape; two begin in a
marker and cross into a cleared or retained shape; one begins in a marker and
stays within it; four exercise vertical movement starting in a marker, including
same-cell movement, both crossing directions and a marker destination; four
exercise mixed-axis movement from a marker; one follows a slope contact through
the horizontal backup lookup, confirmed by a dedicated reference trace. The
test temporarily substitutes player registers,
terrain cells and shared fields, then restores those fields after capture. Run
`tools/check_terrain_marker_loop_controlled.py` with the MAME and ROM paths
to reproduce the controlled comparison. This does not establish natural
gameplay frequency or coverage of other marker branches.

`adjust_grounded_collision_phase` covers P1 `0x099FB0..0x099FDB`, immediately
after the grounded collision call. Given its D7 result and the actor's words
at offsets `0x28` and `0x40`, it leaves the latter unchanged unless D7's high
word equals six. In that case it takes bits 1–2 of the first word and adds or
subtracts them from the second with 16-bit wraparound. The direction comes
from the 68000 negative flag after the low-word subtraction of `0x4000`, not
a signed less-than comparison. The helper returns only the adjusted word;
registers, condition codes, the preceding collision call and later execution
remain outside its contract. Synthetic tests include both directions,
nonmatching results and wrapping boundaries. The meaning of the `0x40` word
in the wider player state is not yet established.
The silent capture compared 100 natural calls, all on the unchanged branch.
Eight additional controlled MAME cases matched, exercising both adjustment
directions, zero adjustment, the high-word guard and 16-bit boundaries. The
controlled test temporarily changes D7 and the two player words at the
collision return and restores them before the caller returns; it does not
establish how often those states occur in gameplay. Run
`tools/check_grounded_collision_preparation.py` for the natural capture and
`tools/check_grounded_phase_controlled.py` for the controlled cases.

`step_player_animation_vm` (`player_animation_vm_dispatch` at P1 `0x002A4E..0x002AEF`) and
its opcode decoders reconstruct the complete 16-opcode player animation bytecode VM
across P1 `0x002A4E..0x002DD7`, together with `restore_player_secondary` (`P1 0x094E8C..0x094EA1`).
- **Observed VM opcode paths (`Reference-observed`):**
  - `decode_player_animation_draw_frame` (`player_animation_draw_frame`, P1 `0x002B7A..0x002C43`):
    models blink suppression (`flags_14 & 0x08` and odd `frame_parity`) and `pass_count != 0`
    skipping, transforms sprite position via `player_frame_position`, applies the `attr` 2-bit
    flip XOR (`(attr >> 2) & 0x03`) and 4-bit palette slot selection (`0..3` from
    `actor + 0x17..0x1A`, otherwise `word_12 >> 8`), and applies odd positive hit-flash
    override from `flash_palette`. Matched **512** recorded `REFERENCE_PLAYER_FRAME_POSITION`
    transforms across `stage_motion` (200), `stage_jump` (105), `stage_jump_left` (101), and
    `stage_jump_sweep` (106); palette-slot/flash/blink branches have synthetic unit coverage.
  - `decode_player_animation_jump` (`player_animation_jump_action`, P1 `0x002C44..0x002C4D`):
    unconditional 32-bit script jump (`0x08`). Matched **19** recorded jumps (`8+4+3+4`).
  - `decode_player_animation_branch_byte` (`player_animation_branch_byte_action`,
    P1 `0x002C4E..0x002C75`): conditional branch (`0x0C`) on nonzero/zero actor byte at signed
    16-bit offset. Matched **42** recorded `0x0C` branches across the jump captures (36 taken
    at `0x002C6C` and 6 fall-throughs at `0x002C74`).
  - `decode_player_animation_field_write` (`player_animation_write_long_action`
    `P1 0x002D2E..0x002D41` plus `0x18`/`0x1C`/`0x34`/`0x38`/`0x3C`): handles both unconditional
    (`0x18`, `0x1C`, `0x20`) and first-pass-gated (`0x34`, `0x38`, `0x3C`) actor field writes.
    Matched **54** recorded `0x20` long writes (and paired `field_70`/`field_72` values passed to
    `REFERENCE_PLAYER_SECONDARY`) plus **418** `0x34`/`0x38` gated writes across all four captures.
  - `step_player_animation_end_marker` (`player_animation_end_marker`, P1 `0x002B76..0x002B79`):
    handles standalone opcode `0x28`, clearing `skip_flag`, saving `pass_count`, and returning
    carry set (matched across **240** secondary VM `2800` end markers, complementing the
    `0x00 -> 0x28` primary carry path).
  - Full-frame VM execution via `step_player_animation_vm` matched **400 / 400** primary VM
    frames (`100` per capture) and **240 / 240** secondary VM frames (`100+47+45+48`) via
    `python tools/check_player_animation_vm.py`.
  - `restore_player_secondary` (`player_secondary_restore`, P1 `0x094E8C..0x094EA1`): subtracts
    mirrored secondary offsets from `field_3c..field_48`; matched all **398** recorded
    `REFERENCE_PLAYER_RESTORE` transitions (`100+100+98+100`).
- **Unobserved VM opcode handlers (`Static and synthetic`):**
  - `player_animation_switch_action` (`0x2C`, P1 `0x002CBC..0x002CE5`),
    `player_animation_callback_action` (`0x14`, P1 `0x002CE6..0x002D05`),
    `player_animation_write_byte_unconditional` (`0x18`, P1 `0x002D06..0x002D19`),
    `player_animation_write_word_unconditional` (`0x1C`, P1 `0x002D1A..0x002D2D`),
    `player_animation_decrement_byte_action` (`0x24`, P1 `0x002D42..0x002D53`),
    `player_animation_sound_action` (`0x30`, P1 `0x002D54..0x002D6F`), and
    `player_animation_write_long_gated_action` (`0x3C`, P1 `0x002DB4..0x002DD7`).
  - Opcode `0x14` call-outs run natively only for whitelisted callbacks whose whole effect is
    known. So far that is `0x042886` (`bset #3, ($14,A6)`), used by the enemy death scripts
    `0x043456`, `0x0434D0` and `0x0436BE`.
    - After the call the script continues at `+length`, and the new pointer is committed to
      `+0x20` (`move.l A1, (A0)`).
    - The loop at `0x002A80` reloads D6/D7 from the script and restores A0/A1, so a callback
      matters only through what it writes to RAM.
    - Every other callback still returns `std::nullopt`.
  - **Unknowns / Contract Limits:** `step_player_animation_vm` returns `std::nullopt` if a script
    invokes any other external `0x14` 68000 callback (`decode_player_animation_callback` exposes the
    callback address and payload offset separately), enforces a bounded step limit (`max_steps`),
    and leaves `0x0007A87E` sprite submission and `0x00002624` sound-queue dispatch to the caller.

The outer player frame loop, secondary animation selectors, upper-body posture dispatcher, and
outer post-frame prelude extend the movement/animation loop up through `P1 0x094A99` and `0x0951F1`:
- **Animation selectors (`P1 0x092A94..0x092B1B`):**
  - `select_and_init_player_secondary_animation` (`player_secondary_animation_select_init`,
    `0x092A94..0x092AC7`, `Reference-observed`): group-fallback table lookup initializing the
    secondary track at speed `0x0100`; verified against Mission 1 running (`0x091954 -> 0x002ECE9A`)
    and running-jump (`0x091D14 -> 0x002ED546`) secondary selections.
  - `player_animation_table_has_entry` (`0x092AC8..0x092AE7`, `Static and synthetic`) and
    `select_and_init_player_direct_animation` (`player_primary_animation_direct_init`
    `0x092AE8..0x092AFF`, `player_secondary_animation_direct_init` `0x092B00..0x092B1B`,
    `Static and synthetic`): direct zero-check and character-only table initializers.
- **Landing & idle entries (`P1 0x09387E..0x0938AD` & `0x09390A..0x093965`):**
  - `enter_player_landing` (`player_landing_entry`, `0x09387E..0x0938AD`, `Reference-observed`):
    sets `field_78 = 0xFF`, flags heavy-character dust (`0x00096464` when `character_state == 2`),
    and hands off to `enter_player_landing_recovery`; verified across all 6 landing events
    (`0x000938E2`), while `character_state == 2` dust spawning has synthetic coverage.
  - `enter_player_idle` (`player_idle_entry`, `0x09390A..0x093965`, `Static and synthetic`):
    models the idle prelude (`flags_98 |= 0x20`, `field_64 = field_1e = 0x8834`, heavy special
    branch `0x00093848` when `character_state == 2 && field_84 >= 0x20`) and direct `0x09393C`
    idle table (`0x091754`) setup.
- **Composed running, turn, and jump frame handlers (`P1 0x093FEA..0x09405D`, `0x094100..0x09413F`,
  `0x0941E0..0x09428F`):**
  - `step_player_running_frame` (`player_running_frame_step`, `0x0941E0..0x09428F`,
    `Reference-observed`): composes `dispatch_player_running_branch`, `step_player_animation_vm` on
    continue (`0x00094280`), and post-frame handoff `0x00094A30` (caller runs grounded collision in
    between). Matched **247 / 247** running frames across all four captures.
  - `step_player_turn_frame` (`player_turn_frame_step`, `0x094100..0x09413F`, `Reference-observed`):
    composes `dispatch_player_turn_branch`, `step_player_animation_vm`, and
    `player_turn_completion_transition` (`0x094132..0x09413B`, promoted to `Reference-observed`).
    Matched both live turn frames in `stage_jump_left` (frame `0ce5` holding at `0x00094100`,
    frame `0ce7` completing on `0x28` carry into `0x000941B4`).
  - `complete_player_jump_frame` (`player_jump_frame_complete`, `0x093FEA..0x09405D`,
    `Reference-observed`): composes both input filters, vertical/horizontal easing,
    `finish_player_jump_motion` (`field_76` apex flag), `step_player_animation_vm`, landing
    transition (`0x09404A` -> `0x0009387E` on grounded bit 6), and `0x00094A30` handoff. Matched
    all **157 / 157** captured jump frames across the three jump captures.
- **Outer post-frame prelude, secondary track stepper, and upper posture dispatch (`P1 0x094A30..0x094A99`,
  `0x094E4C..0x094F85`, `0x0951E0..0x0951F1`, plus data range `0x090E44..0x090E53`):**
  - `step_player_outer_post_frame_prelude` (`player_outer_post_frame_prelude`, `0x094A30..0x094A99`,
    `Reference-observed`): computes surface-8 callback flag (`0x00053606`), jump flag `field_77`,
    `upper_handler`, `field_9d`, and `field_9b`; matched **400 / 400** frames across all 4 captures.
  - `tick_player_post_frame_counter` (`player_post_frame_counter`, `0x094B02..0x094B29`): given the
    selected per-player counter word and actor bytes `0x91` and `0x92`, leaves a zero counter
    untouched; otherwise decrements it and clears `0x92` only if it reaches zero while `0x91` is
    `2`. It reports which writes occur. The caller selects the counter and performs the returned
    writes; addressing, condition codes and subsequent post-frame logic are outside its contract.
    Six controlled silent MAME cases matched the returned word, byte and write indicators across
    zero, decrement, expiry and non-matching actor state. The case harness temporarily substitutes
    the counter and actor bytes, then restores them. Run `tools/check_post_frame_counter_controlled.py`
    with the MAME and ROM paths to reproduce the comparison.
  - `update_player_post_frame_activation` (`player_post_frame_activation`, `0x094ACA..0x094B01`):
    given actor flags `0x14` and the already selected per-player byte and word, sets both to all
    ones if bit 7 is set or the word is zero, and otherwise preserves them. It reports the writes
    even when the values were already all ones. Selecting and addressing the per-player storage,
    CPU registers and condition codes, and subsequent logic remain external. Six controlled silent
    MAME cases matched the returned byte, word and write indicators for the forced, zero-word and
    unchanged paths. Run `tools/check_post_frame_counter_controlled.py --activation` with the MAME
    and ROM paths to reproduce the comparison.
  - `step_player_post_frame_checks` (`player_post_frame_checks`, `0x094ACA..0x094B29`): composes
    activation and countdown using caller-selected, disjoint storage. Six controlled silent MAME
    cases matched both checks in the same frame, including their write indicators. The fingerprint
    overlaps the two component spans; selection of storage and the surrounding player-frame
    dispatch remain external. Run `tools/check_post_frame_counter_controlled.py --combined` with
    the MAME and ROM paths to reproduce the comparison.
  - `decide_player_post_spawn` (`player_post_spawn_decision`, `0x094B2A..0x094B51`): given actor
    bytes `0x91` and `0x92` and the selected activation byte, clears `0x92` and reports a spawn
    request only when `0x91 == 1`, activation is `0xFF` and `0x92 != 0`. The returned request is
    a handoff: object allocation, initialization, sound and the remaining post-frame logic are
    outside the helper. The selected activation byte and stable actor state are caller inputs.
    Six controlled silent MAME cases matched the triggering and non-triggering branches and the
    `0x92` write. The request is inferred from the original's unconditional fallthrough into the
    spawn sequence, modeled separately below; the decision helper does not execute it. Run
    `tools/check_post_frame_counter_controlled.py --spawn` with the MAME and ROM paths to reproduce
    the comparison.
  - `plan_player_post_spawn` (`player_post_spawn_plan`, `0x094B52..0x094B7D`): describes the
    original allocation handoff to `0x002344` with handler `0x0964BE`, pool `0x1013EC` and low
    `D0` word `0x002C`; the actor's `0x6C` word is then written to the returned child's `0x6C`,
    followed by calls to `0x002F9C` and `0x002FFA` with `D0=0`, `D1=0x10` for the latter.
    The plan does not allocate an object, assume the upper word of allocation `D0`, execute the
    callbacks or model their side effects. The caller must invoke these external operations in order
    and supply the actual child returned by the allocator. One controlled silent MAME case matched
    the allocator arguments, the child `0x6C` write and both callback handoffs. The called addresses
    are identified by the fingerprinted call sites; the allocator and callbacks are not themselves
    reimplemented by this plan. Unit tests also cover a nonzero forwarded actor word. Run
    `tools/check_post_frame_counter_controlled.py --spawn` with the MAME and ROM paths to reproduce
    the comparison.
  - `plan_object_allocation` (`object_allocation_plan`, `0x0022E4..0x002343`): given stable allocator,
    parent and free-list snapshots, models the unsigned capacity test and either returns the original
    sentinel result or an ordered plan of ten byte/word/long writes for a non-null free-list head.
    It returns the relevant `D0`, `D7`, `A0`, `A1`, `A5` and carry outputs without applying writes.
    The successful path requires normalized, even parent, free-head and next-object records in work
    RAM (`0x100000..0x10FFFF`) with disjoint record storage (the parent may be its own next object), no overlap with allocator
    globals, and stable pointer and field snapshots. Unsupported layouts return `nullopt`; the
    original null-head behavior, unrelated condition codes, stack traffic, the caller wrapper at
    `0x002344` and execution of the returned write plan remain outside this contract. One controlled
    silent MAME spawn matched the successful allocator's registers and all ten planned writes.
    Unit tests cover capacity rejection, priority wrap and alias rejection; capacity rejection has
    not yet been observed in MAME. Run `tools/check_post_frame_counter_controlled.py --spawn` with
    the MAME and ROM paths to reproduce the successful-path comparison.
  - `allocate_object_in_work_ram` (`object_allocation_work_ram`, the same overlapping P1 span)
    reads the available count, free-list head, parent link, priority and byte `0x66` from a
    `CartridgeRam` snapshot, validates the bounded plan and every destination, then applies the
    original ordered writes. Unsupported successful-path layouts return `nullopt` without changing
    RAM; the capacity-rejection path returns its sentinel without writes. One controlled MAME
    allocation matched registers and resulting memory when its captured input fields were placed
    into work RAM. Unit tests cover capacity rejection and no-write alias rejection. Stack traffic,
    unrelated condition codes, the `0x002344` caller wrapper and later object initialization remain
    external.
  - `allocate_player_post_spawn` (`player_post_spawn_allocation`, `0x094B52..0x094B6D` plus the
    separately fingerprinted allocator span) composes the bounded work-RAM allocation with the
    original child `0x6C` word write. It stages changes and commits only after both steps are
    supported, then returns the allocation result and the remaining callback plan. The reported
    allocator carry is the result before the child write, not the final CPU condition codes. One
    controlled MAME spawn matched the allocator memory and child write; the capacity-rejection
    sentinel write and failure atomicity have synthetic coverage only. The `0x002F9C` and
    `0x002FFA` calls and their side effects remain external. Run
    `tools/check_post_frame_counter_controlled.py --spawn` with the MAME and ROM paths to replay
    the controlled comparison.
  - `initialize_spawn_child_flags` (`spawn_child_flags`, `0x002F9C..0x002FA9`, reference-observed): models
    the first post-spawn callback's byte load, mask and store. Given the incoming `D0` and the
    parent's byte at `A6+0x13`, it returns the resulting `D0`, the byte to store at `A0+0x13`, and
    the final zero flag. The upper 24 bits of `D0` are preserved; the stored byte is the parent's
    low two bits. The caller must supply a valid parent byte and perform the child write. The final
    negative, overflow and carry flags are cleared by the byte store, and X is unchanged, but those
    flags are not returned. All 256 parent byte values have synthetic unit coverage. One controlled
    silent MAME spawn matched the `D0` output and child byte write; the zero flag and other inputs
    have not been observed. Reproduce with `tools/check_post_frame_counter_controlled.py --spawn`.
    The second callback remains external.
  - `initialize_player_post_spawn` (`player_post_spawn_initialized`, `0x094B52..0x094B73` plus the
    separately fingerprinted allocator and first callback) composes the bounded allocation, child
    `0x6C` word copy and child `0x13` flag write in original order. It reads the actor flag after
    allocation, preserving the original ordering if storage aliases, and commits the staged RAM only
    on supported inputs. It returns the allocation and first callback results; the second callback,
    its register setup and any later side effects remain external. The allocator result's carry is
    from before the child writes. One controlled MAME spawn matched captured allocator outputs, the
    child word and first callback's `D0` and byte write when the captured input fields were placed in
    RAM; this is not a full RAM snapshot comparison. Sentinel behavior and failure atomicity have
    synthetic tests only. Reproduce using `tools/check_post_frame_counter_controlled.py --spawn`.
  - `initialize_child_motion` (`spawn_child_motion`, `0x002FFA..0x003045`, plus the separately
    fingerprinted `refresh_motion`): takes the incoming `D0` and `D1`, actor current/previous
    coordinates, global reference current/previous coordinates and carry, the child's prior motion
    fields and frame stamp. It uses each input register's low word as a 16.16 displacement, computes
    local positions and velocities with 32-bit wrapping, selects parent `0x10E76A`, and applies the
    existing motion refresh. The caller must supply stable snapshots for disjoint actor, child and
    reference storage and an `A5` base of `0x108000`; it must write the returned fields and parent
    pointer. CPU registers, condition codes, stack traffic and callback integration are outside the
    contract. One controlled silent MAME spawn matched the child motion fields and parent pointer;
    synthetic tests cover wraparound and both zero and changed child stamps. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn`.
  - `initialize_child_motion_in_work_ram` (`spawn_child_motion_work_ram`, the same overlapping P1
    span) reads the bounded snapshots from work RAM and applies the resulting motion fields and
    parent pointer. Actor coordinate fields, child motion storage, reference fields and frame-clock
    byte must be valid, even-addressed where appropriate, and disjoint as checked by the function.
    Unsupported layouts leave RAM untouched. It writes final values rather than reproducing individual
    bus writes; CPU registers, condition codes and stack activity remain external. One controlled
    MAME spawn matched the captured output fields when captured inputs were placed into RAM; this is
    not a full RAM snapshot comparison. Alias and bounds rejection have synthetic coverage.
  - `complete_player_post_spawn` (`player_post_spawn_completed`, `0x094B52..0x094B7D` plus the
    separately fingerprinted allocator, both callbacks and motion refresh) stages the bounded
    allocation, child-word and flag writes, and child motion initialization in order. It commits
    only when all steps are supported; a staging-memory failure or an unsupported later motion layout
    leaves the caller's RAM unchanged. The original allocator's capacity rejection still follows its
    sentinel path. Its intermediate allocator and first-callback registers are
    reported, not the final CPU register or condition-code state. One controlled silent MAME spawn
    matched the captured allocation, child and motion fields using the recorded input fields;
    sentinel behavior, nonzero flag cases and failure atomicity are synthetic. This bounded helper
    does not yet connect the full post-frame player loop to a playable game.
  - `select_player_post_transition` (`player_post_transition_selection`, `0x094B7E..0x094BB9`,
    reference-observed) models the post-spawn gate and the first four rows of the P1 `0x094A20..0x094A2F`
    transition table. It takes a caller-supplied table, the actor's `0x98` flags and bytes `0x91`
    and `0x92`; bit 7 or an event of 4 or greater skips the table, otherwise the event is cleared to
    `0xFF` and a nonnegative selected entry is written to `0x91`. It reports the previous state,
    selected byte and intended writes; the caller must supply the audited ROM bytes and execute the
    subsequent transition handlers. State values above 3 on a table lookup return `nullopt`: the
    original can index beyond this bounded table. Registers, condition codes and side effects after
    `0x094BB9` are outside the contract. Six controlled silent MAME cases matched the resulting
    actor bytes for state/event pairs `(0,0)`, `(0,1)`, `(0,2)`, `(1,0)`, `(0,3)` and `(0,0xFF)`;
    the last skips the table. The other entries, bit-7 gate and unsupported-index handling have
    synthetic coverage only. The capture compares resulting bytes, not individual write events.
    Reproduce with `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `handle_player_post_transition_two` (`player_post_transition_two`, `0x094C40..0x094C65`,
    reference-observed) models the state-2 branch after a successful table selection. Given the selected state,
    actor `0x98` and `0x13` flags and current handler, it reports whether this branch was selected
    and whether the handler changes to `0x093736`. Other states fall through to separate code;
    registers, condition codes and subsequent post-frame logic are outside the contract. Tests cover
    all combinations of relevant flag bits and selected states 0..3. One controlled MAME case with
    `0x98=0` and bit 6 of `0x13` set matched the handler change from `0x0941E0` to `0x093736`;
    other inputs have synthetic coverage. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `handle_player_post_transition_one` (`player_post_transition_one`, `0x094BBA..0x094BFF`,
    reference-observed) models the state-1 branch: it sets actor byte `0x97` to 6 and either selects upper
    handler `0x09502A`, or, when the upper handler is `0x094EF0` and actor flag `0x13:6` is set,
    calls external helper `0x092B1C` and conditionally selects actor handler `0x093C44` from bit 1
    of its return. The caller must execute that helper when requested and supply its return byte;
    missing required results return `nullopt`. Its other side effects, registers, condition codes
    and actual memory writes remain external. Synthetic tests cover both helper-free paths,
    the helper branch, missing data and non-state-1 fallthrough. One controlled silent MAME case
    matched the helper-free upper-handler and timer outputs. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `plan_player_post_transition_three` (`player_post_transition_three_plan`, `0x094C00..0x094C3F`,
    reference-observed) plans the state-3 branch for slot words 0 and 1 with `A5=0x108000`: the selected
    byte marker becomes `0xFF`, the selected word marker becomes `0xFFFF`, actor byte `0x58` is
    cleared, flag `0x14:7` clears and `0x14:6` sets, timer `0x82` becomes `0x14`, and handler
    becomes `0x09316A`. It returns addresses and values without writing memory; other slot words
    return `nullopt` on this branch. Other selected states fall through. The caller must ensure
    destinations are valid and disjoint; CPU registers, condition codes and later logic are outside
    the contract. One controlled silent MAME case matched the planned slot-0 marker and actor
    values; slot 1, unsupported slots and fallthrough have synthetic coverage. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `handle_player_post_transition_other` (`player_post_transition_other`, `0x094C66..0x094CBD`,
    reference-observed) models the remaining selected-state branch after states 1, 2 and 3 have been excluded.
    Previous states 2 and 3 select handlers `0x09373E` and `0x093122` respectively; otherwise it
    may select upper handler `0x094FE8`, or call `0x092B1C` and conditionally select handler
    `0x093C20`. The caller supplies the accepted nonnegative table value, previous state, flags and
    current handlers, and executes the external helper when requested. A required missing helper
    result returns `nullopt`; memory writes, helper side effects, registers and condition codes are
    outside the contract. One controlled silent MAME case matched the helper-free upper-handler
    path; previous-state branches, the helper path and excluded states have synthetic coverage.
  - `plan_player_post_transition_dispatch` (`player_post_transition_dispatch`, the overlapping
    selector span `0x094B7E..0x094BB9` plus the separately fingerprinted state branches) composes
    the bounded selection and state 1, 2, 3, or other branch into one plan. A required absent helper
    result, an unsupported table row or an unsupported state-3 slot returns `nullopt`. It does
    not execute helper calls, apply writes, account for aliased storage or model CPU registers and
    condition codes. Four controlled silent MAME cases matched the selected fields and the branch
    outputs for states 1, 2, 3 and the remaining path; other inputs have synthetic coverage.
    Reproduce with `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `dispatch_player_post_transition_in_work_ram` (`player_post_transition_work_ram`, the overlapping
    selector span plus the separately fingerprinted state branches, reference-observed) reads a bounded actor
    snapshot, plans the helper-free transition, and applies its actor and slot-marker writes. The actor
    must be even-aligned, wholly inside `0x100000..0x10FFFF`, and disjoint from the marker range
    `0x10C346..0x10C34F`; the caller supplies the audited ROM table and the assumed `A5` base is
    `0x108000`. Unsupported indices, slots, helper-calling branches and overlapping storage return
    `nullopt` before writes. The helper applies final field values, not individual bus cycles, and
    does not execute external helpers or model registers and condition codes. Four controlled silent
    MAME branches matched captured actor fields and the slot-0 state-3 markers when their captured
    inputs were placed in RAM; unrelated marker initial values were synthetic, and this is not a full
    RAM snapshot comparison. Unit tests cover slot-1 state 3 and no-write rejection. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `select_and_handle_player_transition_two` (`player_post_transition_two_composition`, the
    overlapping selector span `0x094B7E..0x094BB9` plus the separately fingerprinted state-2
    handler) composes the bounded table selection with the state-2 handler decision. It returns
    `nullopt` for an unsupported table index; when no state-2 action is selected, it returns no
    branch result and leaves all other transition handlers to the caller. It does not execute RAM
    writes, other state handlers, CPU register changes or subsequent logic. One controlled MAME
    case matched the selected state, cleared event and resulting state-2 handler; synthetic tests
    cover another state, negative entries, the disabled gate and an unsupported row. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-transition`.
  - `update_player_post_timer` (`player_post_timer`, `0x094D0C..0x094D5B`, reference-observed) models the
    actor's word timer at `0x82`, flags at `0x14` and `0x98`, and the selection of byte `0x17` or
    `0x18` for byte `0x12`. A zero timer clears flag `0x14:6` only; otherwise the timer decrements,
    sets that flag and writes `0x17`, with an odd remaining count of at least `0x10` selecting
    `0x18` when `0x98:2` is set. Reaching zero clears `0x98:2`. The caller supplies stable actor
    bytes and applies the reported writes. Registers, condition codes and following logic are not
    modeled. Six controlled silent MAME cases matched the resulting fields for zero, expiry, odd,
    even, threshold and disabled-selection cases. The trace compares final values, not individual
    writes. Reproduce with `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer`.
  - `update_player_post_timer_in_work_ram` (`player_post_timer_work_ram`, the same overlapping P1
    span) reads and applies that timer block to one even-aligned actor wholly inside work RAM.
    An invalid actor returns `nullopt` before writes; individual bus cycles, registers and condition
    codes remain outside the contract. Six controlled silent MAME cases matched the final timer and
    actor bytes when captured inputs were placed into RAM. This is not a full RAM snapshot or write-
    event comparison. Unit tests also cover invalid-address atomicity. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer`.
  - `update_player_post_status` (`player_post_status`, `0x094D5C..0x094D97`, reference-observed) models
    how global byte `0x10F000:7` and carry from the external slot check at `0x09F1BC` set actor
    flag `0x14:6`, then how a set flag clears byte `0x58` and flag `0x14:7`. The caller supplies
    the global byte, actor fields and the carry returned by that external helper; this operation
    neither executes the helper nor models its registers, other side effects or condition codes.
    All combinations of the three relevant boolean inputs have synthetic unit coverage. Six controlled
    silent MAME cases matched the final actor bytes with the separate slot check in the composed path.
    No audio device is initialized and this status-byte logic does not play sound.
  - `check_player_slot_status` (`player_slot_status`, `0x09F1BC..0x09F1E7`, reference-observed) selects
    `0x10E7E2` when the input slot word is zero, or `0x10E7E6` for any nonzero word, and returns
    carry set exactly when the selected longword is nonzero. The caller supplies both stable
    longword snapshots; the function reports the selected address and carry but does not perform
    memory reads or reproduce other CPU condition codes. Tests cover zero and nonzero slots and
    longwords. `resolve_player_post_status` (`player_post_status_with_slot`, the overlapping
    `0x094D5C..0x094D97` span plus the separately fingerprinted slot check) composes this result
    with the actor-status update. Six controlled silent MAME cases matched the selected address and
    final actor fields, including empty and occupied values for each of slots 0 and 1. Carry behavior
    is inferred from the controlled downstream actor effects; CPU carry was not captured directly.
    Other nonzero slot numbers and remaining condition codes have synthetic coverage only. Reproduce
    with `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer --exercise-status`.
  - `resolve_player_post_status_in_work_ram` (`player_post_status_work_ram`, the overlapping
    `0x094D5C..0x094D97` span plus the separately fingerprinted slot check, reference-observed) reads the
    global status byte, both slot longwords and the actor's slot and fields, then applies the actor
    result. The actor must be even-aligned, wholly within work RAM through byte `0x6F`, and disjoint
    from `0x10E7E2..0x10E7E9` and `0x10F000`. Unsupported layouts return `nullopt` before writes.
    It models final memory values rather than bus events, and does not emulate audio hardware or
    CPU register and condition-code effects. Six controlled silent MAME cases matched the selected
    address and actor fields when captured inputs were placed in RAM; this is not a full RAM snapshot
    or bus-write comparison. Synthetic tests cover no-write alias rejection. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer --exercise-status`.
  - `player_slot_mask_address` (`player_slot_mask_address`, `0x09F192..0x09F1A3`, reference-observed)
    returns `0x10E7D6` if the slot word's low byte is zero, otherwise `0x10E7DC`, assuming
    `A5=0x108000`. Unlike the separately reconstructed `check_player_slot_status`, this original
    helper tests a byte rather than a word; for example, slot `0x0100` selects the first address.
    The caller supplies the slot word and performs any memory reads. CPU condition codes and address
    registers other than the returned address are outside the contract. Tests cover zero, nonzero and
    nonzero-high-byte inputs. Two controlled MAME helper calls matched the slot-0 address; slot 1
    and nonzero-high-byte cases have synthetic coverage. Reproduce with
    `tools/check_transition_mask_controlled.py` and the MAME and ROM paths.
  - `evaluate_player_transition_mask` (`player_transition_mask`, `0x092B1C..0x092BD5` plus the
    separately fingerprinted slot-address helper, reference-observed) models the transition helper's bounded
    slots 0 and 1. Given stable slot bytes at offsets 0, 2, 4 and 6, the selected 32-bit mask, and
    actor flags and bytes `0x99`/`0x9A`, it applies the original two filter conditions, duplicates
    the 16-bit filter across the mask, swaps its halves, updates actor flags, masks the returned low
    byte and ORs it into `0x99`. It returns the `D0` value, selected address and final actor bytes;
    the caller applies writes and supplies the actual slot and mask data. Unsupported slots return
    `nullopt`. Other CPU registers, condition codes, stack activity and individual write cycles are
    not modeled. Two controlled silent MAME cases matched `D0`, the selected address and actor bytes
    for slot 0, including a filtered case and both orientations. Slot 1 and unsupported layouts have
    synthetic coverage. Reproduce with `tools/check_transition_mask_controlled.py` and the MAME and
    ROM paths.
  - `dispatch_player_post_transition_with_mask_in_work_ram` (`player_post_transition_mask_work_ram`,
    the overlapping selector span plus the separately fingerprinted branch and mask-helper spans)
    stages the bounded transition and applies the mask helper for its calling paths; helper-free
    paths delegate to the bounded work-RAM dispatcher. The actor must be even-aligned and wholly
    inside work RAM through byte `0x9A`, disjoint from `0x10C340..0x10C34F` and
    `0x10E7D6..0x10E7DF`, with the audited table and `A5=0x108000`. Helper-calling paths require
    slot 0 or 1. Unsupported layouts, missing bounds or staging allocation failure leave RAM
    unchanged. It reports the planned dispatch and mask result, but not full CPU register, condition
    code, stack or bus-write behavior. Two controlled silent MAME helper-calling transitions matched
    captured mask, actor and handler fields when captured inputs were placed in RAM; an unrelated
    timer value in one case was synthetic. This is not a full RAM snapshot comparison. Reproduce
    with `tools/check_transition_mask_controlled.py` and the MAME and ROM paths.
  - `apply_player_post_external_result` (`player_post_external_result`, `0x094D98..0x094DE5`,
    reference-observed) accepts the low byte returned by the external `0x078186` call, actor state `0x91`,
    flags `0x14`, bytes `0x58` and `0x92`, and the current handler. It reports the final fields
    and whether each was written. A return byte of `0x10` either sets the actor fields or selects
    handler `0x094298` according to state `0x91`; other return bytes select that handler only if
    flag `0x14:7` was already set. The helper does not execute the external call, reproduce CPU
    registers and condition codes, or apply writes. Six controlled silent MAME cases matched actor
    fields and handler across the `0x10`, flag-set and no-op paths. The controlled values were
    applied when the original helper read actor byte `0x58` for its return, and temporary fields were
    restored afterward. Other inputs have synthetic coverage. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer --exercise-external`.
  - `apply_player_post_bounds` (`player_post_bounds`, `0x094DE6..0x094E17`, reference-observed) compares the
    actor's `0x40` word with the global boundary word as signed 16-bit values. Below the boundary,
    it sets actor flag `0x14:7` and selects handler `0x09462E`; nonzero actor byte `0x9D` then
    overrides the handler with `0x094298` and sets byte `0x58` to 6. It reports final values and
    whether fields were written; the caller supplies stable inputs and applies them in order.
    Registers, condition codes and subsequent logic are external. Tests cover signed boundaries,
    equality and override precedence. Six controlled silent MAME cases matched actor flags, byte
    `0x58` and handler, including signed extremes, equality, and override precedence. Reproduce with
    `tools/check_post_frame_counter_controlled.py --spawn --exercise-timer --exercise-bounds`.
  - `finish_player_post_frame_tail` (`player_post_frame_tail`, `0x094E18..0x094E4B`, reference-observed)
    models the final actor flag and byte writes, taking the low byte returned by external call
    `0x077F98` as an input. It clears actor flag `0x98:0`, sets it again if the returned byte is
    4 or 5, and sets byte `0x9A` to `0xFF`. The caller executes the external call and applies the
    returned bytes; its other side effects, CPU registers and flags, and the distinction between
    the two writes to flag `0x98` are not modeled. Six silent MAME observations matched the same
    case with initial flag byte and external result both zero; all 256 return-byte values have
    synthetic unit coverage. Reproduce with `tools/check_post_frame_counter_controlled.py --spawn
    --exercise-timer --exercise-bounds`.
  - `step_player_secondary_track` (`player_secondary_track_step`, `0x094E4C..0x094EA1`) and
    `tick_player_upper_reset` (`player_upper_reset_tick`, `0x0951E0..0x0951F1`, both
    `Reference-observed`): compose `offset_player_secondary`, `step_player_animation_vm`,
    `restore_player_secondary`, and `carry ? 0xFF : field_8f`; matched **240** running secondary
    frames and **54** jump secondary track ticks (18 per jump capture across the 6 observed scripts, `002ed546..002ed578`).
  - `dispatch_player_upper_posture` (`player_upper_posture_dispatch`, `0x094EA2..0x094F85`, with
    `player_upper_posture_masks` at `0x090E44..0x090E53`, both `Reference-observed`): tests posture
    compatibility via `BTST` and selects secondary tracks for idle/running/standing-jump/running-jump
    and vertical aim; verified against live running/jump posture switches via
    `python tools/check_player_outer_loop.py`.
- **Contiguous post-frame gap closures (`P1 0x094A98..0x094AC9`, `0x094CBE..0x094D0B`, `0x085FFC..0x086041`, `0x08F13E..0x08F14B`, `0x0D3D68..0x0D3DD7`, plus data tables `0x090E54..0x090E93`):**
  - `check_player_scroll_lock` (`player_scroll_lock_check`, `0x08F13E..0x08F14B`, `Static and synthetic`):
    returns true iff scroll-lock byte `0x10C31C` is nonzero; surrounding callers/traps remain external.
  - `check_player_vehicle_exit` (`player_vehicle_exit_check`, `0x0D3D68..0x0D3DD7`, `Static and synthetic`):
    selects per-player state block (`0x0010E882` / `0x0010E8A6`) and pointer slot (`0x0010C314` / `0x0010C318`)
    from `slot_6e`, updates `word_a4_0` / `byte_a4_1c` / `0x0008ED2C`, and sets `carry` iff `word_a4_0 != 0`,
    `byte_a4_1c != 0`, `word_a4_12 == global_word_10000e`, and `!check_player_scroll_lock`. Covered by
    unit tests in `stage_tests`.
  - `step_player_post_frame_external_gate` (`player_post_frame_external_gate`, `0x094A98..0x094AC9`,
    `Static and synthetic`): skips if bit 7 of `flags_14` is set; otherwise updates `flags_98` bit 7 from
    `external_carry` (from `0x0D3D68`), requests handler `0x00094804` on rising edge, and routes a falling
    edge to `0x00094898` instead of `0x00094ACA`. Covered via `playerpostgate` and `stage_tests`.
  - `plan_palette_slot_upload` (`palette_slot_upload_request`, `0x085FFC..0x086041`, `Static and synthetic`)
    and `step_player_post_frame_palette_flash` (`player_post_frame_palette_flash`, `0x094CBE..0x094D0B`,
    with tables `player_palette_normal_table` `0x090E54..0x090E73` and `player_palette_flash_table`
    `0x090E74..0x090E93`, `Static and synthetic`): decrements countdown `field_97`, selects white (`0x0390`)
    when decremented to `3` or `5`, flash table (`0x090E74`) at `1`, or normal table (`0x090E54`) otherwise,
    and plans the `0x0010921A + (slot << 4)` upload against `P1[0x0100..0x0101]` (`0x4E45`). Writing CPU RAM
    and calling `TRAP #15` when `slot >= P1[0x0100]` remain external. Covered via `playerpostpaletteflash` and `stage_tests`.
- **Contiguous upper-body idle/fidget/aim state machine (`P1 0x094F86..0x0951DF`, `0x09583C..0x0958D9`, data `0x094FD0..0x094FE7`) & P2 PRNG (`P2 0x1E0050..0x1E0085`):**
  - `next_p2_rng_word` (`p2_rng_next_word`, `P2 0x1E0050..0x1E007B`) & `next_p2_rng_bounded` (`p2_rng_bounded`,
    `P2 0x1E007C..0x1E0085`, `Static and synthetic`): 55-word XOR-lag-23 PRNG (`(cursor + 23) % 55`) and
    `(word * range) >> 16` scaling; requires `rng.cursor < 55`.
  - `enter_player_upper_alt_posture` (`player_upper_alt_posture_entry`, `0x094F86..0x094FB5`),
    `enter_player_upper_fidget` (`player_upper_fidget_entry`, `0x094FB6..0x094FCF`),
    `enter_player_upper_special_idle` (`player_upper_special_idle`, `0x094FE8..0x09500F`),
    `dispatch_player_upper_special_idle_step`, and `enter_player_upper_idle` (`player_upper_idle_entry`,
    `0x09502A..0x095109`, with `player_upper_weapon_idle_thresholds` `0x094FD0..0x094FE7`, `Static and synthetic`):
    cover upper alt-posture (`field_8f = 6`), fidget (`field_8f = 4`), special-idle (`0x091FD4 -> 0x00095010`),
    and normal idle (`0x0918D4` / `0x091A94` / `0x091C14`, weapon-idle threshold table lookup, and
    `character_state == 2 && (flags_98 & 0x10)` direct override `0x092164`).
  - `step_player_upper_idle_tick` (`player_upper_idle_tick_dispatch`, `0x09510A..0x0951DF`, `Reference-observed`):
    runs input filtering, grenade (`0x00095278`), fire (`0x000952B8`), all 6 vertical aim transitions,
    saturating `field_95` fidget timing + RNG gate (`< field_95` resets `field_95 = 0` before checking `0x091914`
    and posture mask bit 4 -> `0x00094FB6`), and hands off to `dispatch_player_upper_posture`. Verified against
    **398 / 398** live upper-body idle ticks across all 4 silent captures (`stage_motion`: 100, `stage_jump`: 100,
    `stage_jump_left`: 98, `stage_jump_sweep`: 100) via `tools/check_player_outer_loop.py`.
  - `enter_player_upper_aim_transition` (`player_upper_aim_transitions`, `0x09583C..0x0958B1`) &
    `step_player_upper_aim_tick` (`player_upper_aim_tick`, `0x0958B2..0x0958D9`, `Static and synthetic`):
    reconstruct all 6 vertical aim transition entries (`0x091A54`, `0x091B14`, `0x091B94`, `0x091BD4`,
    `0x091C54`, `0x091C94`) and aim tick execution stepping `step_player_secondary_track` and returning to
    `0x0009502A` on `0x28` carry. Weapon fire/grenade handlers (`0x095278..0x09583B`) remain open.
- **Lower-body ledge-fall & special-walk gap closures (`P1 0x09405E..0x094073`, `0x094140..0x0941B3`):**
  - `enter_player_ledge_fall` (`player_ledge_fall_pre_entry`, `0x09405E..0x094073`, `Static and synthetic`)
    sets probe velocity `0xFFF00000` ahead of external airborne collision `0x00099D74`, clears `field_34`, and
    continues into `enter_player_fall`; `enter_player_special_walk` (`player_special_walk_entry`, `0x094140..0x094151`)
    and `step_player_special_walk_frame` (`player_special_walk_frame`, `0x094152..0x0941B3`, `Static and synthetic`)
    close `0x093FB0..0x09428F` contiguously (`field_60 = +0x00030000` when `(flags_13 & 1) != 0` else `0xFFFD0000`).
- **Stand-up/idle specials (`P1 0x0937DC..0x09387D`), special melee (`P1 0x093B08..0x093BBD`), and complete crouch state machine (`P1 0x093BBE..0x093FAF`, data `0x093E72..0x093E85`):**
  - `enter_player_standup_or_idle_special` (`player_standup_and_idle_entries`, `0x0937DC..0x09387D`, `Static and synthetic`):
    covers stand-up (`0x0937DC`, omitting the `0x000F7714` write to `field_50`) and all 7 idle special entries
    (`0x0937EC`, `0x0937FC`, `0x09380C`, `0x09381C`, `0x093832`, `0x093848` which clears `field_84`, and `0x093864`)
    flowing through `0x0938D8..0x0938F9` (`reset_player_upper_state`, clear `flags_98` bit 5, zero `field_60`/`field_90`,
    set handler `0x000938FA`). Covered by `stage_tests` and `playerstandupentry`.
  - `enter_player_special_melee` (`player_special_melee_entry`, `0x093B08..0x093B41`) and
    `step_player_special_melee_frame` (`player_special_melee_frame`, `0x093B42..0x093BBD`, both `Static and synthetic`):
    flips bit 1 of `flags_98`, selects animation from `0x0911D4`/`0x091214`, sets `field_74 = 0`, checks
    `field_74 != 0` interrupts or signals `player_slot_mask_address(slot_6e) + 4` bit 0 when `field_74 == 0`,
    and steps the VM to `0x0009390A` on `0x28` carry or `0x00093B42` + `0x00094A30`. Covered by `stage_tests`.
  - The native player actor loop also executes these two already fingerprinted melee spans, including their immediate
    input branches, slot mask, animation tick, and post-frame handoff. This integration is static/synthetic, not an
    original-machine observation. A native development-start recording stopped at `0x0938FA` when slope melee was
    requested; `tools/check_native_slope_melee.py` replays the start and input capture and checks the
    melee state and continued execution. That replay establishes native regression coverage only. Other untranslated
    branches can still decline, and the development start does not validate the unfinished boot path.
  - `enter_player_crouch` (`player_crouch_entry`, `0x093BBE..0x093BDF`),
    `step_player_crouch_transition_frame` (`player_crouch_transition_frame`, `0x093BE0..0x093C1F`),
    `enter_player_crouch_idle` (`player_crouch_idle_entries`, `0x093C20..0x093C55`),
    `step_player_crouch_idle_frame` (`player_crouch_idle_frame`, `0x093C56..0x093CB5`),
    `enter_player_crouch_turn` (`player_crouch_turn_entry`, `0x093CB6..0x093CFD`),
    `step_player_crouch_turn_frame` (`player_crouch_turn_frame`, `0x093CFE..0x093D55`),
    `enter_player_crouch_walk` (`player_crouch_walk_entry`, `0x093D56..0x093D7D`), and
    `step_player_crouch_walk_frame` (`player_crouch_walk_frame`, `0x093D7E..0x093DD9`, all `Static and synthetic`):
    reconstruct crouch entry (`field_50 = 0x000F7720`, `0x090F54`), all 4 crouch-idle entries (`0x091FE4` direct,
    `0x091014`, `0x090FD4`, `0x090F94`), crouch turns (flipping `flags_13` bit 0, clearing bits `4`/`6` of
    `latched_99`/`gate_9a`, buffering `0x10`/`0x40` attacks on carry), and crouch walking (`+/-0x00012000`),
    closing `P1 0x0937DC..0x0939B1` and `P1 0x093B08..0x09428F` contiguously with zero gaps.
  - `enter_player_crouch_attack` (`player_crouch_attack_entries`, `0x093DDA..0x093EFF`, using table
    `player_crouch_weapon_anim_tables` at `0x093E72..0x093E85`) and
    `step_player_crouch_attack_frame` (`player_crouch_attack_frame`, `0x093F00..0x093FAF`, `Static and synthetic`):
    handle crouch grenade (`0x093DDA`, `field_7e = 0`) and fire/melee (`0x093DEC`, toggling `flags_98` bit 1 on
    melee `0x091154`/`0x091194`/`0x091254`/`0x091294`, `character_state == 1` table list `0x093E72..0x093E85`,
    `character_state == 2 && weapon_id == 3` direct `0x092144`, `field_7e` countdown, and `field_74 != 0`
    attack/turn chaining). Covered by `stage_tests` and `playercrouchattackentry`.
  - `read_stage_idle_mask` (`read_stage_idle_mask`, `0x08FBD0..0x08FBD9`), `classify_stage_idle_mode`
    (`classify_stage_idle_mode`, `0x08FD3E..0x08FD75`), and `step_player_idle_continuation`
    (`player_idle_continuation`, `0x0939B2..0x093B07`, all `Static and synthetic`): reconstruct the full idle-frame
    continuation after `0x093966`, calling grounded collision (`0x099EEC` caller-supplied), evaluating scroll-lock
    special E (`0x00093832` using `check_player_scroll_lock` and `read_stage_idle_mask`), surface-2 ledge probe
    special F (`0x00093864`, +/-16 px offset via external `0x09A11C`), fidget saturating timer/PRNG specials A/B
    (`0x091594`/`0x091554`), and stage idle mode specials C/D (`0x0915D4`/`0x091614` via `classify_stage_idle_mode`),
    followed unconditionally by `step_player_animation_vm` (carry -> `0x0009390A`) and handoff to `0x00094A30`.
    This closes `P1 0x0937DC..0x09428F` (2,740 bytes) contiguously with zero gaps.
  - `select_and_init_player_direct_secondary_animation` (`player_secondary_animation_direct_init`,
    `0x092B00..0x092B1B`), `check_player_grenade_special_throw` (`player_grenade_special_throw_check`,
    `0x095F88..0x095FCB`), `enter_player_upper_melee` (`player_upper_melee_entry`, `0x0951F2..0x09522D`),
    `step_player_upper_melee_tick` (`player_upper_melee_tick`, `0x09522E..0x095277`),
    `enter_player_upper_grenade` (`player_upper_grenade_entry`, `0x095278..0x0952B7`),
    `enter_player_upper_fire` (`player_upper_fire_entry`, `0x0952B8..0x095385`),
    `step_player_upper_attack_tick` (`player_upper_attack_tick`, `0x095386..0x0953ED`),
    `enter_player_upper_special_fire` (`player_upper_special_fire_entry`, `0x0953EE..0x095449`), and
    `step_player_upper_special_fire_tick` (`player_upper_special_fire_tick`, `0x09544A..0x0954E5`, all
    `Static and synthetic`): reconstruct upper-body melee toggling (`0x091994`/`0x0919D4`), melee tick grenade/fire
    interruption and slot-mask signaling, grenade entry (normal `0x091A14` vs special throw `0x0920E4` via
    `0x095F88` 1-in-8 RNG + flag/slot gate), upper fire routing (melee `0x000951F2`, weapon fire `0x0009550A`,
    special fire `0x000953EE`, or standard aim `0x091D94`/`0x091DD4`/`0x091E14`), attack tick buffering and
    carry -> `0x00094F86`, and special-fire entry/tick (`0x092114`/`0x092124`/`0x092134` with primary track
    re-init via `0x092AE8` on aim changes). Precondition: external spawn side-effects remain separate; covered by
    `stage_tests`, `playerupperfireentry`, and `playeruppergrenadeentry`.
  - `enter_player_transform` (`player_transform_entry`, `0x093736..0x093763`) and `step_player_transform_frame`
    (`player_transform_tick`, `0x093764..0x0937DB`, both `Static and synthetic`): reconstruct character transform
    entry (`0x00093736` -> `0x0920F4`) and exit (`0x0009373E` -> `0x092104`) initializing primary track via
    `0x092AE8`, resetting upper state, arming `timer_82 = 0x005A`, setting `flags_98` bit 2, easing grounded
    `field_60` (`asr #3`) or airborne `field_34`/`field_30` (`asr #5` toward `0xFFEA0000`/`0`), setting
    `field_92 = 1` on `0x28` carry when `weapon_id >= 0`, and returning to `0x0009390A` + `0x00094A30`. Closes
    `P1 0x093736..0x09428F` (2,906 bytes) contiguously with zero gaps.
  - `enter_player_upper_weapon_fire` (`player_upper_weapon_fire_dispatch`, `0x09550A..0x095575`, using table
    `player_upper_weapon_anim_tables` at `0x0954E6..0x095509`), `enter_player_upper_laser_fire`
    (`player_upper_laser_fire_entry`, `0x095576..0x0955D9`), `step_player_upper_laser_fire_tick`
    (`player_upper_laser_fire_tick`, `0x0955DA..0x09560F`), `enter_player_upper_hmg_fire`
    (`player_upper_hmg_fire_entry`, `0x095610..0x09568D`), `step_player_upper_hmg_fire_tick`
    (`player_upper_hmg_fire_tick`, `0x09568E..0x095719`), `enter_player_upper_hmg_sweep`
    (`player_upper_hmg_sweep_entry`, `0x09571A..0x09576D`), and `step_player_upper_hmg_sweep_tick`
    (`player_upper_hmg_sweep_tick`, `0x09576E..0x09583B`, all `Static and synthetic`): reconstruct weapons `0..2`
    9-pointer table dispatch (`0x0954E6..0x095509`), laser entry/tick (`0x091F54`/`0x091F64`/`0x091F74`), HMG
    entry/tick (`0x091ED4`/`0x091EE4`/`0x091EF4`), and all 4 HMG diagonal sweeps (`0x09571A..0x095744`, tables
    `0x091F04..0x091F34`) including double input filtering on carry with latched fire. Covered by `stage_tests`,
    `playertransformentry`, and `playerupperweaponfire`; closes `P1 0x094A30..0x0958D9` (3,754 bytes) contiguously
    with zero gaps. Precondition: external projectile/actor spawns triggered by P2 VM callbacks remain separate.
  - `dispatch_player_death_entry` (`player_death_entry_dispatch`, `0x094298..0x09433D`, using
    `player_death_sound_table` at `0x094290..0x094297`), `enter_player_fat_death` / `step_player_fat_death_frame`
    (`player_fat_death_entry` `0x09433E..0x09434F`, `player_fat_death_tick` `0x094350..0x094377`),
    `enter_player_collapse_death` / `step_player_collapse_death_frame` (`player_collapse_death_entry`
    `0x094378..0x0943B9`, `player_collapse_death_tick` `0x0943BA..0x0943D3`), `enter_player_burn_death` /
    `step_player_burn_death_frame` (`player_burn_death_entry` `0x0943D4..0x094465`, `player_burn_death_tick`
    `0x094466..0x0944A9`), `enter_player_vaporize_death` (`player_vaporize_death_entry`, `0x0944AA..0x0944FD`),
    `enter_player_dissolve_death` (`player_dissolve_death_entries`, `0x0944FE..0x094589`),
    `enter_player_water_death` / `step_player_water_death_frame` (`player_water_death_entry`
    `0x09458A..0x0945C3`, `player_water_death_tick` `0x0945C4..0x09462D`),
    `enter_player_pitfall_or_generic_death` / `step_player_generic_death_frame`
    (`player_pitfall_and_generic_death_entry` `0x09462E..0x094705`, `player_generic_death_tick`
    `0x094706..0x094781`), `enter_player_death_blink` / `step_player_death_blink_frame`
    (`player_death_blink_entry` `0x094782..0x09478D`, `player_death_blink_tick` `0x09478E..0x0947C5`),
    `check_player_death_offscreen` (`player_death_offscreen_check`, `0x0947C6..0x0947EF`), and
    `step_player_death_despawn_wait` (`player_death_despawn_wait`, `0x0947F0..0x094803`, all `Static and synthetic`):
    reconstruct the full player death, knockback (`+/-0x00020000`, `0x000A9000`), drowning (`0x076DBA` water probe
    float vs `0xFFF00000`), animation-speed easing, blink-out (`0x1E -> 0`), offscreen check (`x >= 0x0140` or
    `y - 0x00C0 >= 0x0200`), and despawn-wait (`0x08FBF0` -> `0x000023B0`) state machine. Precondition: external
    effect spawns (`0x08BF88`, `0x096150`), palette uploads (`0x086098`), and sound/water probes (`0x002624`,
    `0x076DBA`) are caller-supplied; covered by `stage_tests`, `playerdeathdispatch`, and `playerdeathoffscreen`.
  - `enter_player_vehicle_ride` (`player_vehicle_ride_entry`, `0x094804..0x09482D`),
    `step_player_vehicle_ride_frame` (`player_vehicle_ride_tick`, `0x09482E..0x094897`),
    `dispatch_player_vehicle_exit` (`player_vehicle_exit_dispatch`, `0x094898..0x0948F9`),
    `enter_player_vehicle_eject_arc` (`player_vehicle_eject_arc_entry`, `0x0948FA..0x094939`),
    `step_player_vehicle_eject_arc_frame` (`player_vehicle_eject_arc_tick`, `0x09493A..0x094995`),
    `finish_player_vehicle_eject_arc` (`player_vehicle_eject_arc_finish`, `0x094996..0x0949B3`),
    `enter_player_vehicle_leap_exit` (`player_vehicle_leap_exit_entry`, `0x0949B4..0x0949D1`),
    `step_player_vehicle_leap_exit_frame` (`player_vehicle_leap_exit_tick`, `0x0949D2..0x094A0B`),
    and `enter_player_vehicle_drop_exit` (`player_vehicle_drop_exit_entry`, `0x094A0C..0x094A1F`, all
    `Static and synthetic`): reconstruct the vehicle-ride state, vehicle-exit mode dispatch (`0..5` + default),
    eject-arc palette/velocity easing (`0x000C0000`/`0x00100000` easing toward `0xFFE80000` with `0xFFFC0000`
    apex or grounded bit-6 finish spawning `0x00096012` type `0x1D`), leap-exit (`0x091694`, `0x000B7000`,
    slot-mask `0x000C` -> `0x093FEA`), and drop-exit (`0x00020000` -> `0x094074`). Precondition: external
    vehicle callbacks (`0x0D3E60`, `0x0D4320`, `0x0D3EBC`, `0x0D3DD8`), slot check (`0x08F14C`), palette
    upload (`0x086042`), airborne collision (`0x099D74`), and object allocator (`0x0022E4`) are caller-supplied;
    covered by `stage_tests` and `playervehicleexit`.
  - `dispatch_player_upper_hit_sound` (`player_upper_hit_sound_dispatch`, `0x0958DA..0x09593F`),
    `compute_player_hmg_angle_jitter` (`player_hmg_angle_jitter`, `0x095940..0x095953`),
    `plan_player_hmg_shot_spawn` (`player_hmg_shot_spawn`, `0x095954..0x095A99`), and
    `plan_player_laser_shot_spawn` (`player_laser_shot_spawn`, `0x095B1A..0x095BAF`, using P1 table range
    `player_laser_muzzle_offset_tables` at `0x095A9A..0x095B19`, all `Static and synthetic`): reconstruct
    upper hit-sound dispatch (`0x10FB`/`0x10F9`/`0x1069`), 3-shot HMG cyclic angle jitter (`-2, 0, +2`),
    all 20 HMG angle-entry thunks with ammo gate (weapon `3`), facing-left angle mirror preserving upper
    byte, crouch (`+0x14`) / standing muzzle offset math, and laser shot ammo gate (even `frame_index`),
    4-table muzzle offset lookup (crouch/straight/up/down), and external spawn args (`0x00850A`/`0x0084D2`).
    Precondition: external hit probe (`0x002ED6`/`0x077F98`), ammo check (`0x0928E2`), bullet allocator
    (`0x002344`), polar vector (`0x002E0506`), projectile placement (`0x09A2C4`), and laser helpers
    (`0x00850A`/`0x0084D2`) remain external; covered by `stage_tests` and `playerlaserspawn`. Together with
    existing spans this closes `P1 0x09409E..0x095BAF` (6,930 consecutive bytes, zero gaps) alongside
    `P1 0x093736..0x094099` (2,404 bytes).
  - `dispatch_player_weapon_shot` (`player_weapon_shot_dispatch`, `0x095BB0..0x095BE7`),
    `plan_player_hmg_crouch_shot_spawn` (`player_hmg_crouch_shot_spawn`, `0x095BE8..0x095C2F`),
    `plan_player_laser_alt_shot_spawn` (`player_laser_alt_shot_spawn`, `0x095C30..0x095CB1`),
    `plan_player_handgun_shot_spawn` (`player_handgun_shot_spawn`, `0x095CF2..0x095D2F`),
    `plan_player_projectile_placement` (`player_projectile_placement`, `0x095D30..0x095DB1`, using P1 table range
    `player_weapon_muzzle_offset_table` at `0x095CB2..0x095CF1`),
    `plan_player_rocket_shot_spawn` (`player_rocket_shot_spawn`, `0x095DB2..0x095E01`),
    `plan_player_shotgun_shot_spawn` (`player_shotgun_shot_spawn`, `0x095E02..0x095E2D`),
    `plan_player_flame_shot_spawn` (`player_flame_shot_spawn`, `0x095E2E..0x095E59`),
    `plan_player_grenade_throw_spawn` (`player_grenade_throw_spawn`, `0x095E5A..0x095F87`), and
    `plan_player_special_grenade_throw_spawn` (`player_special_grenade_throw_spawn`, `0x095FCE..0x096011`, all
    `Static and synthetic`): reconstruct weapon-shot dispatch (`0x10C346 + slot`), shared projectile placement
    (`0xC0/0x00/0x40` angle + facing-left `neg.w dx` / `0x80 - angle` mirror), crouch/single HMG 3x jitter,
    alternate/crouch laser muzzle args, handgun/rocket fat-vs-normal bullet handler selection, shotgun/flame shot
    spawners, grenade/firebomb infinite-ammo gate (`0x10F001` bit 2) and count/type dispatch (`0x10C348`/`0x10C34A`),
    and special grenade/stone throw (`0x00004CDA` with child `0x6E = character_id`). Precondition: external ammo
    consumer (`0x0928E2`), bullet allocator (`0x002344`), child flag init (`0x002F9C`), laser helpers
    (`0x00850A`/`0x0084D2`), and projectile placement (`0x09A2C4`) remain external; covered by `stage_tests`,
    `playerweaponshotdispatch`, and `playerprojectileplace`. Extends contiguous zero-gap coverage across
    `P1 0x09409E..0x095FCB` (7,982 bytes) alongside `P1 0x093736..0x094099` (2,404 bytes) and
    `P1 0x095FCE..0x096011` (68 bytes).
  - `consume_player_weapon_ammo` (`player_weapon_ammo_consume`, `0x0928E2..0x09295B`),
    `release_player_weapon_shot_slot` (`player_weapon_shot_slot_release`, `0x09295C..0x09297F`),
    `plan_player_reset_all_weapons_state` (`player_reset_all_weapons_state`, `0x092980..0x0929F1`),
    `plan_player_weapon_spawn_reset` (`player_weapon_spawn_reset`, `0x0929F2..0x092A27`), and
    `plan_player_weapon_clear_to_handgun` (`player_weapon_clear_to_handgun`, `0x092A28..0x092A47`, all
    `Static and synthetic`): reconstruct weapon ammo consumption (infinite bit 3 at `0x10F001`, `0xFFFF`
    sentinel, weapon `3`/`4` bypass, active-shot cap), shot-slot decrement (`slot < 2` else trap #15),
    global + per-actor weapon reset (`10` grenades, type `1`, calls `0x09280E`/`0x0D3E1C`), and
    spawn/handgun resets (`0x10C340..0x10C353`), closing contiguous `P1 0x0928E2..0x092C11` (816 bytes).
    Precondition: work-RAM stores and `0x09280E`/`0x0D3E1C` callbacks remain caller-owned; covered by
    `stage_tests` and `playerammoconsume`.
    The per-actor reset's byte offsets use signed 16-bit slot indices; its word offset doubles the
    slot modulo 16 bits before sign extension. The clear-to-handgun word index follows the same
    wrapping rule. These edge cases are synthetic tests and do not imply
    that out-of-range destinations are valid gameplay state or have been observed in MAME.
  - `enter_player_canopy` (`player_canopy_entry`, `0x096012..0x096067`),
    `step_player_canopy_frame` (`player_canopy_tick`, `0x096068..0x0960CF`),
    `enter_player_canopy_detach` (`player_canopy_detach_entry`, `0x0960D0..0x0960F9`),
    `step_player_canopy_detach_frame` (`player_canopy_detach_tick`, `0x0960FA..0x096111`),
    `enter_player_canopy_fold` (`player_canopy_fold_entry`, `0x096112..0x096127`),
    `step_player_canopy_fold_frame` (`player_canopy_fold_tick`, `0x096128..0x09614F`),
    `plan_player_fio_glasses_spawn` (`player_fio_glasses_spawn`, `0x096150..0x09618B`),
    `enter_player_fio_glasses` (`player_fio_glasses_entry`, `0x09618C..0x0961E1`), and
    `step_player_fio_glasses_frame` (`player_fio_glasses_tick`, `0x0961E2..0x096277`, all
    `Static and synthetic`): reconstruct eject canopy initialization (`0x002F1F7A`/`0x002F2024`, palette
    `0x038D`), parent-linked tick (`field_5f` `2 -> detach`, `1 -> fold`, `+/-4` offset, stepping self and
    parent VMs + invoking parent upper handler), detach/fold ticks (`0x0023B0` destroy on carry), and Fio
    (`character_id == 3`) dropped glasses spawn/physics/drag/gravity/blink/despawn (`y < 0x100` or 30 carries).
    Precondition: parent check (`0x0022D4`), position helpers (`0x002F46`/`0x002FAA`/`0x00305A`/`0x003076`),
    palette upload (`0x086098`), airborne collision (`0x099D6A`), and child alloc/init (`0x0022E4`/`0x002FFA`/`0x002F9C`)
    remain external; covered by `stage_tests` and `playerfioglassesspawn`. Closes contiguous `P1 0x095FCE..0x096277`
    (682 bytes) right up to P1 animation data at `0x096278`.
  - `enter_player_mummy_walk` (`player_mummy_walk_entry`, `0x093330..0x093349`),
    `step_player_mummy_walk_frame` (`player_mummy_walk_frame`, `0x09334A..0x0933A9`),
    `enter_player_mummy_jump_prep` (`player_mummy_jump_prep_entry`, `0x0933AA..0x0933D1`),
    `step_player_mummy_jump_prep_frame` (`player_mummy_jump_prep_frame`, `0x0933D2..0x0933F7`),
    `enter_player_mummy_fall` (`player_mummy_fall_entries`, `0x0933F8..0x093427`),
    `step_player_mummy_airborne_frame` (`player_mummy_airborne_frame`, `0x093428..0x09348D`),
    `enter_player_mummy_landing` (`player_mummy_landing_entry`, `0x09348E..0x0934A3`),
    `step_player_mummy_landing_frame` (`player_mummy_landing_frame`, `0x0934A4..0x0934D9`),
    `enter_player_mummy_crouch` (`player_mummy_crouch_entry`, `0x0934DA..0x0934F3`),
    `step_player_mummy_crouch_trans_frame` (`player_mummy_crouch_trans_frame`, `0x0934F4..0x09352B`),
    `enter_player_mummy_crouch_idle` (`player_mummy_crouch_idle_entry`, `0x09352C..0x093545`),
    `step_player_mummy_crouch_idle_frame` (`player_mummy_crouch_idle_frame`, `0x093546..0x09358D`),
    `enter_player_mummy_crouch_walk` (`player_mummy_crouch_walk_entry`, `0x09358E..0x09359F`),
    `step_player_mummy_crouch_walk_frame` (`player_mummy_crouch_walk_frame`, `0x0935A0..0x093613`),
    `enter_player_mummy_crouch_turn` (`player_mummy_crouch_turn_entry`, `0x093614..0x093635`),
    `step_player_mummy_crouch_turn_frame` (`player_mummy_crouch_turn_frame`, `0x093636..0x093675`),
    `enter_player_mummy_crouch_attack` (`player_mummy_crouch_attack_entries`, `0x093676..0x0936BD`), and
    `step_player_mummy_crouch_attack_frame` (`player_mummy_crouch_attack_frame`, `0x0936BE..0x093735`, all
    `Static and synthetic`): reconstruct the Mummy-state lower-body walk (`0x0080` track speed override, `+/-0x18000`
    horizontal speed), jump-prep (`0x00090000` vertical launch), ledge/regular fall (`0x099D74` pre-step),
    airborne easing (`0xFFF20000` asr 5 vertical, `0xFFFC2000`/`0x0003E000` asr 3 or `0` asr 5 horizontal), landing,
    crouch entry/transition/idle/walk/turn (`field_96 == 2` walk fast-path), and crouch grenade/fire attack state
    machine (including `field_74 == 0` queuing suppression and unconditional jump check). Precondition:
    unimplemented Mummy stand/idle/turn targets (`0x093248`/`0x09327A`/`0x0932EA`), grounded collision (`0x099EEC`),
    airborne wrappers (`0x092BD6`/`0x099D74`), and outer post-frame (`0x094A30`) remain caller-dispatched; covered by
    `stage_tests`, `playermummywalkentry`, and `playermummycrouchturn`. Extends contiguous lower-body coverage to
    `P1 0x093330..0x094099` (3,434 bytes).
    With left and right pressed at once the walk never ends its frame: `0x09335E` branches to `0x0932EA`, which turns the player
    round and, while field `0x96` is 2, restarts the walk at `0x093330`, whose first tick finds the opposite direction again.
    The native code does the same, by design. A stick cannot press both, and `hal::without_opposites` keeps such input away.
  - `enter_player_parachute` (`player_parachute_entry`, `0x092F0C..0x092F69`),
    `step_player_parachute_frame` (`player_parachute_tick`, `0x092F6A..0x093033`),
    `enter_player_parachute_detach` (`player_parachute_detach_entry`, `0x093034..0x093057`),
    `step_player_parachute_detach_frame` (`player_parachute_detach_tick`, `0x093058..0x09308B`),
    `enter_player_drop_spawn` (`player_drop_spawn_entry`, `0x09308C..0x0930D9`),
    `step_player_drop_spawn_frame` (`player_drop_spawn_tick`, `0x0930DA..0x093121`),
    `plan_player_restore_normal_palette_idle` (`player_restore_normal_palette_idle`, `0x093122..0x093169`),
    `enter_player_mummy_transform` (`player_mummy_transform_entry`, `0x09316A..0x0931B9`),
    `step_player_mummy_transform_frame` (`player_mummy_transform_tick`, `0x0931BA..0x093247`),
    `enter_player_mummy_standup` (`player_mummy_standup_entry`, `0x093248..0x093261`),
    `step_player_mummy_standup_frame` (`player_mummy_standup_frame`, `0x093262..0x093279`),
    `enter_player_mummy_idle` (`player_mummy_idle_entry`, `0x09327A..0x0932A1`),
    `step_player_mummy_idle_frame` (`player_mummy_idle_frame`, `0x0932A2..0x0932E9`),
    `enter_player_mummy_walk_turn` (`player_mummy_walk_turn_entry`, `0x0932EA..0x093317`), and
    `step_player_mummy_walk_turn_frame` (`player_mummy_walk_turn_frame`, `0x093318..0x09332F`, all
    `Static and synthetic`): reconstruct parachute descent/detach/landing (including P2 PRNG upper-word preservation
    in horizontal wind easing and unsigned `y < 0x01C0` fire-detach guard), drop-spawn entry and `0x8834` invuln
    completion, normal palette restoration (`0x090E54` -> `0x086042`/`0x085FFC`), Mummy transformation palette swap
    (`0x090E8C`/`0x090E7C`) with wrap-effect spawn (`0x0963C0`), and Mummy stand-up/idle/walk-turn bridge routines
    (`0x092004`/`0x092044`/`0x092054`/`0x0920D4`). Precondition: external spawn allocators (`0x0022E4`), render
    enable (`0x0D3DD8`), palette uploads (`0x086042`/`0x085FFC`), airborne collision (`0x099D74`/`0x092BD6`), and
    grounded collision (`0x099EEC`) remain caller-dispatched; covered by `stage_tests`, `playerparachuteentry`, and
    `playermummytransformentry`. Extends contiguous coverage to `P1 0x092F0C..0x094099` (4,494 bytes).

  - `initialize_player_entry_prelude` (`player_initial_entry_prelude`, `0x092C12..0x092C33`,
    reference-observed) models the stores before the first startup helper call: set actor flag `0x14:7`,
    write `0x8834` to words `0x64` and `0x1E`, write pointer `0x000F7714` to `0x50`, load the
    slot word into the low word of `D0` while preserving its upper word, then set actor byte
    `0x5B` bit `(slot & 7)`. The caller supplies the initial register and fields and applies the
    writes; subsequent calls, CPU condition codes and bus cycles are external. Unit tests cover
    bit-number wrapping and preserved `D0` upper bits. Two passive silent MAME observations matched
    the register and actor fields for slot 0, including a nonzero `D0` upper word; other slots have
    synthetic coverage. Reproduce with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `initialize_player_entry_prelude_in_work_ram` (`player_initial_entry_prelude_work_ram`, the same
    overlapping span, reference-observed) reads the slot and actor bytes and applies the prelude to an even-
    aligned actor wholly within work RAM through byte `0x6F`. Invalid addresses return `nullopt`
    before writes. It returns the resulting `D0` and field values, not CPU flags or bus events;
    later helper calls remain external. Two passive silent MAME slot-0 observations matched the
    register and resulting actor fields when their captured inputs were placed in RAM; this is not
    a full RAM snapshot comparison. Synthetic tests cover bit wrapping and invalid-address atomicity.
    Reproduce with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_per_actor_weapon_reset` (`player_per_actor_weapon_reset`, `0x0929B2..0x0929F1`,
    reference-observed) exposes the per-actor reset directly, as called immediately after the startup
    prelude. It plans actor fields `0x91..0x93` and `0x98`, the grenade count/type bytes and the
    extra word, then reports the `0x09280E` call and `0x0D3E1C` tail call. Its slot byte indices
    are signed 16-bit values; the extra-word index doubles modulo 16 bits before sign extension.
    It performs no writes or calls, does not perform the preceding global reset, and does not model
    CPU registers or flags. The caller must validate destinations and execute the external calls;
    out-of-range slot values may address outside intended gameplay storage. Unit tests cover direct
    and global-plan composition and signed/wrapped indices. Eight passive silent MAME observations
    matched the planned slot-0 fields before the first call; call side effects and other slots remain
    unobserved. Reproduce with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `reset_player_weapons_in_work_ram` (`player_per_actor_weapon_reset_work_ram`, the same overlapping
    span, reference-observed) applies the per-actor stores before `0x09280E` for slot 0 or 1. The actor must
    be even-aligned, wholly inside work RAM through byte `0x98`, and disjoint from the global reset
    range `0x10C348..0x10C353`. Unsupported slots or layouts return `nullopt` before writes. It
    returns the reset plan but does not execute `0x09280E` or the `0x0D3E1C` tail call, and does
    not model registers, condition codes or bus cycles. Synthetic tests cover slot 1 and no-write
    rejection. Eight passive MAME slot-0 observations matched the resulting fields; this is not a
    full RAM snapshot or bus-write comparison. Reproduce with `tools/check_initial_mode_reference.py`
    and the MAME and ROM paths.
  - `initialize_player_entry_through_weapon_reset` (`player_initial_prelude_weapon_reset`,
    `0x092C12..0x092C37` plus the separately fingerprinted reset span, reference-observed) composes the
    bounded prelude and per-actor reset stores, staging RAM until both operations are supported.
    It stops before `0x09280E`; that call and the following `0x0D3E1C` tail call remain external.
    Preconditions combine those of both work-RAM helpers, including slots 0 or 1, disjoint global
    reset storage and `A5=0x108000`. Unsupported inputs or staging-memory failure leave RAM
    unchanged. Returned `D0` is the pre-helper value; other CPU registers, flags and bus cycles are
    not modeled. Two passive silent MAME startup sequences matched the captured register and actor
    and slot fields through the first helper call when their initial fields were placed in RAM.
    Synthetic tests cover slot 1 and atomic rejection; this is not a full RAM snapshot comparison.
    Reproduce with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `reset_player_initial_spawn_in_work_ram` (`player_initial_spawn_reset_work_ram`,
    `0x092C38..0x092C4D` plus the separately fingerprinted `0x0929F2..0x092A27` reset span,
    reference-observed) clears actor flag `0x13:0`, applies the spawn weapon reset, sets actor flag `0x14:7`
    and stops before the `0x0023BA` call. The actor must be even-aligned, wholly inside work RAM
    through byte `0x9C`, and disjoint from `0x10C340..0x10C34F`; the original masks the slot to
    one bit for this reset. Invalid layouts return `nullopt` before writes. The caller executes
    `0x0023BA` and later startup code; CPU registers, flags and individual bus writes are external.
    Three passive silent MAME startup observations matched the final actor and slot fields for
    slot 0 and state 0; the captured input fields already held the resulting values, so this does
    not independently verify the writes. Synthetic tests cover changed values, the retain-weapon
    branch and no-write rejection. Reproduce with `tools/check_initial_mode_reference.py`.
  - `finish_player_initial_entry_in_work_ram` (`player_initial_entry_finish_work_ram`,
    `0x092C4E..0x092C5F`, reference-observed) applies the stores after `0x0023BA` returns: clear actor
    bytes `0x79` and `0x78`, write handler `0x092C60`, and report that same address as the
    original's immediate fall-through. The caller must execute the scheduler call before this
    helper and continue at the returned address. Actors must be even-aligned and inside work RAM
    through byte `0x79`; invalid addresses return `nullopt` before writes. Registers, condition
    codes, the scheduler's effects and bus cycles are outside the contract. Two passive silent MAME
    observations associated with startup matched the resulting handler and bytes; the trace reads
    final fields rather than individual writes. Synthetic tests cover no-write rejection. Reproduce
    with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_initial_wait_gate` (`player_initial_wait_gate`, `0x092C60..0x092C79`, reference-observed)
    models the immediate fall-through gate: nonzero global byte `0x10C312` returns immediately;
    otherwise it calls `0x098C3A` and returns on carry, or calls `0x08617C` and continues at
    `0x092C7A` when carry is clear. The caller supplies the global byte and, only if needed, the
    actual carry from `0x098C3A`; missing required carry returns `nullopt`. The plan does not
    execute either call, model their side effects or CPU registers, or represent a return address
    for the two return paths. Sixteen passive silent MAME observations covered a nonzero-global
    return and a zero-global continuation after `0x098C3A`; carry was inferred from the branch, not
    read directly. The carry-set return and missing data have synthetic coverage. Reproduce with
    `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_initial_palette_handoffs` (`player_initial_palette_handoffs`,
    `0x092C7A..0x092D17`, reference-observed) selects the fingerprinted P1 palette table at `0x090E7C`
    for actor state `0x91=3`, or `0x090E54` otherwise, and plans three calls to `0x086098` with
    the selected table words in `D0` and `D1`'s low byte set to 1. It requires three character
    snapshots, each in `0..3`, taken after the preceding external call, plus sufficient P1 bytes;
    unsupported inputs return `nullopt`. The caller executes the calls in order and accounts for
    their side effects. Upper register bits, condition codes and other actor effects are external.
    Two passive silent MAME sequences matched all three handoffs for state 0 and character 0.
    Other table branches, changing character snapshots and bounds have synthetic coverage.
    Reproduce with `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_initial_palette_copy` (`player_initial_palette_copy`, `0x092D18..0x092D37`,
    reference-observed) plans the subsequent call to `0x085FFC`: `D0` is zero-extended actor byte `0x18`,
    the low words of `D1` and `D2` are 0 and 8, then actor byte `0x17` is copied to `0x12` and
    `0x076D8A` is called. The caller supplies `0x18` before the upload and `0x17` after it, executes
    both calls and applies the byte store. Upper bits of `D1`/`D2`, helper side effects, CPU flags
    and bus operations are outside the contract. Two passive silent MAME sequences matched the
    call arguments and copied byte, with different observed byte values. Reproduce with
    `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_initial_setup_handoffs` (`player_initial_setup_handoffs`, `0x092D38..0x092D5F`,
    reference-observed) plans the following sequence: clear actor flag `0x14:7`, call `0x00849C` with the
    current slot word, call `0x092A48`, call `0x08FE56` with a fresh slot-word snapshot, write its
    low result byte to actor `0x9C`, then call `0x08FF8A` and continue at `0x092D60`. The caller
    executes the calls in order and supplies snapshots and the result at the stated boundaries;
    external side effects, upper register bits, condition codes and memory writes are not modeled.
    Two passive silent MAME sequences matched the ordered call handoffs, cleared flag, slot words and
    stored result byte for slot 0. The trace observes call sites and infers targets from fingerprinted
    instructions; changing slots and other inputs have synthetic coverage. Reproduce with
    `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `dispatch_player_initial_mode` (`player_initial_mode_dispatch`, `0x092D60..0x092DD7`,
    reference-observed) models the handler selection after the earlier initial-player setup. It takes actor
    byte `0x9C`, incoming `D7` and `D6`, and existing actor fields `0x78` and `0x7E`. A nonzero
    `0x9C` takes priority and selects `0x092E00`; otherwise the low word of `D7` selects the
    ROM branch target. Mode 1 writes `0xFF` to `0x78` twice, while mode 4 writes the low word of
    `D6` to `0x7E`. The returned write count records the duplicate store. The caller supplies
    values after preceding external calls and applies the reported writes; those calls, CPU
    condition codes and other registers are outside this contract. Unit tests cover all listed
    modes, the default, the `0x9C` override and nonzero register upper words. Two passive silent
    MAME observations matched modes 1 and 2, including both writes to `0x78` for mode 1; other
    cases have synthetic coverage. Reproduce with `tools/check_initial_mode_reference.py` and
    the MAME and ROM paths.
  - `dispatch_player_initial_mode_in_work_ram` (`player_initial_mode_work_ram`, the same overlapping
    span) reads actor bytes `0x9C`, `0x78` and `0x7E`, then applies the bounded dispatch and handler
    write. The actor must be even-aligned and wholly in work RAM through byte `0x9C`; invalid actors
    return `nullopt` before writes. Two silent MAME observations matched the resulting fields and
    recorded store counts when captured inputs were placed into RAM; other branches have synthetic
    coverage. This is not a full RAM snapshot comparison. Reproduce with
    `tools/check_initial_mode_reference.py` and the MAME and ROM paths.
  - `plan_player_initial_height_handoff` (`player_initial_height_handoff`, `0x092DD8..0x092DFF`,
    synthetic) models the mode-4 continuation after the external motion refresh at `0x002ED6`.
    Given the refreshed actor Y word, global boundary word and actor `0x7E` limit, it subtracts
    the first two modulo 16 bits and clamps the unsigned result to the limit for the low word of
    `D0`. After external call `0x09A06A`, its supplied carry selects branch target `0x09308C`
    when set, or `0x093092` when clear. The caller executes both external calls in order and
    supplies their resulting state and carry; `D0`'s upper word, other registers, condition codes
    and side effects are outside this contract. Unit tests cover wraparound, clamping, equality
    and both branch targets; direct MAME comparison is pending.
  - `tick_player_initial_delay` (`player_initial_delay_tick`, `0x092E58..0x092E6F`, synthetic)
    decrements actor word `0x7E` modulo 16 bits. If its initial value is nonzero, execution
    branches to `0x092EEC`; if it is zero, the timer becomes `0xFFFF` and the original calls
    allocator `0x0022E4` with handler `0x096658` and low `D0` word `0x000E`, then continues at
    `0x092E70`. The caller applies the timer store and executes that allocation when reported;
    allocator outcomes, the upper word of `D0`, condition codes and later logic remain external.
    Unit tests cover zero, one and `0xFFFF`; direct MAME comparison is pending.
  - `tick_player_initial_delay_in_work_ram` (`player_initial_delay_work_ram`, the same overlapping
    span, synthetic) reads and stores the timer for one even-aligned actor wholly in work RAM
    through byte `0x7F`. Invalid actors return `nullopt` before writes. It returns the same
    allocation handoff plan without executing the allocator; CPU flags, registers and bus events
    are external. Unit tests cover expiry, the non-expired path and no-write rejection; direct
    MAME comparison is pending.
  - `plan_player_initial_delay_expired` (`player_initial_delay_expired`, `0x092E70..0x092EEB`)
    and `player_initial_extra_spawn_table` (`0x092EF4..0x092F0B`, both synthetic) model the
    continuation after the first allocation returns: set actor timer `0x82`, bytes `0x79`/`0x78`,
    words `0x64`/`0x1E` and the state-dependent handler, then optionally read one of six P1 table
    pointers using actor byte `0x9C`. A zero table entry clears `0x9C`; a nonzero entry plans an
    allocation via `0x002344` and motion call `0x002FFA` with `D0=D1=0`; values 6 and above skip the table.
    The caller supplies authenticated P1 bytes and stable actor fields, applies writes and executes
    both external calls if reported. It must resume at `0x092EEC`; the prior allocator's effects,
    CPU registers and flags are not modeled. Synthetic tests cover zero, nonzero, out-of-range and
    truncated-table cases; direct MAME comparison is pending.
  - `plan_player_clear_slot_to_handgun` (`player_clear_slot_to_handgun`, `0x09280E..0x09283D`),
    `plan_player_stage_transition_reset` (`player_stage_transition_reset`, `0x09283E..0x092881`),
    `is_player_stage_respawn_pending` (`player_is_stage_respawn_pending`, `0x092882..0x092897`),
    `normalize_player_spawn_floor_y` (`player_set_spawn_floor_y`, `0x092898..0x0928A9`),
    `read_player_spawn_floor_y` (`player_get_spawn_floor_y`, `0x0928AA..0x0928B1`),
    `increment_player_slot_counter` (`player_slot_counter_inc`, `0x0928B2..0x0928C5`), and
    `decrement_player_slot_counter` (`player_slot_counter_dec`, `0x0928C6..0x0928E1`), plus the
    composed spawn wrappers `enter_player_spawn_init` (`player_spawn_init_entries`, `0x092C12..0x092C5F`),
    `step_player_spawn_wait_dispatch` (`player_spawn_wait_and_dispatch`, `0x092C60..0x092DD7`),
    `step_player_spawn_floor_probe` (`player_spawn_floor_probe`, `0x092DD8..0x092DFF`),
    `enter_player_vehicle_spawn` (`player_vehicle_spawn_entry`, `0x092E00..0x092E57`), and
    `step_player_vehicle_spawn_frame` (`player_vehicle_spawn_tick`, `0x092E58..0x092EF3`, reusing the
    separately fingerprinted `player_initial_extra_spawn_table` at `0x092EF4..0x092F0B`, all
    `Static and synthetic`): reconstruct slot handgun clear (`0x092A28`), stage-transition reset
    (`0x10C354=0x0100`, redirect active non-`0x092C12` actors to `0x092C38`), pending-respawn check,
    floor-Y clamp/read (`0x10C354`), bounded slot counters (`0x10C340+slot`, `slot < 2` else trap #15),
    and the unified fresh/respawn/wait/palette/mode/floor-probe/vehicle-spawn wrappers (the 5 composed
    `0x092C12..0x092EF3` wrappers intentionally overlap the finer-grained `player_initial_*` spans
    above while adding the 8-byte `0x092EEC..0x092EF3` `0x099D74` collision tail). Precondition: work-RAM
    actor stores and external helpers (`0x0022D4`, `0x002344`, `0x0023BA`, `0x002EAA`, `0x002ED6`,
    `0x002FFA`, `0x085FFC`, `0x086098`, `0x08617C`, `0x08FE56`, `0x08FF8A`, `0x098C3A`, `0x099D74`,
    `0x09A062`, `0x09A06A`, `0x09F1E8`) remain caller-owned; covered by `stage_tests`,
    `playerspawndispatch`, and `playervehiclespawntick`. Extends contiguous zero-gap coverage back to
    **`P1 0x09280E..0x094099` (`6,284` bytes)**.

  - `plan_sprite_attribute_clear_step` (`sprite_attribute_clear_step`, P1 `0x0027F4..0x002837`,
    static and synthetic) returns the ordered CPU writes for one iteration of the 380-iteration
    startup video-port loop. The caller supplies an iteration index from 0 through 379; invalid
    indices return no plan. Each iteration emits three 32-bit writes to `0x3C0000`, interleaved
    with three byte writes to `0x300001`, using the three original 32-bit starting values,
    increments of `0x10000`, and the low byte of the descending loop counter. The plan reports
    addresses, values and CPU access widths only; it does not execute hardware writes, split
    longword bus cycles, emulate the video controller or expose register/condition-code effects.
    All 380 iterations, ordering and out-of-range rejection have synthetic tests. A silent
    attempted startup capture did not reach this loop, so original-game comparison is pending.

  - `sprite_attribute_reset_calls` (`sprite_attribute_reset_calls`, P1 `0x002838..0x002845`,
    static and synthetic) reports calls `0x07A802`, `0x09ABCC`, and `0x0027F4` in that order.
    The caller must execute them and preserve their side effects; the last call is the 380-step
    write loop documented above. `finish_sprite_attribute_reset_in_work_ram`
    (`sprite_attribute_reset_finish`, P1 `0x002846..0x002855`, static and synthetic) starts only
    after all three return and writes big-endian words `0` and `0x017C` at `0x105B00` and
    `0x105B02`. It reports neither CPU registers nor flags. Tests check call order, both words,
    and adjacent memory; direct MAME observations and the external callees remain outstanding.

  - `copy_parent_low_flags_in_work_ram` (`actor_copy_parent_low_flags`, P1 `0x002FAA..0x002FC5`,
    reference-observed) reads the parent pointer at child `+0x0C`, then reads the parent and
    child bytes at `+0x13`. It writes the parent's low two bits as the entire child byte; the
    original masks the child's byte to zero before the OR. It returns A0's parent address and
    D0/D1 with their upper 24 bits preserved and their low bytes set to those two bits. The child
    must be even and the pointer and both accessed bytes must be in work RAM; the parent byte
    itself may be at an odd address. Invalid spans or pointers return no result before writes.
    CPU flags and memory outside work RAM are outside the contract. Synthetic tests cover all
    256 parent-byte values, high register bits, an odd parent and invalid-address no-write behavior.
    A silent replay of a recorded complete Mission 1 produced 88 write records for four actors
    and parent bytes `0x00`, `0x01`, `0x40`, `0x41` and `0xC0`; those outputs match
    `tools/check_mission_parent_flags.py`. The replay's recorded frame trace and 24 screenshots
    matched the original capture. D0/D1 upper bits were sampled only after the operation, so their
    preservation is synthetic, as are other inputs, CPU flags and invalid-address behavior. Trace
    collection covers the eight root actors and 104 free-pool slots, not arbitrary addresses.

  - `plan_actor_motion_init_with_parent` (`actor_motion_init_with_parent`, P1
    `0x002FC6..0x002FE3`) and `plan_actor_motion_init_direct` (`actor_motion_init_direct`,
    P1 `0x002FE4..0x002FF9`, both static and synthetic) report the register inputs to helper
    `0x002EAA`. The first adds the caller-supplied parent words from `A6+0x3C/0x40` to D0/D1
    modulo 16 bits while preserving their upper words; the second passes D0/D1 through. Both set
    A1 to zero and A0 to the input A0 plus `0x28` modulo 32 bits. After the caller executes the
    helper, the original subtracts `0x28` from the helper's resulting A0, not necessarily from its
    input A0; the plan reports that adjustment separately. The caller supplies a valid actor and
    sampled words, executes the helper and handles its effects. Registers not listed, memory and
    condition codes are outside the contract. Unit tests cover word and address wrapping; direct
    MAME observations remain outstanding.

  - `plan_actor_motion_init_global_reference` (`actor_motion_init_global_reference`, P1
    `0x003046..0x003059`), `plan_parent_motion_tail` (`actor_parent_motion_tail`, P1
    `0x003076..0x003083`, reference-observed), and `add_stage_coordinate_reference`
    (`stage_coordinate_reference_add`, P1 `0x003084..0x003093`, reference-observed; the first helper remains synthetic)
    reconstruct adjacent motion reference handoffs. The first passes the caller's D0/D1 through,
    sets A0 to input A0 plus `0x28` and A1 to input A5 plus `0x676A`, and calls `0x002EAA`;
    the caller executes that helper and then subtracts `0x28` from the helper's resulting A0.
    The second takes the parent pointer already read from `A6+0x0C`, adds `0x28` to form A1,
    and tail-jumps to `0x002EA6`; the caller must perform that read and tail call. The last
    returns A0 `0x10E76A` and adds the supplied words from offsets `0x14/0x18` to the low words
    of D0/D1 modulo 16 bits, preserving their upper words. Addresses wrap modulo 32 bits. All
    required reads, helper side effects, other registers and condition codes are outside these
    contracts. Unit tests cover address/word wrapping. A silent aligned replay of the complete
    Mission 1 capture observed 217 coordinate calls over 185 frames with 17 reference-word pairs;
    D0, D1 and A0 matched both native helpers via `tools/check_mission_stage_coordinates.py`.
    The parent tail was also observed: 130 handoffs across 82 frames, 46 actors and 28 parent
    addresses matched the direct and RAM helpers via `tools/check_mission_parent_motion.py`.
    A0 and A1 were observed inside the called helper; the tail target was inferred from the
    fingerprinted instructions, and other registers and flags were not compared.

  - `plan_parent_motion_tail_in_work_ram` (`actor_parent_motion_tail_work_ram`, P1
    `0x003076..0x003083`, reference-observed) reads the big-endian long at child `+0x0C` and returns
    the tail-call handoff above. The child must be even and that long must fit in work RAM;
    invalid children return no plan. The original does not dereference the parent in this span,
    so the returned A1 may point outside work RAM and the caller must validate it before any
    subsequent native memory access. `add_stage_coordinate_reference_in_work_ram`
    (`stage_coordinate_reference_add_work_ram`, P1 `0x003084..0x003093`, reference-observed) reads
    the big-endian words at fixed work-RAM addresses `0x10E77E` and `0x10E782` and applies the
    coordinate helper above. Neither adapter executes the tail call or changes RAM. Tests cover
    byte order, wraparound and child-address rejection. For the coordinate adapter, the 217 original
    input word pairs were placed in native RAM before comparison; full RAM and other CPU state were
    not compared. For the parent-tail adapter, each captured pointer was placed into native RAM;
    full actor RAM and invalid-address behavior were not observed in that comparison.

  - `rebase_actor_to_stage_reference` (`actor_rebase_to_stage_reference`, P1
    `0x00305A..0x003075`, reference-observed) composes the existing `rebase_motion` reconstruction with
    the original destination reference selection. Given the actor's four motion longs, the source
    address and its snapshot, A5, and the destination snapshot, it rebases from the source frame to
    `A5+0x676A`, reports that destination as the new parent pointer and reports the tail jump to
    `0x002ED6`. Each nonzero reference address requires the corresponding caller-supplied snapshot;
    null addresses require no snapshot, and pointer equality takes the original fast path. It does
    not read or write actor RAM or execute the refresh tail; the caller supplies stable snapshots,
    applies all five resulting longs, and executes the tail. Registers and flags outside that
    contract are unmodeled. Synthetic tests cover distinct and identical references and missing
    snapshots. In a silent replay aligned with the recorded Mission 1 trace and screenshots,
    `tools/check_mission_stage_rebase.py` compared ten rebase events across ten frames, five
    actors and six source references. The original D0-D3 and A1 were observed at the first
    MOVEM store and match the native result; the refresh tail, flags and unrelated registers
    were not compared. Other inputs and reference alias cases remain synthetic.

  - `rebase_actor_to_stage_reference_in_work_ram` (`actor_rebase_to_stage_reference_work_ram`,
    the same P1 `0x00305A..0x003075` span, reference-observed) reads the actor's five big-endian longs at
    `+0x28..0x3B`, snapshots the reference longs at `+0x14..0x23`, applies the rebasing helper,
    and writes the five MOVEM result longs before returning the refresh tail address. The actor
    must be even and wholly in work RAM through `+0x3B`. For distinct pointers each nonzero
    reference must be even and in work RAM through `+0x23`; invalid addresses return without
    writes. Equal pointers use the original no-dereference fast path, so an opaque equal pointer
    need not itself point into work RAM. All reads precede writes to support overlapping storage.
    The caller must execute refresh `0x002ED6`; CPU registers, flags and external effects remain
    outside the contract. Synthetic tests cover big-endian data, distinct and equal pointers,
    opaque-pointer fast path, overlapping actor/reference storage and atomic rejection. For the
    ten recorded cases, captured values were staged in native RAM and the five output longs read
    back after the adapter matched the original D0-D3/A1 values. The original trace catches the
    first MOVEM write, not an independent readback of all five original RAM stores; the refresh
    tail is not executed by the adapter or compared by this check.

  - `plan_actor_motion_init_with_parent_in_work_ram` (`actor_motion_init_with_parent_work_ram`,
    overlapping P1 `0x002FC6..0x002FE3`, synthetic) reads big-endian words at parent `+0x3C`
    and `+0x40`, then returns the parent-relative motion initialization handoff documented above.
    The parent address must be even and both words must fit in work RAM; otherwise no plan is
    returned. It neither dereferences A0 nor executes the helper at `0x002EAA`, so the caller
    remains responsible for those operations, helper side effects and the post-call A0 adjustment.
    Tests cover byte order, arithmetic wrapping, invalid addresses and the last valid RAM span;
    direct original-game comparison remains pending. A passive replay of the recorded Mission 1
    did not capture this path for the watched root and free-pool actor addresses; this does not
    establish whether it executes for other addresses or gameplay.

  - `plan_animation_inhibit_guard` (`animation_inhibit_guard`, P1 `0x002A38..0x002A43`,
    synthetic) checks whether A5 equals `0x108000`. If it does not, the original executes
    `TRAP #15`; the result reports that trap and the following address `0x002A44`, which is
    reached only if the trap handler returns there. The caller handles any trap and its side
    effects. `set_animation_inhibit_in_work_ram` (`animation_inhibit_set`, P1
    `0x002A44..0x002A4D`, synthetic) performs the following byte store of `0xFF` at `0x105B07`.
    The caller must enforce the guard or handle a returning trap before invoking it. Condition
    codes, trap handler behavior and unrelated CPU state are outside these contracts. Tests cover
    both guard outcomes and adjacent-byte preservation; original-game comparison is pending.

  - `refresh_motion_in_work_ram` (`refresh_motion_work_ram`, P1 `0x002EDA..0x002F45`, reference-observed)
    applies the existing `refresh_motion` calculation to a 0x26-byte motion node and its optional
    parent in work RAM. It snapshots the node, parent world coordinates and carry, and global
    frame stamp at `0x105B0A`, then stores the resulting world/previous coordinates, stamp and
    carry. Node and non-null parent addresses must be even and fit wholly in work RAM. The node
    may not overlap the frame-stamp byte; invalid spans return no result before writes. Parent
    and node may overlap because the relevant inputs are read before stores. The adapter models
    final RAM values, not exact bus writes, registers, condition codes or side effects outside the
    stated ranges. Unit tests cover parent carry, null parent, initial/same/changed frame stamps and
    atomic rejection. A silent aligned replay of the complete Mission 1 capture supplied 10,130
    refresh records across 8,658 frames for two nodes and five parent values. The original world,
    previous, stamp and carry fields match both the adapter result and native RAM readback via
    `tools/check_mission_motion_refresh.py`. Captured cases use non-overlapping node, parent and
    clock storage; other memory, CPU registers, bus events, overlap and rejection are not covered
    by that reference comparison.

  - `rebase_and_refresh_actor_to_stage_in_work_ram` (`actor_rebase_and_refresh_work_ram`, P1
    `0x00305A..0x003075` plus separately fingerprinted `0x002ED6..0x002F45`, reference-observed)
    composes the bounded stage rebase and motion-refresh RAM adapters. It first applies the five
    rebase outputs to a staged RAM copy, then executes the refresh on the actor's node at `+0x28`
    and commits the copy only if both steps succeed. This ordering lets refresh see reference data
    affected by the preceding stores. It inherits both adapters' address, alignment and frame-clock
    overlap restrictions; invalid input returns no result without modifying caller RAM. The result
    includes the rebase handoff and refreshed node. It models RAM values, not CPU registers, flags,
    bus transactions or hardware effects. Synthetic tests cover the complete path and a refresh
    failure after a valid rebase. `tools/check_mission_stage_rebase_refresh.py` compares ten
    complete chains from an aligned silent Mission 1 replay across five actors and six source
    references: original post-refresh world/previous coordinates, stamp and carry match the native
    result and RAM readback. The trace does not compare every actor byte, register, flag or bus
    write; other inputs, overlapping memory and atomic failure remain synthetic coverage.

  - `advance_motion_in_work_ram` (`advance_motion_work_ram`, P1 `0x002F4A..0x002F59`, plus
    separately fingerprinted `refresh_motion`, reference-observed) adds the velocity longs at node `+8/+0x0C`
    to its local position longs modulo 32 bits, then applies the bounded work-RAM refresh. It stages
    the intermediate writes and commits only if refresh succeeds, so invalid node/parent spans or
    the refresh adapter's frame-clock overlap restriction leave RAM unchanged. Parent overlap is
    read after the position updates, matching the original order. This models final RAM values, not
    CPU registers, flags or individual bus events. Unit tests cover position wrapping and atomic
    rejection. `tools/check_mission_motion_refresh.py --advance` compared 5,036 advance records
    from the aligned silent Mission 1 replay: one stage node, two parent values and 2,522 records
    with nonzero velocity. Original post-call local/world/previous coordinates, stamp and carry
    matched the native result and RAM readback. Other nodes, registers, bus effects, overlap cases
    and invalid-address rejection remain outside that comparison.

## Development order
  - `plan_player_initial_delay_setup_handoffs` (`player_initial_delay_setup_handoffs`,
    P1 `0x092E00..0x092E35`, **synthetic**) records calls in order: `0x002ED6`,
    `0x09F1E8`, `0x002EAA`, and `0x09A062`. The caller supplies the slot, actor Y,
    and global boundary words sampled after the first call; the second call receives
    slot in the low word of D0 and the wrapping 16-bit Y-minus-boundary difference
    in the low word of D1. The actor `+0x40` word is sampled after that second call;
    the third receives D0's low word zero, that word in D1, A0 as actor `+0x28`,
    and A1 zero. The caller executes every helper in order, supplies values at the
    stated boundaries, and ensures A6 still addresses the same actor throughout.
    Upper register halves, flags, other registers and helper side effects are not
    modeled. After the fourth call execution continues at `0x092E36`. Arithmetic
    and handoffs have synthetic tests; original-game comparison remains pending.
  - `initialize_and_tick_player_initial_delay_in_work_ram` (`player_initial_delay_initialize_and_tick`,
    P1 `0x092E36..0x092E6F`, **synthetic**) composes the two separately documented
    initialization and delay-tick operations, including the immediate fall-through.
    It has the same even, bounded actor-address precondition and leaves RAM unchanged
    when that precondition fails. A zero slot immediately decrements the initialized
    timer to `0xFFFF` and reports the external allocation handoff; any nonzero slot
    reaches timer 14 without allocation and returns `0x092EEC`. The reported external
    call is not executed, and its side effects, CPU flags and bus transactions remain
    outside the contract. Synthetic tests cover both paths; MAME observation is pending.
  - `initialize_player_initial_delay_in_work_ram` (`player_initial_delay_initialize_work_ram`,
    P1 `0x092E36..0x092E57`, **synthetic**) begins after the caller has performed
    the preceding external setup calls. For an even actor address with its fields
    through `+0x7F` in work RAM, it initializes the timer at `+0x7E` to zero
    (then to 15 if the full slot word at `+0x6E` is nonzero), clears the two
    longwords at `+0x30` and `+0x34`, and installs handler `0x092E58`. It returns
    the fall-through address before the first timer tick; callers must execute that
    tick separately. Invalid addresses leave RAM unchanged. External calls, CPU
    flags and bus-level write observation are outside this contract; both slot
    branches need original-game reference coverage.
  - `apply_player_initial_delay_expired_in_work_ram` (`player_initial_delay_expired_work_ram`, the
    same overlapping P1 span, synthetic) applies the bounded post-allocation actor fields and
    returns the optional extra-spawn plan. The actor must be even-aligned and inside work RAM
    through byte `0x9C`; P1 must be an authenticated, immutable ROM span disjoint from writable
    RAM. Unsupported addresses or a required truncated table return `nullopt` before writes. The
    caller executes the prior allocation and any reported extra spawn and motion call; CPU and bus
    effects are external. Synthetic tests cover the skip-table branch and no-write rejection;
    direct MAME comparison is pending.
  - `plan_player_weapon_pickup` (`player_weapon_pickup`, `0x092486..0x09253D`, plus P1 data table
    `player_weapon_pickup_tables` `0x092462..0x092485`),
    `plan_player_set_all_invuln_timer` (`player_set_all_invuln_timer`, `0x09253E..0x092591`),
    `plan_player_set_all_victory_state` (`player_set_all_victory_state`, `0x092592..0x0925CB`),
    `plan_player_grenade_type_pickup` (`player_grenade_type_pickup`, `0x0925CC..0x092629`),
    `plan_player_ammo_box_pickup` (`player_ammo_box_pickup`, `0x09262A..0x092675`),
    `plan_player_grenade_ammo_pickup` (`player_grenade_ammo_pickup`, `0x092676..0x0926EB`),
    `player_pickup_vehicle_jump_target` (`player_pickup_vehicle_jump`, `0x0926EC..0x0926F1`),
    `plan_player_food_pickup` (`player_food_pickup`, `0x0926F2..0x09273B`),
    `plan_player_force_fat_state` (`player_force_fat_state`, `0x09273C..0x09277D`),
    `plan_player_diet_medicine_pickup` (`player_diet_medicine_pickup`, `0x09277E..0x0927C9`), and
    `plan_player_mummy_cure_pickup` (`player_mummy_cure_pickup`, `0x0927CA..0x09280D`, all
    `Static and synthetic`): reconstruct special weapon pickup (cap/init/add/voice tables at
    `0x092462..0x092485`, trap `<2`/`<5`, clears `field_93` before rejecting mummy `group_91 == 3`,
    initial ammo vs +add clamped to `999`), all-player invulnerability timer (`0xFFFF` max or
    caller timer `>= field_82`), all-player victory state (`field_9d=0xFF`, `field_58=6`),
    grenade type/ammo box/grenade ammo pickups (`0x0D41A8` vehicle hook, `0x0D4378` jump trampoline,
    `999`/`99` caps, sound `0x1124`), food pickup (`flags_98|=0x10`, `word_10c31e==3` fatness
    `+0x0100` trigger at `>= 0x0780`), force-fat, diet-medicine clear, and mummy-cure clear.
    Precondition: active checks (`0x0022D4`), sound calls (`0x002624`), vehicle pickup hooks
    (`0x0D41A8`/`0x0D4378`), and RAM commits remain caller-owned; covered by `stage_tests`,
    `playerweaponpickup`, and `playerfoodpickup`. Extends contiguous zero-gap coverage back to
    **`P1 0x092462..0x094099` (`7,224` bytes)**.
  - `query_player_vehicle_or_airborne_falling` (`player_query_vehicle_or_airborne_falling`, `0x092174..0x0921DD`),
    `read_player_state_group` (`player_get_state_group`, `0x0921DE..0x0921F1`),
    `query_player_invuln_blink_flags` (`player_query_invuln_blink_flags`, `0x0921F2..0x092249`),
    `read_player_weapon_id_indexed` (`player_get_weapon_id`, `0x09224A..0x092259`),
    `compute_player_aim_angle` (`player_get_aim_angle`, `0x09225A..0x0922A5`),
    `query_player_melee_target_eligible` (`player_query_melee_target_eligible`, `0x0922A6..0x092323`),
    `query_player_hud_ammo` (`player_get_hud_ammo`, `0x092324..0x09234B`),
    `query_player_hud_grenade_info` (`player_get_hud_grenade_info`, `0x09234C..0x0923AF`),
    `read_player_direct_grenade_info` (`player_get_direct_grenade_info`, `0x0923B0..0x0923C7`),
    `check_player_shot_cap_two` (`player_check_shot_cap_two`, `0x0923C8..0x0923D7`), and
    `plan_player_consume_and_spawn_grenade_child` (`player_consume_and_spawn_grenade_child`, `0x0923D8..0x092461`, all
    `Static and synthetic`): reconstruct the opening Player Object Module external query/HUD/aim/melee/grenade-child API:
    airborne falling / `field_9c != 0` query, state-group `0x91` getter, invuln/blink (`field_82 >= 0x10 && odd`, `flags_98` bit 2),
    `player_get_weapon_id` (`0x09224A` preserves the exact 68k `add.w d0, d0` stride-2 indexing into `0x10C346 + slot*2`),
    256-unit mirrored aim angle (`0x00/0x3C/0xC4` mirrored via `0x80 - angle`), melee target eligibility (active, matching
    facing sign, grounded, not fat/mummy, `slot_mask == 0x0010` fire-only), HUD ammo (`0`/`5` -> `0x10C34C + slot*2` else `0xFFFF`),
    HUD grenade (`0`/`2`/`5` or `1 && mask bit 1 && grounded` -> `0x10C348`/`0x10C34A`, else vehicle bombs), `player_check_shot_cap_two`
    (`0x0923C8` preserves `d0 &= 1` while reading caller-supplied `d7` index at `0x10C340 + d7.w`), and grenade-throw child spawner
    (`0x10F001` bit 2 infinite-grenade bypass, `0x00004D28` fat vs `0x00004D94` normal child via `0x002344`, tail jump `0x0009A2C4`).
    Precondition: external helpers (`0x0008F14C`, `0x000022D4`, `0x000D4320`, `0x00002344`, `0x0009A2C4`) and RAM stores remain
    caller-owned; covered by `stage_tests`, `playerqueryfalling`, `playeraimangle`, `playerhudgrenade`, and `playergrenadespawn`.
    Extends contiguous zero-gap coverage to **`P1 0x092174..0x094099` (`7,974` bytes)**.
  - `plan_player_mummy_wrap_fx_entry` (`player_mummy_wrap_fx_entry`, `0x0963C0..0x0963FD`, using embedded script
    `player_mummy_wrap_fx_anim_script` at `0x096278..0x0963BF`), `step_player_mummy_wrap_fx_frame`
    (`player_mummy_wrap_fx_tick`, `0x0963FE..0x096425`), `plan_player_landing_dust_fx_entry`
    (`player_landing_dust_fx_entry`, `0x096464..0x096487`, using embedded script `player_landing_dust_fx_anim_script`
    at `0x096426..0x096463`), `step_player_landing_dust_fx_frame` (`player_landing_dust_fx_tick`, `0x096488..0x0964AD`),
    `plan_player_debris_fx_entry` (`player_debris_fx_entry`, `0x0964BE..0x096513`, using P1 table
    `player_debris_fx_anim_table` at `0x0964AE..0x0964BD` and `player_palette_normal_table` at `0x090E54`),
    `step_player_debris_fx_frame` (`player_debris_fx_tick`, `0x096514..0x09656F`), `plan_player_indicator_arrow_fx_entry`
    (`player_indicator_arrow_fx_entry`, `0x096658..0x0966B5`, using embedded P1/P2 scripts
    `player_indicator_arrow_anim_scripts` at `0x096570..0x096657`), `step_player_indicator_arrow_fx_wait_grounded`
    (`player_indicator_arrow_fx_wait_grounded`, `0x0966B6..0x0966CB`), and `step_player_indicator_arrow_fx_frame`
    (`player_indicator_arrow_fx_tick`, `0x0966CC..0x0966F3`, all `Static and synthetic`): reconstruct all four
    trailing Player Object Module child FX actors — mummy wrap (palette `0x00B0`, sound `0x1085`, `0x00003076` align,
    parent `0x1E`/`0x5E` sync), heavy landing dust (palette `0x002D`, parent `0x1E - 1`), bouncing debris/hat/helmet
    (preserving low 16 bits of initial `vx`/`vy`, easing `vx -= vx >> 4` and `vy += (0xFFF00000 - vy) >> 4`, bouncing on
    grounded bit 6 while `bounce_7e != 0`, despawning on borrow or `int16_t(y_40 - 0x0100) < 0`), and `1P`/`2P` indicator
    arrow (`0x02A3`/`0x02A2`, waiting for parent grounded bit 6 before running `0x0008091C` + X/Y follow). Precondition:
    external helpers (`0x00086098`, `0x00002A0E`, `0x00002A4E`, `0x00002ED6`, `0x00003076`, `0x00002624`, `0x00099D6A`,
    `0x0008091C`, `0x000023B0`) remain caller-owned; covered by `stage_tests`, `playermummywrapfx`, `playerlandingdustfx`,
    `playerdebrisfxentry`, `playerdebrisfxtick`, and `playerarrowfx`. Together with `0x092174..0x096277` this completes
    reconstruction of the entire Player Object Module from **`P1 0x092174..0x0966F3`** (`17,792` bytes, minus only the 2-byte
    `0x095FCC..0x095FCD` `rts`, 4-byte `0x09409A..0x09409D` `bra.w`, and 8-byte `0x094290..0x094297` `player_death_sound_table`
    already audited in `DATA_RANGES`) right up to the stage layer code at `0x0966F4`.
  - `update_stage_layer_column_heights` (`stage_layer_update_column_heights`, `0x0966F4..0x09679F`),
    `reset_stage_layer_state` (`stage_layer_reset`, `0x0967A0..0x09683F`), `stage_layer_noop_stub`
    (`stage_layer_noop_stub`, `0x096840..0x096841`), `enable_stage_layer_flag` (`stage_layer_enable_flag`,
    `0x096842..0x096849`), `plan_stage_layer_hide_sprites` (`stage_layer_hide_sprites`, `0x09684A..0x096A73`),
    `shift_stage_layer_origin` (`stage_layer_shift_origin`, `0x096AAA..0x096AD1`), `compute_stage_layer_tile_coords`
    (`stage_layer_tile_coords`, `0x096AD2..0x096AE9`), `advance_stage_layer_scroll_velocity`
    (`stage_layer_advance_scroll_velocity`, `0x096AEA..0x096B11`), `set_stage_layer_position` (`stage_layer_set_position`,
    `0x096B12..0x096B3D`), `plan_stage_layer_clear_vram_strips` (`stage_layer_clear_vram_strips`, `0x096B50..0x096B85`),
    `clear_stage_layer_column_height_bytes` (`stage_layer_clear_column_height_bytes`, `0x096B86..0x096BCF`),
    `check_stage_layer_rect_visible` (`stage_layer_check_rect_visible`, `0x096BD0..0x096C0F`), and
    `clip_stage_layer_window_rect` (`stage_layer_clip_window_rect`, `0x096C10..0x096C61`, all `Static and synthetic`):
    reconstruct the Stage Layer manager: 32-slot column height ring updater with cursor seek and `flags_80` bit 3 OOB
    clearing, layer reset (`0x00002E7C`, `scale=0x0100`, `flags_80=0x06`, SCB1 clear + 32-sprite hide), unrolled LSPC
    SCB3/SCB2 hide (`0x8201..`/`0x8001..`), SCB1 VRAM strip clear (`(sprite_base + 1) << 6`, 2048 words, watchdog
    `0x00300001`), 12-bit signed origin shift (`bra.w 0x00096F36`), tile coord mapping, `muls.w` parallax scroll
    velocity advance (`advance_motion`) and position set (`refresh_motion`), column height-byte clear (`&= 0xFF00`),
    16-bit rect visibility probe, and window clipper feeding `clip_stage_map` (`0x00096C62`). Together with existing
    `setup_stage_layer` (`0x096A74`) and `terrain_grid_clear` (`0x096B3E`), this closes **`P1 0x095FCE..0x096D67`
    (`3,482` zero-gap bytes)**. Precondition: LSPC I/O (`0x003C0000`), watchdog (`0x00300001`), external motion reset
    (`0x00002E7C`), and height record ROM tables remain caller-supplied; covered by `stage_tests`, `stagelayerreset`,
    `stagelayershift`, `stagelayertilecoords`, `stagelayerrectvis`, and `stagelayercliprect`.
  - `plan_stage_map_clear_rect_vram` (`stage_map_clear_rect_vram`, `0x096D68..0x096DCD`),
    `stage_terrain_upload_exit_target` (`stage_terrain_upload_exit_status`, `0x096E38..0x096E3B`),
    `stage_map_upload_return_carry` (`stage_map_upload_return_status`, `0x096E70..0x096E7B`),
    `plan_stage_layer_draw_rect_and_sync` (`stage_layer_draw_rect_and_sync`, `0x096E7C..0x096ECF`),
    `plan_stage_layer_full_redraw` (`stage_layer_full_redraw`, `0x096ED0..0x096F35`, composing `stage_window_origin`),
    `plan_stage_layer_scroll_update` (`stage_layer_scroll_update`, `0x096F36..0x09701B`),
    `copy_stage_layer_state_preserving_sprite_base` (`stage_layer_copy_state`, `0x09701C..0x097037`),
    `latch_stage_layer_scroll_pixels` (`stage_layer_latch_scroll_pixels`, `0x097038..0x097057`), and
    `plan_stage_layer_emit_lspc_sprites` (`stage_layer_emit_lspc_sprites`, `0x097058..0x09745D`, all `Static and synthetic`
    except the emitter, now reference-observed through the VBlank tick comparison below):
    reconstruct the remaining Stage Layer tilemap/LSPC pipeline: clipped SCB1 blank-rect clearer (`0x0000` writes with
    per-column watchdog kick), terrain upload carry/exit return helpers, arbitrary rect draw + `stage_window_origin` sync,
    32x32 full redraw, dynamic camera scroll strip streamer (`flags_80` bits `1` and `2`), `0x1086`-byte state copy preserving
    `sprite_base` (`dst[0x2A..0x2B]`), integer scroll pixel latch with `subx.w` carry bits `0`/`1`, and 32-column unrolled
    LSPC SCB4/SCB3 emitter (`(render + bias) < 0xA000` horizontal visibility height gating). Precondition: LSPC I/O (`0x003C0000`)
    and watchdog (`0x00300001`) commits remain caller-owned; covered by `stage_tests`, `stagelayermapclear`,
    `stagelayerfullredraw`, `stagelayerscroll`, `stagelayerlatch`, and `stagelayeremitlspc`. Together with existing spans, this
    closes **`P1 0x095FCE..0x097569` (`5,532` zero-gap bytes)**.
  - Work-RAM composition of stage-layer scroll streaming, translated directly from the
    disassembly. ROM reads go through the CPU map (P1, work RAM, and the `0x200000` P2 window
    with the bank in the `0x100014` mirror). LSPC words (`0x3C0000`/`0x3C0002`) and watchdog
    bytes (`0x300001`) go to a sink in ROM order:
    - `update_stage_layers_scroll_in_work_ram` (`stage_layers_scroll_all`, `0x09B3C6..0x09B3F7`)
      runs `update_stage_layer_scroll_in_work_ram` (`stage_layer_scroll_update`,
      `0x096F36..0x09701B`) for layers `0x10C538`, `0x10D5BE`, `0x10E644` and `0x10E6CA`.
    - Each update recomputes the window column `int16(hi(0xFFC00000 - [+0x14])) >> 4` and row
      `int16(hi(0x00800000 - [+0x18])) >> 4` into `+0x34`/`+0x36`, keeping the old values in
      `+0x38`/`+0x3A`.
    - A column change streams the exposed column strip (12-bit signed delta; a leftward move
      starts at `new - delta + 0x20`). It first updates column heights, then draws tiles only
      when `+0x80` bit 1 is set.
    - With `+0x80` bit 2, a row change streams a 32-wide strip.
    - `update_stage_layer_column_heights_in_work_ram` (`stage_layer_update_column_heights`,
      `0x0966F4..0x09679F`) walks the 4-byte height records from the cursor at `+0x3C`: back
      while the record starts after the column (stopping at start 0), forward while the next
      record starts at or before it. It stores the cursor afterwards.
      - Out-of-map columns clear the height byte only when `+0x80` bit 3 is set.
      - Cursor 0 gives 0x0021; cursor -1 is a no-op.
      - Count 0 is rejected, because the ROM's `dbra` would run 65,536 times.
    - `draw_stage_layer_rect_in_work_ram` composes:
      - the clip `0x096C62` (`bpl`/`bmi` on 16-bit results, `ble` on true signed results);
      - the SCB1 upload `0x096CCC` (row offset `((height asr 3) + [+0x81]) * 2 + ring_y * 2`);
      - the `-1` map sentinel blank clear (`stage_map_clear_rect_vram`, row offset
        `(height asr 2) + ring_y * 2`);
      - the terrain upload `0x096DCE` and its `-1` clear (`terrain_auxiliary_clear`) into the
        32 × 0x80-byte grid at `+0x86`;
      - the carry returns (`stage_terrain_upload_exit_status`, `stage_map_upload_return_status`).

    Unit tests cover:
    - record walking, tall/full/no-op heights, out-of-map clearing and count 0;
    - an exact 2×2 SCB1 and terrain upload;
    - clip-out and trimming;
    - both sentinels;
    - a vertical strip;
    - a missing sink.

    `check_stage_scroll.py` (Lua `reference_stage_scroll.lua`) opens a sample at layer
    `0x10C538`'s `+0x2C` read inside `0x096F36`, called from `0x09B3CC`. It closes the sample
    when the routine's return slot is read by its `rts`, preferring calls where a window moves.
    In 29 attract-mode calls and 45 Mission 1 replay calls (`--trace-stage-scroll`), all
    work-RAM bytes matched, along with 5,796 LSPC words and 149 watchdog bytes in order. Excluded:
    call-frame scratch within 1 KiB below the entry SP, the per-layer `jsr` return slot at it,
    and bytes written by interrupts that arrived mid-call (54 samples, reported).

    Observed paths: 119 horizontal and 22 vertical strips, 104 record-walk columns
    (4 cursor steps), 15 out-of-map columns, 104 drawn rectangles (all trimmed), 34 clipped-out
    rectangles, and 104 SCB1 and 45 terrain columns. Not observed, so synthetic only: the `-1`
    map and terrain sentinels, cursor 0, tall (`>= 0x20`) records and the bit-3 height clear.
  - Stage camera on work RAM (state at A5 `0x108000` + `0x6750..0x67D5`). Called each frame from
    the player-follow driver at `0x08F980` (jump at `0x08F98E` and call at `0x08FAF4`) with a
    16.16 delta in D0/D1. Native functions:
    - `stage_camera_path_progress` (`0x09AFE6..0x09B051`): mode 1 runs leftward, 2 downward,
      3 upward, everything else rightward on X. The value is clamped to `[0, length]`; negative
      results are tested on the sign bit, and the cap compare is unsigned.
    - `stage_camera_path_point` (`0x09B052..0x09B131`): modes 0..3 are axis-aligned. Modes 4..7
      are diagonals with Y slopes of 1/4, 1, -1/4 and -1 (`asr.l #2`). Modes 8 and above reach
      `trap #15` and are rejected.
    - `follow_stage_camera_in_work_ram` (`0x09AE3C..0x09AFE5`):
      1. Adds the delta.
      2. Takes path progress and caps it by the progress limit at `+0x67BE`. When a limit is
         set, non-`0x8000` overrides at `+0x67C2..+0x67C8` replace the bounds; the effective
         bounds go to `+0x67CA`.
      3. Keeps progress monotonic at `+0x67A0`.
      4. Clamps each axis against `path point + bound << 16` on the side of motion. A move that
         crosses the line keeps the old position, unless the old position was already past
         it, in which case it snaps to the line. The ROM uses N-flag `bpl`/`bmi` on 32-bit
         differences.
      5. Publishes layer-space positions `(-x, 0x01000000 - y) & ~0xFF`, the previous values,
         the deltas and their negations. Y gets the rounded shake word added (`+0x6782`).
    - `tick_stage_camera_layers_in_work_ram` (`0x09B228..0x09B381`):
      1. Substitutes the auto-scroll deltas (`+0x675C` bits).
      2. Follows.
      3. Feeds each of the four layers either the camera delta or its override (`+0x6758..`
         bits; Y override `+0x6754 - prev + shaken - delta`) through
         `advance_stage_layer_scroll_velocity_in_work_ram` (`0x096AEA..0x096B11`: `muls.w` by
         `+0x26`/`+0x28`, then `advance_motion`).
      4. Decays shake (`0x09B146..0x09B17F`): `s - (2s - (s asr 4))`, clamped to ±`0x80000`,
         so the sign alternates.
      The tick stops before the `0x10F000` checks and the camera script interpreter at
      `0x09B3B2`, a 17-command table at `0x09B3F8` that ends in the four-layer scroll at
      `0x09B3C6`. The interpreter is not yet translated. The tick commits only if every step
      succeeds.
    - Setters, covered by unit tests only:
      - progress limit and overrides (`0x09AC82`), the limit-reached carry (`0x09AC9C`) and
        limit clear (`0x09AD88`);
      - auto flags (`0x09ACBE`), and auto-scroll start/stop at 3 px/frame along the path
        (`0x09ACC4`/`0x09AD30`);
      - layer override byte (`0x09AD46`);
      - reset (`0x09AD90`, then the publish tail `0x09ADF0`) and set position (`0x09ADD8`);
      - path rebase (`0x09AE2A`), and strong or weak shake (`0x09B132`/`0x09B13C`).

    `check_stage_camera.py` (Lua `reference_stage_camera.lua`) opens a sample at the `+0x675C`
    read at `0x09B22E`, recording D0/D1, and compares complete work RAM at the `0x10F000` read
    at `0x09B382`. Excluded: 256 bytes of call scratch below the entry SP, and bytes written by
    interrupts mid-call (all samples were interrupted by raster timer IRQs).
    - Attract mode: 80 ticks passed.
    - Mission 1 replay (`--trace-stage-camera`): 100 ticks passed.
    - Observed: 78 moving-camera ticks with advancing progress, 90 X and 168 Y clamps, and 96
      ticks with an active progress limit.
    - Not observed, so synthetic only: path modes 1..7, nonzero shake, auto-scroll and layer
      overrides.
  - Camera script interpreter on work RAM (`run_stage_camera_script_in_work_ram`, P1
    `0x09B382..0x09B3C5` dispatch and `0x09B3F8..0x09B663` command table and bodies). This is the
    tail of the camera tick:
    - Calls with `0x10F000` bits 3/4 set are rejected, because the routine they call (`0x09B870`)
      is not translated.
    - Commands are read from `+0x6766`. Each command word is a byte offset into the
      `bra.w` table; every command that `bra 0x09B3B8` advances by its own size word and stores
      the new pointer.
    - Commands:
      - `0x00`: palette fade list (`load_palette_fade_list_in_work_ram`, `0x085E56`).
      - `0x04`: path mode.
      - `0x08`: camera position, then all four layers positioned
        (`set_stage_layer_position_in_work_ram`, `0x096B12`).
      - `0x0C`: layer setup (`0x096A74`). Traps when a descriptor with terrain is given to a
        layer other than the first two.
      - `0x10`: layer scales and `+0x80` bits 1–3.
      - `0x14`: full redraw (`redraw_stage_layer_in_work_ram`, `0x096ED0`).
      - `0x18`: enable (`0x096842`).
      - `0x1C`: hide sprites (`0x09684A`, 32 LSPC long pairs).
      - `0x20`: `jsr` to a function pointer with A0 = command + 8. Only the raster-shimmer
        installer `0x0537D6` is native; other targets need a host callback.
      - `0x24`: path rebase, then hold while the target exceeds progress.
      - `0x28`: bounds.
      - `0x2C`: `+0x67BA`.
      - `0x30`: LSPC auto-animation speed (`0x000D5E`, writes `0x3C0006`).
      - `0x34`: player-region trigger. Needs the player probe `0x08FC02` from a host.
      - `0x38`: per-layer override bytes.
      - `0x3C`: auto flags.
      - `0x40`: rebase and stop without advancing. A size of 0 parks the script.
    - Stopping runs the four-layer streaming at `0x09B3C6`. RAM and hardware writes commit only
      on success.
    - The title scene (`0x077232`) restarts its script every frame through init; Mission 1 uses
      `0x05345C`.

    `check_camera_script.py` (Lua `reference_stage_camera_script.lua`) opens a sample at the
    `0x10F000` read at `0x09B382` and closes it when the final `rts` reads the tick's return
    slot. It compares complete work RAM and every LSPC/watchdog write by translated PCs, in order.
    - Attract mode: 21 calls passed.
    - Mission 1 replay (`--trace-camera-script`): 27 calls passed.
    - In total: about 11,800 LSPC words and 294 watchdog bytes.
    - Skipped: 6 calls that reached a host-only command.
    - Observed commands: `00 04 08 0C 10 14 18 24 28 2C 30 40`, with both held and released
      waits.
    - Not observed, so synthetic only: commands `1C 20 34 38 3C`, the `0x0C` trap, and the
      `0x000D5E` stop branch.
  - Player-follow camera driver on work RAM (`drive_stage_camera_in_work_ram`, P1
    `0x08F980..0x08FAF9`; the `jmp 0x0989BC` tail is separate).
    - `probe_stage_camera_players` (`0x08FC02..0x08FC85`):
      1. Both foci start at the follow centres `+0x67BA/+0x67BC`.
      2. A player slot (`0x101494`, `0x10153C`) whose handler is not `0x214A` is active
         (`0x0022D4`). Its focus takes `+0x3C/+0x40` when `+0x78/+0x79` are set.
      3. An active slot is present unless its handler is the respawn wait `0x092C38`
         (`0x092882`). D7 = `0xFF00` for player 1 present and `0x00FF` for player 2 present.
      4. An absent player's focus copies the other's.
      Command `0x34` of the camera script now uses this native probe when no host is given.
    - `stage_camera_follow_delta`:
      1. With nobody present, the delta is zero.
      2. Otherwise it sorts the foci and takes the midpoint minus the follow centre, as a
         16-bit signed value.
      3. When the midpoint is ahead, the move is capped at the leading focus minus a margin
         (X `0x2C`, Y `0`); a negative leading value gives 0.
      4. When the midpoint is behind, the move is capped at the trailing focus minus `0x113`
         (X) or `0x1DF` (Y); a non-negative trailing value gives 0.
      5. With `0x10F000` bits 3/4 set, it snaps to 8 px.
      6. It scales by `muls.w #0x3000` and clamps to ±the driver actor's `+0x6C`.
      7. It eases a quarter of the way from the previous camera velocity (`-(+0x6772)`), which
         counts as zero when it points the other way.
    - The camera tick and script tail follow. Everything commits only on success.

    `check_camera_drive.py` (Lua `reference_camera_drive.lua`) opens a sample at the `+0x67BA`
    read at `0x08FC02`, called from `0x08F980` (recording A6), and closes it when the final `rts`
    at `0x09B3F6` reads the driver's or the tick's return slot. It compares complete work RAM
    and every LSPC/watchdog write in order. The probe's return slot (rewritten by the tick's
    `jsr`) and the stack scratch are excluded.
    - Attract mode: 20 calls passed.
    - Mission 1 replay (`--trace-camera-drive`): 31 calls passed. 2 had no player present, and
      some included script steps `00 04 28 2C 40`.
    - Skipped: 2 calls that reached host-only commands.
    - Not observed, so synthetic only: player 2, the 8 px debug snap, and the trailing-margin
      cap.

    This sampler, and now also `reference_stage_camera.lua` and
    `reference_stage_camera_script.lua`, installs all of its MAME taps once, gated by sample
    state. Installing and removing taps inside tap callbacks intermittently crashed MAME 0.273
    with an access violation; this occurred in the stage-camera and driver samplers. Older
    samplers still use the callback pattern.
  - Dynamic terrain slots: tick and attach/update corrected. Each of the 8 slots at `0x10C3B6`
    (stride `0x2C`) has a motion node at +0, a descriptor at `+0x26` and a cooldown at `+0x2A`.
    - The tick (`0x0989BC..0x0989E1`, tail of the camera driver) decrements a nonzero cooldown
      and calls `refresh_motion` (`0x002EDA`) for every slot. The earlier native version
      skipped the refresh.
    - Attach/update (`0x0989E2..0x098A75`; `0x0989E6` keeps the caller's D0/D1 pixel offsets):
      - An actor with `+0x68 == 0xFF` takes the first slot whose descriptor and cooldown are
        both zero, then initialises its node through `0x002EC4`.
      - Otherwise it rewrites position, the actor's velocity (`+0x30/+0x34`) and parent
        (`+0x38`).
      - Both paths end in `jmp 0x002EDA`. The earlier native version skipped this refresh.
    - `tick_all_dynamic_terrain_slots_in_work_ram` now returns `std::optional` and changes
      nothing if a refresh rejects a node. Attach/update rolls back in that case.

    `check_dynamic_terrain_slots.py` (Lua `reference_dynamic_terrain_slots.lua`, persistent taps):
    - Ticks open at the first slot's `+0x2A` read at `0x0989C0` and close at their `rts`.
    - Attach/update calls open at the slot `+0x26` write (recording A0/A6/D0/D1). Because the
      attach path has already stored the slot index, the before image restores the actor's
      `+0x68` to `0xFF`. They close at the refresh's `rts`.
    - Attract mode: 19 ticks and 17 updates passed.
    - Mission 1 replay (`--trace-dynamic-slots`): 30 ticks, 48 updates and 2 attaches passed,
      with 11 occupied slots and 1 cooldown decrement.
    - Not observed: nonzero offsets through `0x0989E6`, and init-all (`0x098996`), which stays
      synthetic.
- Player input latch (`latch_player_inputs_in_work_ram`, P1 `0x09F106..0x09F191`), called first
  by the mission per-frame routine (`0x08F95C`).
  - Per player (slots `0x101494`/`0x10153C`, raw bytes `0x10651E`/`0x106524`), it chooses an input
    word:
    - With an override function at `0x10E7E2`/`0x10E7E6` installed and the slot active
      (`0x0022D4`), the input is the function's D7. With an override on an inactive slot it is 0.
    - Otherwise `map_player_input_byte` (`0x09F0E0`, table `0x09F0DC` = `10 20 40 30`) keeps
      the direction nibble and sets bit 4+i when all bits of table[i] are down. Bit 7 is
      therefore A+B together.
  - The latch record (`0x10E7D6`/`0x10E7DC`) is then updated:
    - The one-shot mask at `+4` is removed from the input and cleared.
    - `+2` takes the held word.
    - `+0` takes the new presses, `(old & 0xFFF0 ^ new) & new`. Direction bits therefore count
      as new every frame.
  - Override functions: the game installs 13 targets, all translated natively in
    `run_player_input_override_in_work_ram`, so the latch never needs a host.
    - No input: `0x055FD0`, `0x0A3796`, `0x0A84DE`, `0x0BFD72`, `0x0C1752`.
    - `0x0C5280`: maps the scripted byte at `0x10E7F6`.
    - `0x08FBA2`: passes the raw input through (`0x09F39A`) unless `+0x13` bit 6 is set.
    - Walk-to-target generators: they compare the screen X (`+0x3C` minus camera `+0x677E`;
      `+0x44` minus previous camera `+0x6786`) with the target word at `0x10E7EA`/`0x10E7EC`
      and press left (bit 2) or right (bit 3).
      - `0x09F2B0` walks while `+0x13` bit 6 is set.
      - `0x09F24A` also clears its override once the target is crossed.
      - `0x09F2FC` hands over to `0x09F360`, which presses toward the facing requested at
        `0x10E7EE`/`0x10E7EF` while `+0x13` bit 0 disagrees.
    - An unknown target fails without change.
- Actor category count (`count_actor_categories_in_work_ram`, P1 `0x0906A4..0x0906D5`): zeroes
  the 9 counters at `0x10C32E`. It then walks the `+0x08` list from the mission actor back to
  itself, counting `+0x67` values below 9. A walk that leaves work RAM or exceeds 1,024 actors
  is rejected.

  `check_player_input.py` (Lua `reference_player_input.lua`):
  - Latch samples open at the `0x10E7E2` read at `0x09F108` and close at the final `rts`.
  - Count samples open at the first counter write and close at `0x0906D4`.
  - Attract mode: 24 latches (17 with a new press) and 23 counts passed.
  - Mission 1 replay (`--trace-player-input`): 80 latches and 30 counts passed. 40 of the
    latches had the `0x0C5280` override installed, and 30 had a new press.
  - Not observed, so synthetic only: the walk generators, `0x08FBA2`, the no-input stubs, and
    the setter.

- Player HUD state tick (`tick_player_hud_state_in_work_ram`, P1 `0x05D974..0x05DA45`), third
  in the mission per-frame list.
  - It increments the long counter at `0x105C6A`.
  - For each flag `0x105C98`/`0x105C99` that is set, it increments the counter
    `0x105C92`/`0x105C94` and clears the flag once the count exceeds 600. The counter is not
    reset.
  - For each player slot that is targetable (`0x0032BC`: active and `+0x14` bit 7 clear), it
    copies 8 bytes to `0x105CC6`/`0x105CCE` from the record that the P1 table `0x05EE68`
    (15 long pointers) gives for the pose index. Other players get `80 00 80 00 00 00 00 00`.
  - The pose index (`select_player_hud_pose_in_work_ram`, `0x05E9A6`) comes from the vehicle
    kind (`query_player_vehicle_kind_in_work_ram`, `0x0D4320`). That kind is byte `+0x21` of
    the record `0x10E882`/`0x10E8A6` when the slot is active and the record word is nonzero;
    it is 0 otherwise, and the original traps on a zero kind in a live record. The table
    `0x05E98E` maps it:
    - On foot (kind 0): the state group `+0x91` (`0x0921DE`), plus 4 when `0x0031F2` sees a
      fresh down press with `+0x13` bit 6 set.
    - Kinds 1–5: poses `8 0A 0C 0D 0E`.
    - A kind beyond the table, or a table pointer outside P1, is rejected.

  `check_player_hud.py` (Lua `reference_player_hud.lua`) opens a sample at the counter read at
  `0x05D974` and closes it at the `rts` at `0x05DA44`. Calls with a vehicle record or a running
  flag are always taken.
  - Attract mode: 55 ticks passed (40 in vehicle kind 2, pose `0x0A`; poses 0, 1 and 5 on
    foot).
  - Mission 1 replay (`--trace-player-hud`): 70 ticks passed (40 in a vehicle; poses 0, 1 and
    `0x0A`).
  - Not observed: vehicle kinds other than 2, and a running 600-frame flag.

- Mission checkpoint tick (`run_mission_checkpoint_tick_in_work_ram`, P1 `0x08FEFC..0x08FF89`).
  - Debug marker: when `0x10F001` bit 1 is set, it submits metasprite `0x1576A0` through
    `0x07A87E` at the current checkpoint record's position.
    - X is `+4`, plus the layer camera `0x10E76A` unless byte `+2` is set.
    - Y is `+6`, plus `0x10E76E` unless byte `+3` is set, in which case it adds `0x100`.
    - Flags bit 1 is set when Y ≥ `0x1E0`; shrink and sort key are `0xFFFF`.
  - Checkpoint advance: when `0x10C32C` is set and the record pointer at `0x10C328` is nonzero,
    it steps the pointer by 12 bytes while the camera progress word `+0x67A0` ≥ the record word
    at `+0x0C` (unsigned). The respawn placement `0x08FF8A` reads these records. Records are
    read from P1 or work RAM; an unreadable record is rejected.
- Mission per-frame routine, composed (`run_mission_frame_in_work_ram`, P1 `0x08F95C` with the
  driver at `0x08F980`).
  - It runs, in ROM order:
    1. the input latch;
    2. the combat frame tick `0x077BA8`;
    3. the player HUD state;
    4. the checkpoint tick;
    5. the actor category count;
    6. the ladder buffer clear `0x0873DA`;
    7. the camera driver (probe, follow, tick, script);
    8. the dynamic terrain slot tick, but only when the probe finds a player present. With
       nobody present the driver `jmp`s into the camera tick, whose `rts` returns to the
       routine's caller.
  - Work RAM and LSPC writes (buffered and replayed through `reg_write`) commit only on
    success.
  - Every callee is native, so only camera-script function pointers other than the
    raster-shimmer installer need a host.

  `check_mission_frame.py` (Lua `reference_mission_frame.lua`):
  - A sample opens at the latch's `0x10E7E2` read when `[SP]` is `0x08F962`. It closes when the
    routine's own return slot is read at `0x0989E0` or `0x09B3F6`.
  - Interrupt-owned writes are identified by state instead of PC lists: they are the writes
    between an interrupt-vector fetch and the `rte` that reads back that frame.
  - Attract mode: 37 frames passed with 308 LSPC words in order.
  - Mission 1 replay (`--trace-mission-frame`): 68 frames passed with 856 LSPC words. These
    included a frame with no player present and 3 checkpoint advances.
  - Skipped: 2 frames that reached host-only camera commands.
  - Not observed: the debug marker.

- Mission event scripts (`run_event_script_actor_in_work_ram`, P1 `0x0906D6..0x090E43`). These
  are the level director that waits on the camera, timers and enemy counts, and spawns everything
  in the mission.
  - Script actors keep their command pointer at `+0x6C`, a timer at `+0x70`, a spawned flag at
    `+0x72` and a repeat count at `+0x74`. Commands are `[cmd, length, ...]`.
  - Wait commands (`0x090708`) re-run every frame until they release; on release the script
    advances and runs the following immediates (`0x0907E0`):
    - 0: set the progress limit (`0x09AC82`) unless `+4` is `FFFF`, then wait for progress ≥
      `+2`.
    - 1: count down a timer loaded from `+2`.
    - 2: wait for a condition.
    - 3: set `+0x14` bit 7 on the actor and `+0x5E` bit 7 on its parent, then stop.
    - 4–5: trap.
  - Immediate commands (`0x090812`; the flag table `0x0907FE` marks 6..`0x11` immediate):
    - 6: skip.
    - 7: spawn.
      - It allocates a child (`0x0022E4`, D0 = `0x0E`) with the handler from the P1 table
        `0x0900D4` at the signed byte offset `+4`.
      - It copies words `+0x0A..` to the child's `+0x6C`.
      - Unless the table entry has bit 31 set, it counts category `+2` (below 9) at `0x10C32E`.
      - It sets `+0x66` to the low bits of flags `+3`.
      - It places the child at `+6/+8`. When flags bit 3 (X) or bit 2 (Y) is set, the position
        is made relative to the script actor and its parent's position at `+0x14/+0x18`, minus
        the layer camera. The placement uses `0x002EAA` with parent `0x10E76A`, then
        `refresh_motion`.
      - A failed allocation yields the dummy actor `0x1015E4`, which is still written and
        counted, as in the ROM.
    - 8 / `0x11`: fork a sub-script actor (`0x090B82`); `0x11` also counts a category.
    - 9: run a group of immediates up to the end marker 5.
    - `0xA`: run one of the following blocks, chosen by `random(n)` (P2 `0x1E007C`), up to the
      end marker 4. It first stores A7 at `0x10C33C`. That stack address is part of work RAM,
      so the interpreter models the 68000 call depth from the frame loop's saved SP at
      `0x105AD4`.
    - `0xB`: if the condition holds run the next block, else skip it.
    - `0xC`/`0xD`/`0xE`: clear the camera limit, start auto-scroll, stop auto-scroll.
    - `0xF`: set the follow centres; `0x8000` keeps a value, and Y gets `+0x100`.
    - `0x10`: set the trigger lines `0x10C338`/`0x10C33A` (Y gets `+0x100`).
  - Sub-scripts (`0x090B98`):
    - They copy the parent's motion node each frame.
    - They despawn when progress passes `+6` or the condition at `+0x0A` fails.
    - Otherwise they run their body every `+4` frames and count spawns against the repeat
      count `+8`.
  - Conditions (`0x090C1A`):
    - 0–8: a category count; 9: the sum of categories 0–7. Each compares against `+2` with the
      selector `+1`: equal, higher, lower, not equal.
    - `0xA`: always true.
    - `0xB`–`0x10`: player midpoints or straddling against the trigger lines. These use the
      N flag of the 16-bit difference, as the ROM does.
    - `0x11`–`0x13`: no player, exactly one player, both players.
    - `0x14`/`0x15`: some or no player in a vehicle.
  - A parent that is no longer active despawns the actor through `0x0023B0`. The result
    reports the resume A6 the frame loop continues from.

  `check_event_script.py` (Lua `reference_event_script.lua`):
  - A dispatch sample opens at the frame loop's handler read at `0x00246E` and closes when
    control is back at `0x002472`.
  - Dispatches about to release a wait, fire, expire or initialise are preferred.
  - Attract mode: 70 dispatches passed, with 27 waits released, 29 spawns and a despawn.
  - Mission 1 replay (`--trace-event-script`): 80 dispatches passed, with 32 spawns, 5 forks,
    6 random draws and 5 despawns.

- Actor animation VM on work RAM (`init_actor_animation_in_work_ram`, P1 `0x002A0E`;
  `tick_actor_animation_in_work_ram`, P1 `0x002A4E..0x002DD7`). This wraps the existing VM
  stepper for actor handlers.
  - The track is the actor's `+0x20` script pointer, `+0x24` accumulator and `+0x26` speed.
    Init also clears `+0x16` and the skip flag.
  - The pass count, skip flag and saved pass live at `0x105B06..0x105B08`. The blink parity bit
    is `0x10000F` bit 0.
  - Sprite frames are submitted through the native metasprite submitter (P1 `0x07A87E`) into
    the work-RAM render buffer. Sound opcodes go through `request_sound` (P1 `0x002624`); the
    host supplies the BIOS byte `0xD00046`.
  - Scripts may run from P1 as well as P2. The 68000 reads `(A1)` anywhere, so the stepper now
    takes the window of the script's address. A script that jumps between P1 and P2 is
    rejected.
  - A field write or decrement over the track bytes `+0x20..+0x27` is rejected rather than
    modelled.
- Mission "GO" prompt actor (`run_go_prompt_actor_in_work_ram`, P1 `0x0BE184..0x0BE2C7`,
  spawned from `0x08F35E`). It is the arrow that urges the player on.
  - The entry places the actor at (0x108, 0xA0) on the layer camera, allocates palette
    `0x125` and starts the idle script `0x0BDC60`.
  - Each frame it counts in `+0x6E` the frames since the progress word last changed (`+0x70`
    holds the copy).
  - It plays the arrow chosen by `0x10E7F2` from the table `0x0BE164` when all of these hold:
    - the camera limit is not reached;
    - no category 0–7 actors remain (P1 `0x090658`);
    - `0x10C31C` and `0x10C322` are clear;
    - a player is targetable;
    - `0xD2` quiet frames have passed.
  - After two plays it sets the counter back to `0x96`, so the next prompt comes 0x3C frames
    later. Otherwise it idles, restarting `0x0BDC60` whenever that script ends.
- Bullet impact effect (`run_impact_effect_actor_in_work_ram`, P1 `0x004C2E..0x004CC1`).
  Projectiles spawn it under `0x1013EC` with the impact script in `+0x78`.
  - The entry allocates palette `0x0202`, sets `+0x64`/`+0x1E` to `0xE0ED` and selects the
    front LSPC layer (`0x08091C`).
  - It starts the `+0x78` script and jitters the node's X and Y words by `(random & 15) - 7`.
  - The tick (`0x004C82`) refreshes motion and steps the animation. It despawns when the
    animation ends, or when screen X ≥ `0x140` or screen Y is outside `0x100..0x1FF`.
  - Results: 58 attract and 85 Mission 1 dispatches passed.
- Drifting particle (`run_drifting_particle_actor_in_work_ram`, P1 `0x0D6068..0x0D60CB`).
  - The entry clears the velocity and `+0x60`, sets `+0x64`/`+0x1E` to `0x1001`, allocates
    palette `0x037C` and starts the script `0x0D6442`.
  - The tick (`0x0D609E`) advances motion and steps the animation. It despawns when the
    animation ends, or when the box at `0x0D650A` is off screen and moving away
    (`0x0030B2`).
  - Results: 90 Mission 1 dispatches passed.
- Breakable scenery idle state (`run_breakable_scenery_idle_in_work_ram`, P1
  `0x04A140..0x04A175` and `0x04A0DA`).
  - It refreshes motion, registers the `+0x50` hurtboxes (`0x078186`) and clears `+0x58`.
  - When `+0x14` bit 7 marks a hit, it switches to the break state `0x04A208`, which is not
    translated yet.
  - When the static box at `0x04A6E0` is off screen (`0x003170`), it switches to `0x04A0DA`,
    which despawns on the next frame.
  - A debug hitbox overlay is rejected.
  - Results: 92 Mission 1 dispatches passed, including despawns and a hit.
- Dead slots (`0x00214A`, `tick_object_dead_handler_in_work_ram`) are dispatched natively too;
  40 attract dispatches passed.
- Terrain-collision entry (`run_terrain_collision_entry_in_work_ram`, P1 `0x099D6A..0x099D73`
  and `0x099DC2..0x099E99`, motion.h). Most moving actors call it each frame with A6 = the actor.
  - `0x09745E` clears `0x10C35F` and `0x10C35C`. The configuration then sets `0x10C35B = 0`,
    `0x10C356.l = 0` and `0x10C35A` = bit 5 of `+0x13` (`seq`).
  - `+0x13` bit 3 drops a rightward X step and bit 4 a leftward one. The driver `0x0982E2`
    runs over the built-in grids (`0x0981F2`) and the dynamic records (`0x10C3B6`). The actor's
    own slot `+0x68` is excluded, and its reference is `A6+0x28`.
  - The results go to `+0x28..+0x38`, the status bits to `+0x13`/`+0x14` (`+0x58 = 0x0F` on bit
    7) and `+0x6A`. The node is refreshed (`0x002ED6`). With `+0x13` bit 6, the follow-up
    `0x003094` runs.
  - Scratch on exit: `0x10C356..0x10C35F`, `0x10C364 = 0xFF` (set by the ground probe),
    `0x10C366`, `0x10C376` and `0x10C3B0` are exact. The rest of the solver scratch is not
    reproduced.
    - A liveness mode of the sampler (`MSLUG_TERRAIN_ENTRY_LIVENESS=1`) marks the scratch stale
      on each return and reports reads before a write. Over attract and the Mission 1 replay,
      every such read outside the reproduced bytes was a read-modify-write (`clr`, `seq`,
      `ori`) or a MOVEM over-fetch (`check_terrain_entry.DEAD_SCRATCH`).
  - Unsupported solver paths are rejected without writes: wall shapes `0x40`/`0x44` and marker
    shapes `0x38`/`0x3C` in the X solver.
  - `check_terrain_entry.py` (Lua `reference_terrain_entry.lua`, replay option
    `--trace-terrain-entry`) compares all of work RAM after each sampled call. Interrupt-owned
    bytes are excluded: they are writes made while the status register's interrupt mask is
    raised.
  - Results:
    - Attract: 40 of 40 calls passed (9 call sites).
    - Mission 1: 78 of 80 passed (19 call sites). The other 2 reached wall shape `0x40` and
      were declared unsupported.
- Terrain tag query (`query_terrain_surface_tag_in_work_ram`, P1 `0x098770..0x0987D1`). Water
  probes call it with tag 5.
  - It stores the tag in `0x10C36A` and walks the built-in grids. For each one it converts the
    point into the object's frame and decodes the cell (`0x0974BC`). It returns carry with the
    local point and object when the cell's group equals the tag. On a miss it restores
    D0/D1/A0.
  - On a miss it continues with the dynamic records (`0x098A7E`, eight of `0x2C` bytes at
    `0x10C3B6`) and writes the final dynamic index to `0x10C516`.
    - A record is selected when its box overlaps a sweep. The sweep runs from the point plus
      the last object's previous position to the point plus D2/D3 plus its current position.
    - D2/D3 are whatever the caller left. In the projectile body's path, `0x077F98` and
      `0x077CC0` load them with `movem.w` from the attack box's width and height words, which
      are positive for every box `0x0038AE..0x0039B5`. Only word arithmetic follows, and
      `0x2E053E` / `0x2E0506` touch only their low bytes or set D2 small. So both lie in
      `0..0xFFFF`, and that caller passes `d2_d3_bounded`.
    - Every possible sweep contains its start, so a record overlapping the start is selected
      for any D2/D3, and one missing the union of the extreme sweeps is skipped. Otherwise the
      query declines. Without the bound only start overlaps decide.
    - A selected record's cell comes from its descriptor (`0x098BC6`).
- Projectile body (`run_projectile_body_actor_in_work_ram`, P1 `0x0049DC..0x004B01` and
  `0x004BE2..0x004C01`).
  - `0x0049DC` runs the terrain-collision entry, then combat dispatch `0x077F98`. Its attack
    box comes from the table `0x00499C` (16 boxes at `0x0038AE..0x0039AD`), indexed by `+0x6D &
    0xF`.
  - `0x004BE2` uses the box `0x0039AE` and returns to `0x0049DC` when nothing was hit.
  - The common tail `0x004A00`:
    - While `+0x77` is clear, the water splash `0x076E24` (size 0) runs. It sets `+0x77` when
      a tag-5 surface is found.
    - A terrain hit (`+0x13` bit 7) despawns the projectile in water. Otherwise it becomes the
      impact effect `0x004C82` (`0x004A5A`):
      - It sets `+0x13` bit 0 when `+0x6C - 0x40` is not negative, and sets `+0x64`/`+0x1E` to
        `0xE0ED`.
      - It jitters `+0x2C` (floor, `+0x14` bit 0, script `0x004024`) or `+0x28` (wall, bit 1,
        `+0x13` bit 1, script `0x003FBE`). Otherwise it jitters `+0x28`, and `+0x2C` too unless
        `+0x6B == 0x40` (script `0x003FBE`).
    - Otherwise the animation steps. The projectile despawns when screen X ≥ `0x140` or
      screen Y is outside `0x100..0x1FF`.
  - Hits from `0x0049DC` take the `0x004B02` path, by the hit class D0 that `0x077F98`
    returns:
    - class 2 requests sound `0x108D`, class 3 requests `0x108E`;
    - class 3 ricochets while `+0x76` stays positive after `subq.b #1` (`blt` on the old value
      ≤ 0):
      - the angle `+0x6C` turns by `((rng & 0x3FFF) - 0x1F80 + (+0x6C << 8) + 0x8000) >> 8`;
      - the polar velocity `0x2E0506` of `+0x70` gives `+0x30/+0x34`, with `+0x6D/+0x6E`
        recomputed as at spawn;
      - an impact `0x004C2E` is left behind, the handler becomes `0x004BE2`, and the common tail
        runs.
    - Every other class goes to `0x004C02`:
      - it allocates the impact `0x004C2E` under `0x1013EC` (`0x002344`, size `0x2C`);
      - it copies `+0x78` and initialises the child motion (`0x002FFA`, offset 0);
      - it despawns the projectile (`0x0023B0`).
    - A failed allocation still writes the scratch object `0x1015E4`, as the original does.
  - Hits, kills and score hand-offs are accepted. Each hand-off runs the score award
    `0x0CBA18` (`apply_combat_score_award_in_work_ram`):
    - The 4-digit BCD entry at `0xF76EC + 2 * attack type` is added with `abcd` to the
      8-digit score of each player in the attacker's `+0x5B` bits 0/1 (`0x10E86E`,
      `0x10E878`).
    - The two upper bytes add the zero bytes `0x0CBA16/17`, which only propagate the carry.
    - A final carry saturates the score to `999999xx`.
  - Fix in the hit application `0x077D94`: a target with `+0x14` bit 6 or 7 set
    (`0x077F16..0x077F26`) now skips the score hand-off and the `+0x5B` update as well as the
    damage. The earlier translation skipped only the damage, and no caller had reached that
    branch before.
  - Unsupported (rejected without writes):
    - the debug box overlay;
    - collision-entry rejections;
    - the water query `0x098770` when a dynamic record's selection still depends on the
      exact D2/D3 that `0x077F98` leaves (a point within a pixel of a record's edge).
  - `check_actor_dispatch.py` has two new options:
    - `--terrain-scratch` excludes the scratch shown dead above.
    - `--allow-rejected` counts declined dispatches instead of failing.
  - Results:
    - Attract: 36 dispatches passed, 4 declined.
    - Mission 1: 35 passed, 7 declined. Three of the declined frames despawned in the
      reference, which is likely a hit. The other four had dynamic terrain descriptors, which
      the tag query rejects.
  - Interrupt-owned writes in both samplers are now recognised by the status register's
    interrupt mask. The earlier rte heuristic lost nested interrupts and the BIOS vblank.
- Small effects and debris (`run_debris_actor_in_work_ram`, `is_debris_actor_handler`).
  - Effect tick `0x00535E` (P1 `0x00535E..0x00538D`): it refreshes motion (`0x002ED6`) and
    steps the animation. It despawns when the animation ends, or when the box at the pointer
    `+0x80` is off screen (`0x003170`).
  - Attacking effect tick `0x005404` (`0x005404..0x00543D`): the same, then an attack with the
    box at the pointer `+0x74` (`0x077F98`). Only the no-hit result is translated.
  - Falling debris `0x005A48` (`0x005A48..0x005AA3`):
    - It runs the terrain-collision entry.
    - On landing (`+0x13` bit 6) it zeroes the velocities (`0x003642`) and despawns.
    - Otherwise it adds `+0x7C` to the Y velocity and steps the animation (`0x003652` never
      sets carry). It despawns at the animation's end or when the `+0x80` box is off screen.
  - Bouncing debris `0x005E6C` (`0x005E6C..0x005EEB`, cull box `0x0065F0`):
    - On a terrain hit (`+0x13` bit 7), X velocity is divided by 4 (`asr`) and the bounce
      velocity `+0x78` is halved into `+0x34`.
    - The count `+0x90` is decremented; at zero or below it switches to `0x00603C`.
    - Otherwise it adds `+0x7C` to the Y velocity.
    - A count different from `+0x91` sets `+0x14` bit 3. The animation steps (its end is
      ignored), and an off-screen box also switches to `0x00603C`.
  - `0x00603C` frees the subtree and despawns (`0x0023D4`).
  - Flying chunk `0x0A07DA` (`0x0A07DA..0x0A084F`, cull box `0x0A2A2A`):
    - It adds the accelerations `+0x7C`/`+0x80` to the velocities and runs the
      terrain-collision entry.
    - It despawns on a terrain hit (`+0x13` bit 7) or when its box is off screen. Otherwise
      it steps the animation.
    - Whenever `+0x84 - 0x40` borrows, it allocates a drifting particle `0x0D6068`
      (`0x0022E4`, D0 = `0x0E`; `+0x6C` copied on success) and places it on the chunk
      (`0x0036A0`, zero offsets).
    - When no slot is free, the allocator returns the scratch object `0x1015E4`. The
      original still runs `0x0036A0` on it, and so does the translation.
    - Results: 11 Mission 1 dispatches (7 of them spawning a particle) matched complete work
      RAM.
  - Results:
    - Attract: 46 dispatches (`0x00535E`, `0x005E6C`, `0x00603C`).
    - Mission 1: 72 dispatches (23 / 12 / 7 / 30 for `0x00535E` / `0x005A48` / `0x005E6C` /
      `0x00603C`).
    - All matched complete work RAM, and none was declined. `0x005404` ran in neither capture,
      so its attack step has no reference check yet.
- Ambient effects (`run_ambient_effect_actor_in_work_ram`, `is_ambient_effect_actor_handler`).
  - Parent-linked effect `0x0A063C` (`0x0A063C..0x0A0687`, check `0x0A069E`):
    - When the parent's (`+0x0C`) byte `+0x78` differs from its own, the subtree despawns
      (`0x0A0680` → `0x0023D4`).
    - Otherwise, with `+0x84` set, `+0x2C = (+0x82 << 16)` is rebased from the default parent
      `0x10E76A` into its own parent `+0x38` (`0x002F5A`; only D1 is live).
    - Motion then refreshes and the animation steps. When it ends, the state becomes
      `0x0A0680`.
  - Auto-animated scenery `0x053D10`/`0x053D5A`/`0x053DEA` (`0x053D10..0x053E01`). `+0x76`
    selects the flag `0x105C3F` or `0x105C3E`.
    - `0x053D10` clears the flag and starts `0x054384`/`0x054424`.
    - `0x053D5A` with the flag clear: it sets the animation speed `+0x26 = 0x200 / speed`,
      where speed is the LSPC auto-animation speed (`0x000D92`). It then refreshes motion and
      steps the animation.
    - `0x053D5A` with the flag set: it clears it, sets `+0x26 = 0x100` and plays
      `0x0543B2`/`0x054452` under `0x053DEA`, which returns to `0x053D10` when it ends.
    - Speed 0 (auto-animation disabled) is a divide-by-zero trap in the original and is
      rejected.
  - Decelerating effect `0x0CE49E`/`0x0CE4C4` (`0x0CE49E..0x0CE56B`):
    - While `+0x77` is clear, the timer `+0x74` counts down to the fade state `0x0CE4C4`
      (`+0x14` bit 3, 4 frames, then despawn).
    - Each axis adds its acceleration (`+0x6C` → `+0x30`, `+0x70` → `+0x34`). It clears both
      words when the new velocity has the acceleration's sign (≥ 0 for a non-negative
      acceleration, < 0 for a negative one).
    - An actor at rest that is neither held (`+0x77`) nor already fading enters the fade
      state in the same frame (the `0x0CE548` loop runs at most twice).
    - Motion then advances (`0x002F46`) and the animation steps. With `+0x76` set, its end
      despawns the actor.
  - Results:
    - Attract: 40 dispatches (`0x0CE49E`).
    - Mission 1: 113 dispatches (`0x053D10` ×3, `0x053D5A` ×22, `0x053DEA` ×37, `0x0A063C`
      ×25, `0x0A0680` ×6, `0x0CE49E` ×20).
    - All matched complete work RAM, and none was declined. `0x0CE4C4` (the fade) occurs in
      neither capture and is covered by unit tests only.
- In-place terrain probe `0x099D0E` (`run_terrain_probe_entry_in_work_ram`,
  `0x099D0E..0x099D4F`):
  - It is the terrain-collision entry with zero motion (D2 = D3 = 0).
  - Unlike `0x099D6A`, it leaves `+0x13` bits 3/4 alone, and it saves `+0x30`/`+0x34` and
    restores them after the status commit.
  - The scratch configuration matches `0x099D6A` (`0x10C35B = 0`, `0x10C356 = 0`,
    `0x10C35A` from `+0x13` bit 5).
  - Walking and dying actors use it to stay settled on the ground.
- Enemy fall and death family (`run_enemy_fall_actor_in_work_ram`, `0x041C86..0x042213`):
  - Every state ends in the shared tail `0x041C86`. It switches to the despawn `0x04209E` when
    `+0x3C < -0x60` (signed), or when the box `0x042A2E` is off screen and moving away
    (`0x0030B2`).
  - `0x041D12`, `0x041D70`, `0x041F08`, `0x041F48`: in-place probe and animation; the
    animation's end switches to `0x04209E`.
  - `0x041E22` and `0x041EAC`: terrain entry, `+0x34 += +0x70`, animation. Landing (`+0x13`
    bit 6) switches to `0x041E4A` or `0x041ED4` respectively.
  - `0x041E4A` sets a bounce (`+0x34 = 0x2AAAA`, `+0x70 = 0xFFFF1C72`, `+0x30 = ±0x20000` by
    facing) and an animation chosen by `+0x94` bit 0, then continues as `0x041EAC`.
  - `0x041ED4` picks its animation by `+0x94` bit 0, then continues as `0x041F08`.
  - Thrown bomb `0x042158`:
    - It runs the terrain entry and adds `+0x70` to `+0x34`. Once falling at Y ≥ `0x1D0`,
      `+0x34` is cleared.
    - It steps the animation. Landing sets the blast `0x0421D2` for the next frame: palette slots
      released, `0x3FE` taken, script `0x0436B4`, then the `0x0421FC` tick.
    - It attacks with the box `0x0429FE` (no-hit result only; a non-zero D0 switches to
      `0x0420A6`).
    - It cycles its colour: `+0x12 = [+0x17 + (+0x92 & 3)]`, with `+0x92` counting 0, 1, 2.
  - `0x0421FC` refreshes motion and animates; the animation's end switches to `0x0420A6`.
  - `0x04209E` despawns the actor itself and `0x0420A6` its whole subtree.
  - Results: 157 Mission 1 dispatches matched complete work RAM and the resume A6
    (`replay_20261213_211848_119897`):
    - `0x041D12` ×18, `0x041D70` ×8, `0x041E22` ×18, `0x041E4A` ×8, `0x041EAC` ×5, `0x041ED4` ×7,
      `0x041F08` ×5, `0x041F48` ×5;
    - `0x04209E` ×20, `0x0420A6` ×1, `0x042158` ×11, `0x0421FC` ×20;
    - in the same run, the bouncing object `0x00B976` ×27 and `0x053BDA` ×4.
    - `0x00B976` declined 2 samples (untranslated paths).
    - The `0x041ED4` and `0x0421FC` samples first declined on the animation call-out (opcode
      `0x14`); they match since the VM gained the `0x042886` callback.
- Bound prisoner states (part of `run_small_effect_actor_in_work_ram`; cull `0x00BB0E` with box
  `0x00C23A`):
  - Both states start with the in-place terrain probe (`0x099D0E`).
  - The release check (`0x09063E`) looks up the category count of `+0x7B` at `0x10C32E`; any
    category of 9 or above counts as 0.
  - Release rule: with `+0x91` clear, an empty category releases the prisoner (`0x00B164`);
    with `+0x91` set, release also needs `+0x5E` bit 7.
  - Wait `0x00AFE6` (`0x00AFE6..0x00B047`): animate; the timer `+0x86` reaching zero switches
    to `0x00B048`, and the release check can override that.
  - Release `0x00B048`/`0x00B066` (`0x00B048..0x00B145`):
    - `0x00B048` clears `+0x50`, starts animation `0x00C2AC` and continues as `0x00B066`.
    - With `+0x5E` bit 0 set:
      - `+0x91` clear: set `0x105BCE` and clear the bit.
      - `+0x91` set: once per actor (bit 1), set `0x105BCE`. Unless `+0x72` is `0xFFFF`, it also
        starts an event script `0x0906D6` (`0x0022E4`, D0 = `0x1D`) whose `+0x6C` comes from
        the P1 table `0x0F9C08[+0x72]`.
    - At the animation's end it frees (`0x00B164`) or waits again (`0x00AFC2`), by the same
      rule.
  - Each state ends with the cull: off screen and moving away despawns.
  - Results: 102 dispatches matched (`0x00AFE6` ×54, `0x00B048` ×21, `0x00B066` ×27;
    `replay_20261213_212504_117243`); 1 `0x00B066` sample declined.
- Projectile spawn entries (`0x00480A..0x00492B`, ahead of the common tail `0x00492C`):
  - The five entries differ only in sound, sound throttle, `+0x78`, animation and palette:

    | Entry | Sound | `+0x78` | Animation | Palette |
    | :--- | :--- | :--- | :--- | :--- |
    | `0x00480A` | `0x10F7` | `0x7E90` | `0x003AA0` | `0x0202` |
    | `0x004846` | throttled `0x10F4` | `0x3A3A` | `0x0039FA` | `0x0202` |
    | `0x00487E` | `0x108C` | `0x7E90` | `0x003DB8` | `0x03D6` |
    | `0x0048BA` | throttled `0x10F4` | `0x7E90` | `0x003DB8` | `0x0202` |
    | `0x0048F4` | `0x10F7` | `0x7E90` | `0x003B28` | `0x0202` |

  - The throttle `0x0047EC` skips the request when the frame counter `0x10000E` is 1 to 12
    frames past `0x105B0C`. Otherwise it stores the counter there and requests the sound.
  - Results: `0x0048BA` ×19 and `0x0048F4` ×35 matched (`replay_20261213_212938_468063`).
    7 + 1 samples declined, where the body reached the untranslated hit path.
  - Hit path results (`replay_20261213_215331_424841`, every 5th dispatch):
    - 468 dispatches pass: `0x0049DC` 353, `0x004FC2` 36, `0x042158` 79.
    - Among them, 19 projectile hits spawned an impact and despawned; 17 of those awarded a
      score.
    - Declines: 106 water queries with dynamic terrain, 5 collision-entry rejections, and 1
      `0x042158`. No ricochet was sampled.
  - The debris attack `0x005432`, the attack-list effect `0x004FC2` and the bomb `0x042158`
    now accept hits as well. They ignore D0, apart from the bomb's class switch, and apply the
    score hand-offs.
  - Earlier: `0x00487E` ×25, `0x004FC2` ×50 and `0x053C18` ×21 matched
    (`replay_20261213_211337_000875`; 1 `0x00487E` decline on the hit path).
- Emitter family (`0x01ED9C..0x01F1E5`, `0x01F32A..0x01F341`):
  - Every state ends with the cull `0x01ED9C`: box `0x01FABA`, off screen and moving away
    despawns the subtree (`0x0023D4`).
  - Emitter `0x01EFBC`:
    - refresh, depth follow-up (`0x003094`), animate;
    - `+0x7A` reloads to `0x20` at zero, otherwise counts down.
  - Idle part `0x01F32A`: the emitter's steps without the timer.
  - Spout `0x01F060`:
    1. Refresh and register its hurtboxes (`0x078186`).
    2. With the hit carry: it spawns a drop when `+0x7C × 8` equals the parent's `+0x7A`, then
       clears `+0x58`. A drop is `0x0022E4`, D0 = `0x1D`, handler `0x01F174`, placed by
       `0x002FFA` at X offset `(rng & 7) − 4`.
    3. When its own `+0x7A` is zero, it spawns a drop and reloads `+0x7A = 0x20` if a player is
       near (`0x01F0FA`). Otherwise `+0x7A` counts down.
    - Near (`0x01F0FA`) means: slot 0, then slot 1, is in box `0x020374` (`0x0037D2`) and alive
      and unhidden (`0x003282`), and `0x0D4320` returns vehicle kind 0. The original passes
      D0 = 0 to `0x0D4320` for both slots.
  - Drop `0x01F1CA`: advance motion (`0x002F46`), animate; the animation's end despawns the
    drop itself (`0x0023B0`).
  - Results: 94 dispatches matched (`0x01EFBC` ×35, `0x01F060` ×43, `0x01F1CA` ×4, `0x01F32A` ×12;
    `replay_20261213_212938_468063`).
- Structure states (part of `run_attached_part_actor_in_work_ram`):
  - Idle states `0x0C1616..0x0C166D`, which only refresh motion (`0x0C164E`) while waiting:
    - `0x0C1616` counts the byte `+0x8A` down. When it goes negative, it sets `+0x5F = 0xFF`,
      clears `+0x90` and continues as `0x0C162E`.
    - `0x0C162E` and `0x0C1646`: while `+0x5E` is set, `0x0C162E` moves to `0x0C1646` once
      `+0x90 == 7`.
    - A clear `+0x5E` starts the countdown `0x0C1656`: `+0x14` bit 7 is set, `+0x8A = 0x1E`, and
      the state becomes `0x0C1668`.
  - Countdowns `0x0C1668`, `0x0C16B0` and `0x0C16F8` count `+0x8A` down with `subq.b`. Their borrows now
    execute the structure break-up transitions (`0x0C166E` control inhibit + alert `0x10640F` + nop camera hooks
    `0x0C1752` + burst `0x0C147A` + sound `0x1026`, `0x0C16B6` screen flash `0x0C1D0A` + shake `0x09B132` +
    burst `0x0C14CC` + `+0x91 = 0xFF`, and `0x0C1700` via `0x0C1D6E` -> `0x053662` waiting on `0x05368A` spawn
    before releasing camera/inhibit state into `0x0C1744`), with `0x0C17C0` countdown zero running the part
    launch transition (`0x0C17D6..0x0C1864` into `0x0C182A`).
  - `0x0C1744` counts `+0x8A` down with `bpl`; going negative despawns the subtree.
  - `0x0C1A3A` refreshes and animates.
  - `0x0C1BD8` despawns itself when its parent has `+0x14` bit 7 set or a non-zero `+0x8B`;
    otherwise it refreshes and animates.
  - Cycle part `0x0C1A62` / `0x0C1A9C` (`0x0C1A62..0x0C1AE1`):
    - `0x0C1A62` counts `+0x70` down. Going negative loads `+0x7C` from `+0x78` and switches to
      `0x0C1A9C`.
    - `0x0C1A9C` counts `+0x7C` down. Going negative increments `+0x82`, decrements `+0x7A`
      (zero switches to `0x0C1A48`, not translated) and reloads `+0x7C` from `+0x76`.
    - Both register their hurtboxes (`0x078186`; the carry clears `+0x58`), refresh and animate.
    - With `+0x14` bit 7 set, both take the break-up path `0x0C1AE2`, which is not translated.
  - Results: 118 dispatches matched (`replay_20261213_213250_900407`):
    - `0x0C1616` ×20, `0x0C162E` ×1, `0x0C1646` ×16, `0x0C1668` ×29, `0x0C16B0` ×20;
    - `0x0C1A3A` ×8, `0x0C1A62` ×12, `0x0C1A9C` ×8, `0x0C1BD8` ×4.
    - 1 `0x0C1668` sample declined on the transition.
    - `0x0C16F8` and `0x0C1744` were not sampled; their paths share the countdown code.
- Linked chain (part of `run_attached_part_actor_in_work_ram`, `0x0A0074..0x0A022D`):
  - Every state ends with `0x0A0218`: when the link `+0x6C` has `+0x14` bit 7 set, the actor
    despawns itself.
  - `0x0A0074` refreshes motion; the link's `+0x98` bit 3 switches it to `0x0A0092`.
  - `0x0A0122` and `0x0A0174` refresh, animate and count `+0x7C` down:
    - `0x0A0122` reloads `+0x7C = 0x1E` on the borrow and calls the spawn `0x0A0E74`, which is not
      translated (declined).
    - `0x0A0174` switches to `0x0A0192` on the borrow.
  - `0x0A01A8` refreshes and animates; the animation's end switches to `0x0A01C2`.
  - `0x0A0200` returns to `0x0A005E` once the link's `+0x98` bit 5 is clear.
  - Results: 37 dispatches matched (`0x0A0074` ×18, `0x0A0122` ×15, `0x0A0174` ×4;
    `replay_20261213_213250_900407`). `0x0A01A8` and `0x0A0200` were not sampled.
- Grounded collision on work RAM (`run_grounded_collision_entry_in_work_ram`, `0x099EE2..0x099FDB`):
  - It is the third mode of the entry adapter, beside the airborne entry `0x099D6A` and the
    probe `0x099D0E`.
  - Set-up: bounds off (`0x09745E`: `0x10C35F = 0x10C35C = 0`), then `0x10C356 = 0`,
    `0x10C35B = 0xFF`, and `0x10C35A` from `+0x13` bit 5.
  - The verified `drive_multi_grounded_status` composition then runs, for both built-in grids
    and the dynamic records:
    - the surface scan `0x098664` from `+0x28/+0x2C`, with the initial flags word `0x10C366`;
    - the mask table `0x099E9A` and the P2 `0x1E0522` projection of `+0x60`;
    - the `+0x13` bits 3/4 that drop blocked motion;
    - the shared driver `0x099E04`.
  - The commit matches the airborne entry: status, `+0x6A`, refresh `0x002ED6`, follow-up
    `0x003094`.
  - The phase adjustment `0x099FB0` then nudges `+0x40` on surface kind 6.
  - Unsupported scan, solver or dynamic paths return `nullopt` and leave RAM untouched.
- Ladder climb in original order (`climb_actor_ladder_in_work_ram`, `0x0874D8..0x08755D`):
  - Steps: follow-up, ladder lookup by id in the read buffer, stage rebase (`0x002F5A`, five
    MOVEM longs), slant snap of `+0x30`, collision entry `0x099D6A`.
  - Only then does it compute the height left above the post-collision `+0x40`; `0xFFFF` means
    above the top.
  - A missing ladder runs the probe `0x099D0E` and returns `0x8000`.
  - The older `track_actor_ladder_climb_in_work_ram` measured the height before the collision
    and left the collision to its caller.
- Freed prisoner (POW) family (`run_pow_actor_in_work_ram`, `0x049936..0x049981`,
  `0x0499E6..0x04A0D9`, `0x04A2EC..0x04A333`, `0x04A36A..0x04A40D`):
  - Walking is `0x04A5C4`: the grounded entry when `+0x13` bit 6 is set; otherwise the heavy
    gravity entry `0x099D62`, then the follow-up `0x003094`, then a stop on landing.
  - Tied states:
    - wait and struggle (`0x049936`, `0x049A56`) until a hit registers through `0x078186`;
    - break free (`0x04996A`, `0x049A90`), which spawns the rope piece `0x04A2EC`;
    - drop (`0x049A1C`).
  - Release `0x049ACC` / `0x049AF4`:
    - frees the palette slots (`0x08617C`) and allocates `0x0381` and `0x03FA`;
    - sets `+0x12 = +0x17` and `+0x50 = 0x04A654`;
    - sets the walk timer `+0x76` (`0x0F`, or `0x7FFF` with a forced direction in `+0x6C`).
  - Walk `0x049B62`:
    - walks at `±0x18000` by facing; with `+0x82` bit 0 set it holds in place with the probe
      instead;
    - turns (`0x049C36`) at a wall or when the timer borrows;
    - falls (`0x049BEA` / `0x049C10`) off ledges;
    - enters ladders found by `0x0873F2`: up `0x049E82`, down `0x049FE6`.
  - Ladder states use the original-order climb:
    - up: `0x049E9E`, `0x049EDE`, then the top hop `0x049F24` to `0x049FBE`;
    - down: `0x04A002`, `0x04A03E`, `0x04A096`.
  - Rescue check `0x04A0AE` / `0x04A4E0`:
    - It is skipped while `0x10C31D` is set.
    - A player qualifies when targetable (`0x0032A8`), without `+0x14` bit 7, and inside the box
      `0x04A6E8` (`0x0033A2`). Player 2 wins when its X is at least player 1's.
    - A rescue stores the player in `+0x7F` and switches to `0x049C6E`.
  - Rescue `0x049C6E`:
    - requests sound `0x113A`;
    - counts the rescue (`0x04A446`: word `0x105BDA` / `0x105BDE`, and byte `0x105BDD` /
      `0x105BE1` when `+0x72 == -2`);
    - runs a few steps away (`0x049CEC`), salutes toward the player (`0x049D20` / `0x049D68`),
      hands over the gift (`0x049D80` / `0x049DCE`), and leaves (`0x049E0E`, `0x049E32`,
      `0x049E50`, `0x049E62`).
    - The grenadier's lost-target tail can enter the same gift sequence at `0x049DAE` or
      `0x049DB4` (P1 `0x049DAE..0x049DCD`). The former toggles facing, the latter leaves it
      alone; both initialize animation `0x04AEFE`, clear `+0x60` and immediately run `0x049DCE`.
      These entries inherit the walk, animation and cull preconditions of the POW handler. Their
      separate entry behavior is synthetic-tested; a direct MAME dispatch comparison is still needed.
      A silent replay of the captured live inputs passed the former stop at display period 2409 and
      ran to period 4899, where the unrelated high-score draw path at `0x0CBF5A` declined.
    - For `+0x72 == -2` and a targetable player, `0x049DFE` sets `+0x72 = -1` and jumps to the item
      handover entry `0x0484B0..0x0484BB`, which stores the player address at `+0x74`, sets the next
      handler to `0x0484BC` and returns directly without the POW cull tail. The entry requires valid actor
      and player addresses. The next handler `0x0484BC..0x0484C9` copies player `+0x5B`, clears actor
      `+0x6C`, and falls into the existing grenadier state `0x0484CA`. It requires a valid player address
      and the existing grenadier routine's terrain, animation and ROM preconditions. Synthetic tests cover
      the handover entry and rejection of an invalid player address in the subsequent handler. The
      handover and following setup also matched the recorded chained frames, excluding the established
      stack and terrain scratch regions.
  - Rope pieces:
    - `0x04A31C` refreshes and animates until `0x04A0DA`.
    - `0x04A36A` draws the parent's `+0x76` sprite (`0x0808E0`), switches to `0x04A3B8` when the
      parent's `+0x58` is set, and despawns when the parent is gone (`0x0022C2`).
    - `0x04A3B8` / `0x04A3F6` animate until they despawn themselves.
  - Every state ends with the static cull `0x04A0C4` (box `0x04A6D8`, then `0x04A0DA`).
  - The spawner `0x049982` and the rope set-up `0x04A334` are not translated.
  - The animation VM runs three more opcode `0x14` callbacks for this family:
    - `0x0031E2` toggles the facing (`+0x13` bit 0);
    - `0x0031EA` toggles the vertical flip (`+0x13` bit 1);
    - `0x04A606` raises the actor by `0x24` (`+0x2C`) and refreshes its motion (`0x002ED6`).
  - For `0x04A606` the animation tick passes the VM a read-only snapshot of the motion parent
    (`+0x38`: world X/Y and carry) and of the clock `0x105B0A`. A parent that overlaps the
    actor gives no snapshot, and the callback then declines.
  - Results (`replay_20261213_214449_467260`): 232 pass, no declines and no mismatches, across
    27 handlers:
    - tied: `0x049936` 5, `0x049954` 4, `0x04996A` 2, `0x0499E6` 5, `0x049A1C` 33,
      `0x049A56` 11, `0x049A90` 10;
    - freed and walking: `0x049ACC` 7, `0x049B36` 15, `0x049B62` 14, `0x049BEA` 2,
      `0x049C10` 3, `0x049C36` 13, `0x049C50` 13;
    - rescued: `0x049C6E` 5, `0x049CEC` 15, `0x049D20` 4, `0x049D68` 11, `0x049D80` 5,
      `0x049DCE` 10, `0x049E0E` 4, `0x049E32` 7;
    - ladder down: `0x04A002` 15, `0x04A096` 3;
    - rope: `0x04A36A` 13, `0x04A3B8` 2, `0x04A3F6` 1.
  - These samples also verify the grounded entry `0x099EE2` on work RAM.
  - The ladder-up states were not sampled.
- Trivial handlers (`trivial_actor_kind`), each an exact byte match of a whole body:
  - refresh, animate, despawn at the end (`0x002ED6`, `0x002A4E`, `bcc`, `jmp 0x0023B0`):
    `0x008476`, `0x08C024`, `0x0A08C6`, `0x0D0520`, `0x05DF30`, `0x073C94`;
  - refresh and animate: `0x0C553E`, `0x00A2F6`;
  - advance (`0x002F46`), animate, despawn at the end: `0x0A091E`;
  - a bare `rts`: `0x052904`, `0x00A2B0`.
  - Results (`replay_20261213_220937_270372`): 288 pass, no declines:
    - `0x008476` 49, `0x00A2B0` 40, `0x00A2F6` 40, `0x052904` 46;
    - `0x08C024` 19, `0x0A08C6` 19, `0x0A091E` 40, `0x0C553E` 35.
    - `0x0D0520`, `0x05DF30` and `0x073C94` were not sampled.
- Small self-contained handlers (`is_simple_tick_actor_handler`, in the small-effect runner):
  - `0x0CA6E2` falling piece: `+0x34 -= 0xA000`, advance (`0x002F46`), animate; the moving-away
    cull `0x0030B2` with box `0x0CA684` despawns it.
  - `0x0691F0` drifting mote:
    - `+0x6C = (+0x6C + 1) & 7`. At zero, `0x06921A` draws two P2 RNG words. The first `& 0xFFF`
      is the speed, and the second's bit 0 picks the side: `+0x32` = speed with `+0x30 = 0`, or
      `+0x32` = −speed with `+0x30 = 0xFFFF`.
    - Then it advances, animates, and despawns at the end.
  - `0x03B974`: refresh and animate. The end, or the static cull `0x003170` with box
    `0x03C3B6`, returns it to `0x03B710`.
  - `0x053FFE`: refresh, follow-up `0x003094`, animate. The moving-away cull with box `0x0541A2`
    hands it to `0x053BDA`.
  - `0x0966CC`:
    - selects the front layer (`0x08091C`);
    - copies the parent's screen `+0x3C/+0x40` words;
    - animates and despawns at the end.
  - Critter states sharing the emitter cull `0x01ED9C` (box `0x01FABA`, subtree despawn):
    - each starts with refresh and follow-up;
    - `0x01E1FC` animates; at the end, `0x01E3FA` picks the next state from the table
      `0x01FAC2` by `rng & 3`;
    - `0x01E25C` adds the velocity to the position (`0x01ED08`), animates, and goes to
      `0x01E176` at the end;
    - `0x01E080` (falling) and `0x01E0F2` (rising):
      - add the velocity, then add the acceleration words `+0x82/+0x84 << 8` (`0x01ED36`),
        and animate;
      - on reaching the limit (`+0x40 ≥ 0x1D0`, or `< 0x160`), switch to `0x01E0C2` /
        `0x01E050` and skip the cull;
      - otherwise count `+0x72` down and switch when it reaches zero.
  - `0x06FF88` counts `+0x70` down. Going negative (the next-state set-up `0x06FF92`) is not
    translated and declines.
  - `0x0C182A` fading piece:
    - despawns when `+0x1D == 0xFF`;
    - otherwise `+0x1C += 5` (saturating at `0xFF`), `+0x1D = +0x1C`, `+0x34 -= 0x5000`;
    - then advances and animates.
  - `0x06B68C` attached flash:
    - refreshes, and despawns when the parent's `+0x83` is set;
    - adds the parent's byte `+0x80` to `+0x40` and takes the parent's `+0x1E` minus 1;
    - animates; at the end it clears the parent's `+0x82` and despawns.
  - `0x09F5B6` / `0x09F5DE` refresh and count `+0x94` down. When it goes negative, the first
    hands over to `0x09F5CC` and the second despawns its subtree.
  - Results:
    - `replay_20261213_221350_340934`: 460 pass:
      - `0x01E080` 101, `0x01E0F2` 79, `0x01E1FC` 60, `0x01E25C` 40;
      - `0x05DF30` 20, `0x0691F0` 52, `0x06FF88` 31, `0x0966CC` 21, `0x0CA6E2` 56.
    - `replay_20261213_221814_172916`: 160 more: `0x053FFE` 77, `0x06B68C` 9, `0x0C182A` 74.
- Join prompt HUD `0x099062` (`run_join_prompt_hud_actor_in_work_ram`, P1 `0x099062..0x09912F`,
  `0x0997A8..0x0997FF`). It runs for a player slot that is not playing (`+0x6C`):
  - Join state: `0x000B64` with `D0 = 0` maps `0x10FDB6 + slot` through the table `0x000B54`.
    State 1 (`0x099128`, the player joins) declines; states 2 and 3 are not reachable with `D0 = 0`.
  - While `0x10C51F` is clear, it only sets `+0x84 = 0` and `+0x8B = 0`.
  - Otherwise the slot's bit in `0x10F003` decides:
    - clear (`0x0997B0`): `+0x8B = 0xFF`, and the blink draws "PLEASE WAIT";
    - set: the credit check `0x00252E` stores "has a credit" in `+0x83`. When it changes, both
      blink counters (`0x10C518`) restart. The blink draws "PRESS START" with a credit, otherwise
      "INSERT COIN" (MVS) or " GAME OVER " (AES).
  - Blink `0x098F58`:
    - the counter `0x10C518 + slot` increments;
    - it draws when the old value `& 0x3F` is 0 and erases at `0x30`;
    - the erase `0x098FAA` clears `+0x84` and fills 11 × 2 cells with `0x0320` (`0x078B4A`).
  - The text goes through `0x078E92` with the renderer `0x0798FE`:
    - the escapes `\c a` and `\p 4` select the tall-glyph path (`D1.b = 0x61`);
    - each character writes two cells, `0x4A00 | ((c & 0xF0) * 2 + (c & 0xF))` and that tile + `0x10`
      one row below;
    - there is no `0x8200` write.
  - The prompt sits at `+0x72` plus `0x20` (slot 0) or `0x80` (slot 1).
  - On MVS, `0x00252E` requests two single credits through BIOS `CREDIT_CHECK`. For shared
    credits (`0x100002 = 0`), pools of zero, one and two or more at `0xD00034` leave
    `00 00 00 00`, `01 00 00 00` and `01 01 00 00` at `0x10FDB0`, respectively. During
    play (`0x100088 = 2`) both slots read the first reply. The split-credit path is synthetic.
    AES reads `0x100004` (`+ slot` when `0x100002` is set).
  - Results:
    - `replay_20261213_221814_172916`: 86 pass;
    - dense `replay_20261213_222650_192026`: 330 pass, with 364 LSPC register writes from draw
      and erase frames.
- Vehicle cannon `0x073972` (P1 `0x073972..0x073BB7`):
  - Checks:
    - The parent `+0x0C` must be live and not dying (`+0x14` bit 7). Otherwise, or when the mount
      word at `+0x6C` is `0x8000`, it goes to the fall-off state `0x073BB8`, which is not translated
      and declines.
    - A mount word of `0x8080` ends the frame.
  - `+0x82` shifts right by 1.
  - The rider slot comes from `0x0D43FC`: player object `0x101494` or `0x10153C` live, vehicle id
    `0x10E882` / `0x10E8A6` equal to `+0x0E`, and the riding flag `0x10E89E` / `0x10E8C2` set.
  - Without a rider it clears `+0x74/+0x75/+0x76`.
  - With a rider:
    - `+0x5B = 1 << slot`; the angle byte goes to `0x10E89C` / `0x10E8C0` (`0x0D4454`).
    - It reads the input word `0x10E7D6` / `0x10E7DC` (`0x09F192`). Bit 4 loads the burst
      (`+0x74 = +0x72` when idle, `+0x75 = +0x73`).
    - The target angle comes from the stick nibble through the table `0x0738E0[+0x70]`; a negative
      entry keeps the current angle. A new target resets the step words `+0x7C = 0x800`,
      `+0x7E = 0`.
    - Turning `0x073A44`:
      - the direction flag `+0x77` follows the sign of the remaining turn, toggling at exactly
        `0x8000`;
      - `+0x7A` moves by `+0x7C + +0x7E` and clamps on overshoot;
      - the step words then ease toward `0xFA00` (asr 2) and `0x3000` (asr 4).
    - Firing: when `+0x75` is set and `+0x74` borrows:
      - `+0x75` decrements, `+0x76 = 0xFF`, `+0x74 += +0x71`;
      - the bullet `0x00487E` is allocated under `0x1013EC` (`0x002344`) and gets `+0x5B`;
      - repeated shots at one angle fan out −2/0/+2 through `+0x78`; `+0x79` keeps the last angle;
      - the muzzle offset is P2 polar `0x2E0506` with `0x1C0000` at the angle;
      - the child placement sweep `0x09A2C4` (`place_child_by_terrain_sweep_in_work_ram`, motion
        driver `0x0982E2`) places the bullet;
      - when the sweep reports a hit (`D6 & 0x15`) and `+0x82` is clear, `+0x82 = 0xFF` and a spark
        `0x073C70` is allocated (`0x0022E4`, `D0 = 0x2C`) and placed at the integer stop point
        (`0x002EAA`).
  - Common tail `0x073B76`:
    - `+0x84` = `(angle asr 3)` rounded by the shifted-out bit, `& 0x1F`;
    - copies the parent's depth `+0x1E`;
    - sets the integer `+0x28/+0x2C` from the mount offset bytes;
    - refreshes and animates.
- Player `0x101494` / `0x10153C` (`run_player_actor_in_work_ram`, `is_player_actor_handler`):
  - Runs on a scratch copy. Every translated lower-body state ends in the post-frame `0x094A30`
    (`run_player_post_frame_in_work_ram`). Any untranslated path declines and leaves RAM unchanged.
  - Lower-body states (a state loop, since the ROM falls through from entries into ticks):
    - `0x09482E` ride: seat position from `0x10E882` / `0x10E8A6` (`0x0D3E60`); `+0x98` bit 7. With
      `0x10C322` set the rider leaps off (`0x0949B4`); the ejection `0x0948FA` declines.
    - `0x093966` stand:
      - airborne → `0x094074`; walk input (bits 2/3) → `0x0941B4`; jump (bit 5) → `0x093FC2`;
      - crouch (bit 1) enters `0x093BBE`; on a slope with an enemy in reach, firing enters melee `0x093B08`;
      - grounded collision `0x099EEC`;
      - only while `+0x98` bit 5 is set (`0x0939B8`):
        - the `0x10C31C` stop check through `0x08FBD0`, which shifts the D0 word left by `0x099EEC`;
        - the ledge probe `0x09A11C` (declines);
        - the idle counter `+0x94` with P2 RNG fidgets (`0x091594`, `0x091554`) and the
          stage-kind fidgets (`0x08FD3E`, `0x0915D4`, `0x091614`);
      - the animation's end → `0x09390A`.
    - Stops and landing:
      - stops `0x093832` / `0x093848` / `0x093864` and the shared setup `0x0938D8`;
      - landed `0x09387E` (the form-2 spawn `0x096464` declines), stopping `0x0938AE`;
      - recovery `0x0938FA`: input `0x51` settles at once, otherwise the stand body runs;
      - settle `0x09390A` / `0x09393C`.
    - Running:
      - start `0x0941B4` (speed `0x280`, `+0x7E = 0x3F`);
      - tick `0x0941E0`: `+0x84` saturates; `+0x7E` asr 1; ±`0x30000` (`0x20000` in form 2) into
        `+0x60`; then `0x099EEC`.
      - turn `0x09409E` / `0x094100` (the knife turn `0x094140` declines).
    - Jump and fall:
      - jumps `0x093FB0` / `0x093FC2` (`+0x34 = 0xA9000`); fall `0x094074`;
      - airborne `0x093FEA`:
        - `+0x34` eases toward `0xFFEA0000` (asr 5);
        - `+0x30` eases toward ±`0x40000` (asr 2), or to 0 (asr 5);
        - the wrapper `0x092BD6` with `0x099D74`;
        - `+0x76` from `+0x34`'s high word ≥ −1;
        - landing → `0x09387E`.
  - Collision entries: `run_bounded_grounded_collision_entry_in_work_ram` (`0x099EEC`) and
    `run_bounded_airborne_collision_entry_in_work_ram` (`0x099D74`). Compared with the non-player
    entries, they add:
    - bounds on (`0x09746C`: `0x10C35C = 0`, `0x10C35F = 0xFF`, eight bound bytes from `0x10C314` /
      `0x10C318`), with the driver's `field_435f` and bounds enable matching;
    - the interaction scan `0x07844E` (object flags `+0x13`; grounded with `+0x30` temporarily
      `+0x60`; airborne D7 drives the `0x099D80` adjustment).
  - Upper body (`+0x7A`, a state loop):
    - `0x094EF0` none and the arm switch `0x094EA2`: table `0x090E44` blocks the request;
      re-entries go through `0x094F04` / `0x094F18` / `0x094F28` / `0x094F52` / `0x09502A`, the
      grip check `0x09505C` (`0x094FD0` gate, `0x091D54`) and `0x0950D2`.
    - Upper idle `0x09510A`:
      - fire (bit 4) → `0x0952B8`; throw (bit 6) and the aim changes decline;
      - the fidget `0x094FB6` through `+0x95` and P2 RNG;
      - the offset tick `0x094E4C`: `+0x70/+0x72` negated by flips, added to `+0x3C/+0x40/+0x44/+0x48`
        around the VM on `+0x86`. D7 equals the VM carry, so a null track declines.
    - Fire:
      - `0x0952B8`, `0x09550A` (weapon tables `0x0954E6`), `0x095360` / `0x095386`
        (`+0x74` refire/throw latches; grounded sets input word `+4` bit 1);
      - laser `0x095576` / `0x0955DA`;
      - heavy machine gun `0x095610` / `0x09568E`, aim changes `0x09571A` / `0x095728` /
        `0x095736` / `0x095744` → `0x09576E` / `0x09577A`;
      - back to idle via `0x094F86`.
      - The laser (`0x095576`) and heavy machine gun (`0x095610`) fire entries now route an enemy-in-reach
        flag to the existing knife state `0x0951F2`, as the original branches do. The form-2 weapon-3 path
        (`0x0953EE`) remains unsupported.
  - Animation callbacks: the VM now yields at an unmodelled opcode `0x14` callback
    (`PlayerAnimationVmState::yield_callbacks`). `tick_actor_animation_track_in_work_ram` commits
    the segment, runs the callback on work RAM, and resumes without the per-frame prologue.
    - `0x095954..0x0959F0`: a heavy machine gun shot `0x0048BA`:
      - angle fixed, or the jitter `((+0x93 mod 3) − 1) * 2` from `0x095940` plus `0xC0` / `0` / `0x40`;
      - `0x0928E2` (weapon 3 only; ammo `0x10C34C`, `0xFFFF` endless, unless `0x10F001` bit 3);
      - P2 polar `0xC0000`, then the sweep `0x09A2C4`.
    - `0x095CF2`: a handgun shot `0x0480A` (form 2) or `0x048F4`:
      - flip bits copied (`0x002F9C`);
      - muzzle offset from `0x095CB2` by aim class and form (angle `(class − 1) << 6`), or from
        `0x095CE2` when `+0x8E` is `0xFF`;
      - X mirrored with angle `0x80 − angle`; then the sweep.
    - P2 `0x1F23A6` (CPU `0x2F23A6`): in stage kind 2 only, spawns `0x2F23D8` at the payload words.
  - Post-frame `0x053606`: grounded on surface 8 of the grid `0x10C538` carrying `0x0531AE`, it
    redraws the cell under the player from the map `0x0531F6`:
    - window clip `0x096C10`;
    - then `draw_stage_layer_rect_with_descriptor_in_work_ram` (SCB1 tiles plus terrain bytes).
    - The LSPC writes are returned in `PlayerActorResult::lspc_writes`.
  - Results (player capture, 795 sampled dispatches): 781 matched complete work RAM, the resume A6
    and 236 LSPC register writes.
    - By handler: ride 311, airborne 145, running 142, stand 103, recovery 79, stop 1.
    - The 14 declines are untranslated paths: crouch, throw, knife, collision solver paths and
      upper states not yet translated.
    - Census: 79.6% of Mission 1 actor-frames are natively dispatchable.
- Mission 1 actor families in the attached-part runner (`run_attached_part_actor_in_work_ram`),
  each verified sample for sample against MAME work RAM with `tools/check_actor_dispatch.py`.
  Every path not listed declines with work RAM unchanged.
  - Shared fixes:
    - Hurtbox registration `0x078186` and the attack dispatch row masks `0x078032..0x078051`:
      - `bset Dn,Dn` takes the bit number mod 32, and rows reach 31.
      - `neg.w` / `add.w` then keep only the low word.
      - So a top row of 16 or more leaves no low mask, and a bottom row of 15 or more leaves an
        all-ones high mask.
      - Both used mod 16 before, which lost hits low on the screen.
    - The player collision entries became `run_bounded_grounded_collision_entry_in_work_ram`
      (`0x099EEC`) and `run_bounded_airborne_collision_entry_in_work_ram` (`0x099D74`).
      - For any other actor the bounds source is chosen by `0x0D43DE`:
        - `0x10C314` for vehicle record 0;
        - `0x10C318` for vehicle record 1;
        - P1 `0x08ED2C` otherwise.
  - Boss limbs `0x0A0398..0x0A05EF`:
    - Stage spawn lists `0x0A27EA..0x0A2802` and poses `0x0A280A..0x0A281A`.
    - `0x0A03A8` spawns part 5 while the parent's `+0x80 < 0xA0`.
    - The tail `0x0A0470`:
      - link `+0x14` bit 6 copied; bit 7 despawns the subtree;
      - `+0x7C` latch from lists `0x0A2A23` / `0x0A2A27`;
      - animation with `+0x13` bit 0 held clear;
      - attack `0x0A26FA`;
      - hurtboxes unless the parent's `+0x7A` side bit;
      - damage to the link's `+0x8E`;
      - the `+0x76` accumulator at `0x64` sets the `0x0A2A06` bit in the link's `+0x72`.
    - Part spawns `0x0A1322`: records `0x0A2752 + 10 * kind` (script, X/Y, pick `0x0A274E`,
      flags).
    - VM callbacks `0x0A145E..0x0A1687` (a pattern match covers the 16 palette stubs from `0x0A14B2`):
      - palettes;
      - link clears;
      - the hide / unhide pair (`0x0A2A23` / `0x0A2A26`);
      - parent counters;
      - link `+0x72` flags;
      - cell redraws from `0x0A2916` through `draw_stage_layer_rect_with_descriptor_in_work_ram`.
        Their LSPC writes are carried in `AttachedPartActorResult::lspc_writes`.
  - Boss projectiles:
    - homing spark `0x0A070A`: ease `|d| * 14 / 0x80 (+2)`; despawns when both words are 0;
    - shot `0x0A0DAE`: cull `0x0A2A32` and attack `0x0A2712`; a hit, an animation flag or a dying
      link moves it to `0x0A0E16`;
    - aiming turret `0x0A0A5A`: atan2 toward the nearest player, turning `+0x87` by 4 toward the
      aim, pose `0x0A0A84` on even steps.
  - Path script `0x010DEC..0x011047`, used by the path segment `0x0ACB1E`:
    - Opcodes:
      - heading;
      - travel / turn-travel against the progress long `+0x9C`;
      - wait;
      - jump;
      - stores below `+0xA8`;
      - sound;
      - end.
    - The call opcode 8 declines.
    - The segment `0x0ACB1E` speeds `+0xA0` up by `0x30` to `+0x74` and publishes its point and
      heading to the parent's trail `+0x74 + 4 * slot` / `+0x8E + slot`.
  - Item pickups `0x05DDB4` / `0x05DDDC`:
    - lifetime `+0x6E`;
    - physics callbacks `0x05D51E..0x05D68F`;
    - expiry kinds `0x05EF1C`;
    - the moving-away cull `0x05EFFE`.
    - A pickup overlap (`0x05DA6A`, box `0x05EFF6`) declines.
  - SV-001:
    - Empty tank `0x06ADA2`:
      - falls (gravity `0x5000`) or settles its hatch `+0x7A` to `0x380`;
      - pose `0x069BD4`;
      - cull `0x069B9C`;
      - a boarding candidate (`0x0D3F20`, sweep `0x092174`, box `0x069BB4`) declines.
    - Ridden states `0x06AEA2..0x06B277`:
      - idle, crouch (hatch `+0x7A`), crouched, drive `±0x30000` and jump `0x66666`;
      - air steering `±0x9555` to `±0x38000` under gravity `0x8312`;
      - animations from the table `+0x70` by `+0x74` (`0x06B6D2`);
      - collision `0x06BC80` / `0x06BC94` with `+0x89` = status 5.
    - Tail `0x06B4AA`:
      - hurtbox list `0x069B4C` by pose;
      - record health `0x0D4294` (`−0x10` per hit unless `+0x14` bit 6; heal from `+0x16`);
      - tread attack boxes `0x06BCAC` / `0x06BCBC`;
      - record claim `0x0D4070`; a lost rider moves to `0x06AD62`.
    - Cannon `0x06B6EE`:
      - shells `0x10C348 + slot`, at most 2 in flight;
      - `0x0923D8` launches `0x004D28` / `0x004D94`, placed by the sweep `0x09A2C4` (D0 = 0) at
        `(4, 4 + +0x80)`;
      - muzzle flash `0x06B64A`.
    - Tread dust callbacks `0x06B548` / `0x06B572`: the dust `0x0CE56C` gets the hull velocity
      `asr 5` and its negation (`0x0CE5EE`).
    - The Slug Attack (bit 7, `0x06B358`) and sinking in water (`0x06B278`) followed on 2026-12-25: see "Mission 1 Off the
      Recorded Path".
  - Grenadier `0x048638` / `0x048674` / `0x048718` (tail `0x0487C8`):
    - attack boxes `0x048BD2` (D0 ≠ 0) and `0x048BE2` (D0 = 5) pick the throw `0x048652` /
      `0x0486EA`;
    - X range `0x20..0x100` and edge `0..0x120` checks;
    - quarry retarget `0x049DB4` / `0x049DAE`;
    - static cull `0x048C02`.
  - Homing shard `0x07009A`:
    - velocity from the target delta (`<< 14`, or `mulu #0xC000` with clamps);
    - the shrink `+0x74` by `+0x78` within `0x30`;
    - palettes `0x0200` / `0x03AA`.
  - Debris arc `0x05E270` / `0x05E296`: gravity `0x3000`, step table `0x05EFA4` with the banks
    `0x05EF98`.
  - Centipede segment `0x0ACCAA..0x0ACDA1`:
    - follow the head's trail (`0x0ADFC6`: atan2 at `0x40000` beyond 4 px);
    - pose easing `0x0ADD4E` / `0x0ADD1E` (biased by −3 across the animation);
    - fire check `0x0AE130` / `0x0AE226`;
    - volley spawns `0x0ABF78`;
    - hurt `0x0AD294`;
    - cull `0x0AE4C8`.
    - Volley sizes come from the difficulty word `0x0207EA`:
      - D7 = both players active;
      - level = byte `0x10FD8B` when `0x100088` is 2, else 3;
      - the popcount (`0x0206C8`) of the header masked to the level;
      - word `table + 2 + ((steps − 1) * 2 + D7) * 8 + (+0x66 & 3) * 2`;
      - header mode 2 (`0x020862`): a row byte at `table + 2 + ((steps − 1) * 2 + D7) * 4 + (+0x66 & 3)`, then
        the word at `table + 2 + (row << 4) + popcount(header) * 8 + (rng & 0x0E)`.
  - Hiding rebel `0x00B19A`:
    - trigger `+0x7C` against the scroll X `0x10E7A0`;
    - waits, sets the hurtbox list `0x00C24E`, or throws `0x00B9F0` once;
    - otherwise counts frames unseen (`0x00BB90`, `0x0034F0`) and turns on the nearest player
      (`0x003400`: `0x00B3DA` within `0x18` px, else `0x00B2C2`).
  - Knocked-back body `0x0715B4` (slide, cull `0x071D8A`) and `0x071758` (drop): `+0x8C` /
    `+0x14` bit 3 blink-out.
  - Ambush controller `0x059910` and ambusher `0x0599E0`:
    - hits listed in `0x059838` alarm the controller;
    - phases 1 / 2 pop up the ambusher by its P1 record flag `+0x0A`;
    - cull `0x05981C`.
  - Centipede manager and head:
    - Manager `0x0AC960`:
      - resets the trail cursor `+0x93`;
      - with no segments left it clears its category (`0x090670`) and despawns;
      - fire gate `+0x97` / `+0x8C` / `+0x88`;
      - the `+0x98` bit pacer `+0x99` / `+0x9A`.
    - Head `0x0ACA08` → `0x0ACA58` → `0x0ACA6C` → `0x0ACABC` → path segment `0x0ACB1E`:
      - spawns its body `0x0ACB6E`;
      - aims at `(0xA0, 0x100 + 16 * lane)` (`0x0AD8F6`; a lane above `0x13` traps);
      - steers by atan2 + `+0x72 & 0x1F` at 1.5 × (distance << 11), easing 1/8 and 1/16
        (`0x0ADA70`);
      - pose band `0x0ADB5E`;
      - within 8 px (`0x0ADF12`) loads the path `0x0AE518` / `0x0AE524` and cruise speed
        `0x0F8206`.
    - Body wait `0x0ACC2A` mirrors the parent's facing until its `+0x5E` = 1 (`0x0ACC6E`).
    - Blast emitter `0x0AD1F0`: blasts `0x005066` scaled from `0x0AD26A`.
    - Shot `0x0AC0F8`:
      - attack box `0x0AE4E4`;
      - bursts `0x0AC884` on a flag;
      - cull `0x0AE4D0`.
  - Particle emitter `0x005F40` (`0x00617C`):
    - every record[1] frames it emits the record's particle (or a random pick of its list) at a
      random offset held in the integer words of `+0x30` / `+0x34`;
    - lifetime `+0x8C`.
  - Homing missile `0x0C2122` / `0x0C220E`:
    - launch: turns `+0x72` by 6 with pose and scale from `0x0C1EFE`;
    - arming (`0x0C217E`): HP `0x0F83DA`, speed, retarget delay and lifetime from difficulty tables
      chosen by the launcher's live cannons (`0x0C1D9A`);
    - flight: re-aims every `+0x80` frames (`0x06D818`), turns ±6 every eighth frame, P2 polar
      velocity;
    - a hit, a kill, a terrain stop, the lifetime or a destroyed launcher explode it (sound `0x1022`,
      blast `0x005066`).
  - Bouncing grenade `0x004E54`:
    - attack list `0x0039BE`;
    - on the ground it marks the danger grid at `0x106410` (`0x0785CA`) and bounces: the
      approximate speed reflected about the surface D7 (`0x005020`, P2 `0x2E0522`), plus spin
      `+0x74`;
    - drag and terminal ease; bounce count `+0x70`;
    - the thrower's slot release is `0x0928C6`.
  - Dynamic-terrain platforms:
    - `0x0690AC` (fuse `+0x7C`, sixteen debris `0x005AA4`, cull `0x068DBA`);
    - rider `0x069274` (descriptors `0x068D8A` / `0x068D9C`, released with its parent).
  - Tumbling body `0x08BE8C` / `0x08BEC8` (`0x08B92A` ground slide or air easing, blink-out
    `+0x6F`):
    - declines on a hit reaction (`+0x58`), the free fall `+0x72` and the platform-drop entry
      `0x099D50`.
  - Lurking rebel `0x0711A4` / `0x0711E6` / `0x071212`:
    - the `0x0717B8` step; the trigger bit `+0x72` of `0x105BCE`;
    - tail `0x071666`.
  - Trivial bodies:
    - `0x0106A4` (refresh + animate);
    - `0x010A54` (and despawn at the end);
    - `0x0AC8D4` / `0x0ABFEC` (plus the cull box `0x0AE4D0`).
  - Vacant-vehicle marker `0x06BB00`:
    - despawns on the ride flag `0x10C322`, a rider (`0x0D43FC`), a dead parent or the cull box
      `0x069BA4`.
  - Select screen:
    - portrait `0x010C3C` (palettes from `0x00FFC8` records via `0x010D4A` / `0x010D98`);
    - soldier wait `0x0108BA`;
    - cursor `0x010712` (scripts `0x0100F8`, sound `0x10D6`);
    - all read the player slots through `0x098C92`.
  - Small handlers:
    - input-lit button `0x0C568E` (`0x10E7F7` / `0x10E7F6` against `+0x72`);
    - arena trigger `0x0C15F6`: camera lock `0x10E7BE` vs `0x10E7A0` (`0x09AC9C`), scroll mode
      `0x10E75C` = 2;
    - `0x09F652` sets `0x10640D`;
    - score popup `0x05ED56`: blink `0x05EFA4`, per-digit Y and pose `0x05F034` / `0x05F0C8`;
    - fleeing ambusher `0x059AEA`: cull `0x05981C` drops the controller count;
    - thrown bomb `0x046036`: attack `0x046A00`, static cull `0x046A18`;
    - select join prompt `0x0105C2`: waits (`0x10C521` / `0x098C3A`), player slot status (`0x098C92`),
      and `0x00252E` credit check to emit 33 Fix LSPC writes (`"PLEASE WAIT"` / `"PRESS START"` /
      `"INSERT COIN"` / spaces) and advance blink `+0x6C`;
    - structure rising part `0x0C1944`: rises toward `+0x86 + 0x20` while driving camera delta `0x10E762`,
      with unobserved completion transition into `0x0C1A3A` (`0x0C1FC8`, `0x0C13D6`/`0x0C13DC`, `0x0C0AE8`);
    - idle standing rebel `0x06C34C`: `0x06C55E` grounded entry, `0x06C28A` cull, and hurtbox hit knockback;
    - intact breakable platform `0x068F94`: `+0x72` armor timer (`0x0F99EC`), dynamic terrain slot
      attachment (`0x0692CE`), `0x068DBA` cull, and break transition (`0x006140` / `0x068DD0` -> `0x0690AC`);
    - platform parent-flash part `0x069170`: refresh, `0x003094` depth follow-up, `0x002DD6` flash step;
    - emitter flyer hover `0x01E346` (`run_small_effect_actor_in_work_ram`): refresh, depth follow-up,
      `0x01ED08` integration, `+0x72` -> `0x01E050` handoff, and `0x01FABA` subtree cull;
    - boss hull entry `0x09F46C`: spawns `0x0A0040` under `0x90`, tail `0x09FCC0` (`0x3C0006` LSPC write,
      arena bounds, damage sync `0x09F8FE` / `0x0A1130` + palette hit flash; `0x09FE44` break declined);
    - shield soldier parts `0x045E5C` (top: `0x0466BE` / `0x04687E`, `0x0469DC` hurtboxes, `0x042944` death)
      and `0x045F40` (shield: `0x046758` / `0x046812`, `0x0469F4` hurtbox; unobserved opcode `0x14` attack
      callbacks decline cleanly).
  - Live rebel soldier (`0x040DB2..0x041F5D`, predicates `0x04245C..0x0429F1`):
    - One block-level translation: each frame follows the 68000's in-frame branches from the state's
      code, setting the state long where the original does.
    - Decisions use:
      - the target `+0x6C`: kept while it is a live, not-dying player (`0x0032BC`), else the nearest
        (`0x003400`);
      - its side (`0x0034F0`) and distances against the ranges `+0x80` / `+0x82` (`0x042814`:
        difficulty tables `0x0F8810` / `0x0F8822` / `0x0F8846` plus rng);
      - the box test `0x003462` (`0x042A36`);
      - the ledge probe `0x0424DC`;
      - the flags `+0x94` / `+0x95` / `+0x96`;
      - the timers `+0x86`, `+0x88`, `+0x8E`, `+0x8F`, `+0x90`, `+0x91`, `+0x93`.
    - Ledge probe `0x09A11C` (`probe_terrain_ledge_in_work_ram`): the terrain driver sweeps
      `2 * speed` across, then from there down by that distance plus 8 px; carry when either hits.
    - Tails:
      - `0x041BE8`: `+0x88` countdown into `0x04130E`;
      - `0x041C06`: airborne → `0x0417B6`;
      - `0x041C16`: on a hit, the item drop `0x05E520` and a random reaction `0x042A4E`, overridden by
        `+0x58` (2 → `0x041D2C`; 1 / 9 / `0x0C` / `0x0D` → `0x041D8A`; airborne → `0x041F22`);
      - `0x041C86`: X below `-0x60` or the cull box `0x042A2E` → `0x04209E`.
    - The leap to the stage mark (`0x0418B6..0x041B8C`) uses the camera offsets via `0x003084` and
      sets `0x105C3E` / `0x105C3F` (`0x053E02`) on arrival.
    - Not translated: the spawn entries `0x040CE0..0x040D34` (`0x09A01C`, `0x076D8A`) and the variant
      `0x041F62..0x04209D`.
  - Grenadier ground states:
    - `0x0484CA` / `0x0484E6`: stand; approach past `0x28` px; attack boxes `0x048BD2` / `0x048BE2`;
      recentre outside `0x20..0x100`.
    - `0x048538` / `0x04856C`: walk at 4 px; stand within `0x18`.
    - `0x048598` / `0x0485E2`: walk toward the centre for `0x14` frames.
    - The jump check `0x048ABC`: a wall, or the ledge probe on `+0x60` finding nothing, with the
      quarry at another height.
    - `0x04861C`: turn, with `0x048638`'s first frame inline.
    - `0x048652` now also follows the turn branch via `0x04861C` when its target requires a turn.
  - Ambusher pop-up `0x059A3E`: sets the controller's phase to 2 / 3 at the end.
  - Shield piece `0x0460EA`: lands or leaves `0x046A18` into `0x045DA8`.
  - Hiding rebel's last pose `0x00B5AC`: despawns at the end or the cull box `0x00C23A`.
  - Select-screen leftovers (all with refresh + animate `0x010590`):
    - soldier drop-in `0x010832`: wait `+0x6C`, a 2 px lift with sound `0x10E3`, a 10 px fall;
      `+0x5F` = 2 from Y `0x170`, `0x010898` from Y `0x1B0`;
    - frame `0x010B90`: latches a live player in phase 1 on `+0x70`; follows the parent's `+0x5F`;
    - follower `0x010AD0`: parent's position at (`-0x20`, `+0x20`);
    - lit portrait `0x010D2C`: `0x010D4A` palettes after `+0x6C` frames;
    - fade-out timer `0x010562`: `0x098C24`, the RGB fade `0x085F4E`, the parent's `+0x5E`,
      subtree despawn.
  - Delayed sound `0x0D7ADA`: `+0x6E` counts down by the elapsed VBlanks (`0x00170E`).
  - Dropping trooper `0x059FDC`:
    - hurtboxes; the kill animation `0x059C8C`;
    - the end decrements the parent's `+0x70`;
    - acceleration `+0x72` / `+0x76`.
  - Bonus popup:
    - `0x05E208` / `0x05E21A` / `0x05E224`: speed table `0x05EFC6`; tail `0x05E30C`;
    - waits `0x05E0BE` / `0x05E0E2` / `0x05E104`: camera gate `0x05E122` on `0x105C8C`.
  - Bonus icon `0x05E864` / `0x05E8AA` / `0x05E8B8`: rise, then the step table `0x05EFA4` via
    `0x05EF98`.
  - Tail handlers (second pass):
    - Critter idle `0x01E176` / `0x01E18C`:
      - flees (`0x01E282`) on a player within `0x60` px (`0x01EEE8`) or the camera trigger
        (`0x01EE02`);
      - else the next state comes from `0x01FAC2[rng & 3]`.
    - Tally wait `0x052850` (button bytes `0x10651F` / `0x106525`); the tally start `0x05214A`
      declines.
    - Tread dust spawn `0x0CE56C`: palette by `0x10C31E`, then the native `0x0CE49E`.
    - Name tag wait `0x099B3A`, setup `0x099B68..0x099BBB` and draw `0x099BBC..0x099D0D`:
      the actor positions itself by the parent slot, waits for `0x10C312`, allocates four palettes, draws
      the countdown digit with the extended Fix glyph renderer, updates the selected portrait palettes and
      animation, or despawns when the parent requests it. Preconditions: valid parent, palette slots, P1
      glyph/animation data and renderer state. Palette traps and malformed glyphs decline; Continue and
      character-select interaction have not yet been compared directly against MAME.
    - Boss smoke vent `0x09FF66`: `0x006140` emitter, camera shake `0x09B13C`.
    - Turret walk `0x0A09D6` (`0x0A0B40`) and settle `0x0A0AB6`, tail `0x0A0B94`.
    - Spent casing `0x0AC28E`.
    - Player spawn wait `0x092C60`: the returning gate only.
    - Mission-clear wait `0x08F4E8` and the credit hand-offs `0x08EC64` / `0x08EBF6`: with `+0x5E`
      clear they run the existing mission-frame and credit-display bodies.
    - Idle rebel knocked back `0x06C41A` / `0x06C452` / `0x06C46C`.
    - Falling burst piece `0x03B76C`.
    - Select screen:
      - bounce-in `0x0109C4`;
      - the controller's first `0x14` frames `0x0104B0`;
      - soldier wake `0x010898`;
      - frame light-up `0x010C0C`.
    - Prop part `0x05405C`; prop platform `0x0540EA` (a destroyed parent declines).
    - Joystick display `0x0C5718`.
    - Grenadier grenade `0x04894A`.
    - Stage-mode wait `0x06FEEC`.
    - Freed prisoner walk `0x00AF76` (turn point `0x00BB72`).
    - Score popup hold `0x05ECF2`.
    - Dropping trooper wait `0x059FCE` / fall `0x05A00A`.
  - Tail handlers (third pass):
    - Tally tick `0x052D74` and banner `0x052F0A` / `0x052F26` / `0x052F2C`.
    - Patrolling platform `0x068EDA`:
      - descriptors via `0x0692CE`;
      - the turn-round `0x068F14` declines.
    - Stage-mode wait `0x06FE6A` and counter `0x06FF1C`.
    - Hiding rebel walking off `0x00B4D0`.
    - Screen flash `0x0C1D2A` (`0x085E4A`: `0x10C246`).
    - Delayed shard wait `0x07001C`: its start declines.
    - Gated part entry `0x07011A`.
    - Mission-clear countdown `0x08F54E`: the stage advance declines.
  - Player parachute entry:
    - Descent `0x092F6A` (in the player runner):
      - `0x0D3DD8` ride clear;
      - Y eases toward -1 px, less below Y `0x1C0`;
      - X drifts toward the P2 rng word (its upper word left over from the Y delta);
      - jump, or fire low, cuts the canopy (`0x096658`, `+0x5F` = 2) into `0x093034` / `0x093058`;
      - landing folds it (`+0x5F` = 1) into `0x09390A`;
      - otherwise the post-frame starts at `0x094A5E` (no cell redraw, `+0x77` or upper body:
        `run_player_post_frame_in_work_ram`'s `skip_upper_body`).
    - The cut fall `0x093058`: `0x092BD6` tests D0 & `0x50` for the mid-air turn while D0 still
      holds the Y delta.
    - Canopy `0x096068`:
      - follows the player and runs the player's animation and upper-body state;
      - cut-away `0x0960D0` / `0x0960FA` (stage rebase `0x00305A`);
      - fold `0x096112` / `0x096128`.
    - Dropped gear `0x096514`.
    - Drop-in `0x0930DA`.
    - Vehicle exit mid-air `0x0949D2`: input bits 2 / 3 on the ride flag, then `0x093FEA`.
    - Dying fall `0x09478E`: no post-frame; its run-out and off-screen paths (`0x08FBF0`) decline.
  - Critter walk start `0x01E21C` (into `0x01E25C`).
  - Grenadier rocket steering `0x0488C8`:
    - turns 8 toward the target;
    - velocity from the P2 sine tables (`0x04899C`);
    - continues as `0x04894A`.
  - Score digits bouncing in `0x05EC1A`:
    - per digit: delay `+0x90`, hold `+0x95`, speed table `0x05EFC6` by `+0x9A`;
    - the last digit's terminator ends it into `0x05ECE2`.
  - Armoured breakable prop `0x053EC6`:
    - damage `+0x74` against `+0x4E` steps the stage `+0x77`;
    - each stage step adds emitters `0x006140` and six debris `0x006322`.
  - Destructible prop standing `0x059D80`: its destruction path declines.
  - Lurking rebel walk `0x071268`:
    - difficulty box `0x0718D4` and close box `0x07190C`;
    - nearest-ahead scan `0x07194A`;
    - shares the `0x071666` tail; a kill through the hurtbox path declines.
  - Patrolling grenadier (`0x06722C..0x067D67`, helpers `0x067D68..0x068095`):
    - Common frame:
      - slide or fall;
      - a vulnerable hit flinches (`0x065C7C` by `0x003658`), restoring the saved script `+0x82` at
        its end;
      - hurtbox list by `+0x86`.
    - Patrol: between the bounds `0x067D68` to a random mark (`0x067E32`) at the difficulty speed
      (`0x067EA0`), punching with `0x065AF0` / `0x065B00`.
    - Timers `0x067EFA` lead to a turn (`0x06781A`, interaction registry `0x0783F4`) or a grenade
      burst (`0x067984..0x067B4E`, grenade `0x068724`, descendants freed by `0x0023BA`), chosen by
      `0x067F38`.
    - Death `0x067C68` / `0x067C98` / `0x067CE2`: debris, blast `0x0D04F0`.
    - Water wait `0x06729C` (`0x06841E`): declines when the tag query reaches dynamic terrain
      records.
  - Camel-mounted shield soldier body (`0x045852..0x045DA7`, helpers `0x04624E..0x046661`):
    - The camel's walking animation is P1 `0x046AEC`; its frame records include P2 metasprites
      `0x19BD88`, `0x19BDBA` and `0x19BDF0`, which depict the camel. The animation is selected by
      `0x045852` and `0x045998`, and callback `0x046662` updates the rider's bob offsets. The body
      sets the pose code `+0x89` that the rider and shield parts play. Existing `shield_soldier`
      names in the source and census refer to this mounted enemy.
    - The initial entry handlers `0x045728` and `0x045770`, and the alternative waiting states
      `0x0457EC`, `0x045804`, and `0x04581C`, are not currently native actor dispatch entries.
      Their presence in the ROM does not by itself establish how often a particular playthrough uses them.
    - In the recorded Mission 1 encounter, four `0x045882` and seven `0x0459CE` dispatches matched
      silent MAME for work RAM and resume A6, excluding interrupt-owned writes, call-stack scratch and
      the terrain solver's established dead scratch. None wrote LSPC registers directly. These samples
      exercise only those two states; they do not validate every movement or entry path.
    - Patrol behaviours through `+0x78`: `0x0462B8` / `0x0462F0` / `0x046348`.
    - Decisions:
      - range checks `0x04653E` / `0x0464FE`;
      - the shot timer `0x0464A8`, which compares |dx| with the target pointer's low word as the
        original does;
      - the vehicle side check `0x046572` (`0x0D4320`);
      - the facing check `0x0465FC`.
    - Fire volleys `0x045B8E..0x045CB2`, the shaken state `0x045B24`, the retreat
      `0x045CE2..0x045D38`.
    - The walk script's VM call-out `0x046662` steps the bob frame `+0x8B` (table `0x046A5C`).
  - Entry states folded into their native continuations:
    - grenade burst `0x004F7A` into `0x004FC2`;
    - prisoner re-wait `0x00AFB8` / `0x00AFC2` into `0x00AFE6`;
    - falling piece set-up `0x0CA68C` into `0x0CA6E2`;
    - drifting mote set-up `0x06918A` (drift `0x06921A`) into `0x0691F0`;
    - critter idle `0x01E1E6` into `0x01E1FC`.
  - Falling crate `0x07053E`.
  - Player death fling `0x094706` (player runner, no post-frame): eases Y toward -0x16 px in the air
    (`0x099D74`) or stops on the ground (`0x099EEC`), eases the animation speed toward `+0x7E`, and at
    the script's end moves to `0x094782` (into the blink `0x09478E`); leaving the screen declines.
  - Mission waits: `0x08F3AC` counts `+0x76` until it borrows and `0x08F4B8` until it reaches 0,
    each in front of the per-frame routine `0x08F95C`; what follows them declines.
  - Boss debris shower `0x09F75E..0x09F7CB`: ends with its link's `+0x98` bit 7; otherwise each
    time `+0x7C` wraps below 0x40 it drops a piece `0x0A08DE` at a random offset (`0x002FFA`).
  - Tumbling body entry `0x08BDDE` (into `0x08BE8C` / `0x08BEC8`): the animation speed `+0x26`
    wanders in the air; the rising hurtbox list `0x08AB1E`.
  - Debris launch `0x005AA4` (with `0x005CA2` and `0x005D74`), folded in front of `0x005E6C`:
    - speed `+0x60 = (rng & 0x700) + 0x100`, script `0x0075B6` / palette `0x278` or `0x007478` /
      `0x277` by rng bit 1, heading `+0x88 = (rng & 0x3E) + 0x20`;
    - velocity from the P2 sine pair `0x2E0086` / `0x2E0106` scaled by `+0x60`, an optional
      rng rescale of each high word, clamps `Y 0..0x100000`, `X ±0x80000`.
  - Boss reinforcement gate `0x0A01E0`:
    - threshold `+0x83` = difficulty byte of `0x0A2A8A[link +0x4E < +0x8C ? 4 : 0]` (`0x0A0F48`,
      `0x0A1100`);
    - the link's category count (`0x09063E`) minus 1 at most `+0x83` sets the link's `+0x98` bit 5
      and moves to `0x0A0200`.
    - The difficulty word `0x0207EA` now covers header mode 2 (row byte, then a word picked by
      `rng & 0x0E`); the reinforcement tables `0x0F0850` / `0x0F08B2` use it.
  - Charging rebel `0x08C4B0` / `0x08C58A`:
    - movement `0x08C2FA`: slide on the ground, else ease toward `+0x60` and `-0x10` px
      (`0x08CABA`);
    - the attack check `0x08CA9C` (class 5 by `0x08C666`), the `+0x6E` / `+0x72` timers, the
      both-in-front test (`0x003524` / `0x00355C`);
    - tail `0x08C61A`: hurtboxes (a kill's reactions `0x08B8A2` / `0x08B78E` decline) and the
      cull box `0x08C03C`.
  - Select screen picked soldier `0x010958`: delay `+0x6C`, sound `0x10E2`, a 16 px climb to
    `Y 0x12C`, spawn `0x0109F8`, then `0x0109C4`.
  - Player HUD set-up `0x0991BA` while `0x10C521` is set: the "PLEASE WAIT" blink `0x0997B0` in
    the join prompt runner.
  - Attract TIME counter `0x00A342`: "TIME" (`0x009548`) and two BCD digits of `0x10FDDA` (attr 3)
    as LSPC writes, then refresh and animate (`0x00A2F6`).
  - Attract start prompt `0x08E972`, in the credit display runner:
    - the start mask (`0x002584`) restarts the blink `+0x6E` on change (`+0x6F`);
    - phase `0x00` draws `0x08E6C2[mask]`, phase `0x18` the blank `0x08E6A4`, at `0x715A`;
    - `0x100088 == 2` (`0x08EB0C`) declines; the body `0x08E986` follows.
  - Grenadier throw `0x048652` stops, then starts script `0x048C7C` and the `0x048674` tick.
    A carry from `0x048AEE` takes the shared turn at `0x04861C`.
  - Bonus tally:
    - counter `0x052BDE` (`0x052D94` tail): copies the parent's `+0x5F`, counts `+0x7C`; with `+0x8D`
      bit 2 it adds 100000 to `+0x70` (`0x052326`) and to the player's score by ABCD (`0x052306`,
      `0x0CBA62` / `0x0CBA88`, saturating at 999999), redraws six digits through the extended
      renderer (`0x0522A4`, attr `0x541`) and plays `0x10D8`;
    - hold `0x0528E2` (its end sets the parent's `+0x5E` and despawns); delay `0x052768` (its
      expiry declines).
  - Bonus popup hold `0x05E1F0` into `0x05E208`.
  - Prisoner scroll wait `0x00AF16`: terrain probe, animate, trigger `+0x6C` against the scroll X
    (`0x00BB26`), cull `0x00BB0E`.
  - Boss turret deploy `0x0A0A10` and arm `0x0A0A2A` (script `0x0A249E`, cooldown `+0x84` from
    `+0x7C`), folded into the aiming turret `0x0A0A5A`.
  - Spent piece `0x05A062`, subtree despawn `0x03B710`, critter hop set-up `0x01E050` (into
    `0x01E080`).
  - Set-up states folded into native continuations (second set):
    - debris arc stop `0x05E252` (motion cleared, wait `0x96`, parent `+0x7A - 1`) into `0x05E270`;
    - boss turret fire `0x0A0A84`: script `0x0A2512[pose >> 1]`, then `0x0A0CB6` spawns the muzzle flash
      `0x03B944` (`0x0022E4`) and the shot `0x0A0D3A` (`0x002344` under `0x1013EC`) at the offset
      `0x0A26DE[pose >> 1]` (`0x002FFA`, also on the scratch object after a failed allocation), into
      `0x0A0AB6`;
    - boss shot set-up `0x0A0D3A`: sound `0x1064`, script `0x0A26B0`, palette `0x37B`, depth `0xE0EF`,
      hit points from `0x0F0A5C` (`0x0207EA`), polar velocity (`0x2E0506`) at `(+0x7E << 8)` and
      `(pose + 0x12) << 3`, into `0x0A0DAE`;
    - shot burst `0x0A0E16` and grenade burst `0x048984`: palette slots released, depth `0x1001`, then
      the burst `0x00507E` (script `0x0067F0`, list `0x0065B8`, palette `0x204`, a random flip
      `0x0065A2`) into the effect tick `0x00535E`;
    - thrown bomb landing: `0x042158` sets `0x0421D2` (palette `0x3FE`, script `0x0436B4`) into
      `0x0421FC`;
    - critter dive `0x01E0C2` (`+0x84 = -0x0E`, script `0x01FF3E`) into `0x01E0F2`;
    - emitter flyer launch `0x01E282` / `0x01E2BA` / `0x01E2EA` (Y + 4, hover time, heading, polar
      velocity, script `0x01FF10`) into the hover `0x01E346`;
    - debris launch variant `0x005C10` (scripts `0x0072CA` / `0x007274`, palette `0x29E`);
    - tumbling body `0x08BE98` / `0x08BEB0` (scripts `0x08AAA0` / `0x08A9F6`, then `0x08BEC8`; `0x08BEB0`
      was not sampled in Mission 1);
    - score popup hold entry `0x05ECE2` (`+0x34 = 0`, `+0x8A = 0x0F`) into `0x05ECF2`;
    - centipede segment set-up `0x0ACC6E` (rebase `0x00305A`, pose 3 / `0x0B`, script `0x0AEE22`) into
      `0x0ACCAA`;
    - grenade throw `0x004D94` / `0x004DCA` (`0x004DFC`): palette `0x27C`, script `0x0040F0`, throw
      `(0x90000, 0x6448F / 0x85B6A)` and spin `0x400` mirrored, a size-1 water wake (`0x076D84`) and the
      thrower's slot count (`0x0928B2`), into `0x004E54`;
    - pickup sparkle `0x05DF0C` (script `0x05FB56`, palette `0x380`) into the trivial `0x05DF30`.
  - Grenadier leave `0x048830` and shield soldier removal `0x045DA8` (despawn / subtree despawn).
  - Flash timer `0x0D3620`: counts `+0x6C`; the end clears `0x10C246` and despawns, otherwise `+0x6E`
    toggles `+0x6F` into `0x10C246`.
  - Structure gun set-up `0x0C1A48` into `0x0C1A62`: hurtbox list `0x0C13EC` (`0x0C1D8A`), and by the
    parent's live-cannon count (`0x0C1D9A`) the difficulty words `+0x78` / `+0x76` (`0x0C1F4A`), the hit
    points `+0x7A` (`0x0C1FC8`) and, when `+0x70` is negative, its reload (`0x0C1DB0`).
  - Homing missile set-up `0x0C20DA` into the launch `0x0C2122`: palette `0x477`, a second palette `0x38A`
    into `+0x15` through `0x002E00` (keeping `+0x12`), script `0x0C1094`, sound `0x10A3`.
  - Fleeing ambusher set-up `0x059A80` into `0x059AEA`: the walk script `0x05957C` at the speed
    `0x0595C6[min(round(+0x60), 10)]`; the P2 rng call's N flag, which comes from its closing `eor.w` into
    the lag word rather than from D0, negates `+0x60`; sound `0x104F`.
  - Not translated at the time: the waiting vehicle `0x087CA4`, which needs the vehicle terrain physics
    `0x09A446..0x09ABAD` (translated 2026-12-24, see the last section); the water wake idle `0x076EAE` probes dynamic records through
    `0x098A7E` with sweep registers D2/D3 left by earlier code; the stage task `0x0C5418`.
  - Results:
    - Boss capture: limbs 190/190 (1920 LSPC writes), spark and shot 73/73, turret 42/42,
      segment 49/49, pickups 72 (5 pickup declines), tank 161/161, grenadier and centipede 92/92.
    - Second capture: 237 matched; 2 declines are terrain-solver paths.
    - Replay `replay_20261215_153029_996885`: 397/397 accepted dispatches matched complete work RAM,
      resume `A6`, and 411 LSPC writes (2 `045e5c` samples with untranslated attack callbacks declined cleanly).
    - Census: 91.3% (425,264 / 465,628) of Mission 1 actor-frames are natively dispatchable.
- Whole-frame lockstep batch (2026-12-17). Every stop on Mission 1 boundaries 1500..1699 is translated, and the
  window runs natively as one chain of 199 frames that matches MAME on complete work RAM.
  - Item pickup (`0x05DDB4`, contact `0x05DA6A..0x05DAFB`): the collector D0 is 2 with `+0x78` set, else the
    player whose box `0x105CC6` / `0x105CCE` overlaps `0x05EFF6`; both overlapping pick P2 rng bit 0
    (`0x2E0050`). The descriptor's pickup `+0x10` runs (`run_item_pickup_callback_in_work_ram`), then
    `0x05DEA6` clears the registry entry, optionally sparkles (descriptor `+2`: palette `+0x18`, `0x05DF0C`
    under `0x1013EC` at D0 = `0x2C`) and runs `0x05DEE8` for two frames (physics, animate) before despawning.
  - Pickup callbacks (`0x05D182..0x05D51D`):
    - Weapon crates `0x05D182..0x05D19A` (D1 = 3 / 0 / 2 / 1 / 4) call `0x092486`
      (`grant_player_weapon_in_work_ram`): player `+0x93 = 0`; refused for an inactive player or `+0x91 = 3`;
      otherwise `+0x92 = 1`, the weapon `0x10C346[slot]`, its class `0x10C344[slot]` from `0x092462`, and the
      ammo `0x10C34C[slot]` from `0x092468` (new weapon, `0x10C342[slot]` cleared) or `0x092472` added and
      capped at 999; the voice from `0x09247C`. Granted: the score entry is cleared (`0x05D3E6`).
    - Food / points `0x05D368`: sound `0x1121`; descriptor `+3` with `+0x78` clear runs `0x0926F2` (player
      `+0x98` bit 4; mode 3 grows `0x10C350[slot]` by `0x100`, and from `0x780` sets `+0x92 = 2`).
    - The score popup `0x05D402` chooses the value (descriptor `+0x0C`, `0x05EF04[+0x6C - 0x0F]` with `+0x79`,
      or for combo items within 15 frames of the last pickup the chain `0x05EF34[+4 up to 0x28]` / `0x05EF74`),
      spawns `0x05EA52` with `+0x6C` (above `0x50000` traps) and `+0x70` = the collector; `0x05D3BC` adds it to
      the score (`0x0CBA62`, `add_player_score_bcd_in_work_ram`); `0x05D3A0` stamps `0x105C6A` for combos.
  - Item set-up `0x05DC6E` / `0x05DC76` into `0x05DDB4`: descriptor `0x05F1DA + kind * 0x18` (`0x05E9FC`), its
    palettes and `0x380`, the registry (`0x05E338`), `+0x7D` snaps to the floor, pop-in script `0x05FB94` or
    the idle script.
  - Score digits set-up `0x05EA52` into `0x05EC1A`: digits of the BCD value from the first non-zero one,
    per-digit delays and holds, positioned over the collector.
  - Player arm states `0x09502A` (reset after a form change), `0x094FE8` / `0x095010` (form-change pose), and the
    grenade throw `0x095278` (`0x095F88`: form 3 with rng & 7 = 0 and `0x10F001` bit 2 or `0x10C348[slot]`
    takes `0x0920E4`; otherwise `0x091A14`) into `0x095360`. Its animation call-outs `0x095E5A` / `0x095FCE`
    spend a grenade from `0x10C348[slot]` (unless `0x10F001` bit 2) and spawn by kind `0x10C34A[slot]`
    (`0x004D94` / `0x004DCA`, form 2 `0x004D28` / `0x004D5E`, otherwise `0x0088F8` / `0x0088E2`), placed by
    the terrain sweep `0x09A2C4` from `0x095F48`.
  - Rebel death reaction `0x0713F8`: sound `0x103F`, then by class `+0x58`, direction `+0x59` and rng(4) either
    the collapse `0x00B50E` or the knock-back `0x071512` (body `0x07172E`, blood splash `0x08BFD8` via
    `0x08BF20`, launch speeds, into `0x0715B4`).
  - Soldier collapse `0x00B50E` / `0x00B51C` into `0x00B5AC`: gore pieces from the lists `0x00BF82` /
    `0x00BF92` (`0x00BCE6`: entry `rng & 1` (+2 facing left), direction byte `rng & 3`, angle `0x00BF68`, speed
    `0x00BF36`, velocity by P2 `0x2E0506`; `0x00B840` pieces limited by `+0x74`, at most 5), two chunks
    `0x00B986` for `0x00B51C`, `+0x76` item drops of kind `0x24` (`0x00BDF0` with `0x05E520`), the collapse
    script `0x00C594`. Gore piece set-ups `0x00B5C8..0x00B8CC` and the chunk `0x00B986` / `0x00B9D4`; blood
    splashes `0x08BFB0` / `0x08BFC4` / `0x08BFD8` into `0x08C024`. Palette choices read `0x10FD8F`
    (`0x00373E`).
  - Rebel set-up `0x0717EC` (for `0x071198` / `0x0711BE`): pose, palettes, the floor snap, difficulty words
    `0x0F8950` / `0x0F8992` / `0x0F89D4`, a size-1 water wake; the alert `0x071230`, turn `0x07136E` /
    `0x071388` and wait `0x0713A4` / `0x0713CE` states.
  - Floor snap `0x09A01C` with the floor search `0x098822` (`snap_actor_to_floor_in_work_ram`): each terrain
    candidate (built-ins, then dynamic records swept by D3 = `0xFF000000`) is scanned down in 8-pixel steps
    (up to `0x20`) with the cell lookup `0x0974BC`, the filter `0x09756E` and the vertical shape `0x09782A`
    (walls through `terrain_vertical_shape_with_walls`); the highest surface wins.
  - Rebel soldier spawn entries `0x040CE0..0x040D22` (`0x04229A` / `0x04234C` decode, `0x040D34` common
    set-up) into the patrol `0x040DB2`; standing in water it waits there (`0x040F98`), `+0x94` bit 3 leads to
    the run `0x0417EC`. Standing rebel `0x06C2AE` / `0x06C302` into `0x06C34C`. Freed rebel `0x00B164` and walk-off
    `0x00B4A4`. POW set-ups `0x0498F2..0x049918` (`0x04A55C`, ropes `0x04A334` into `0x04A36A`). Critter
    set-up `0x01E14C`. Particle emitter set-up `0x005EEC`. Dropped gear `0x0964BE`. The effect set-ups
    `0x005066..0x0052F2` (table `kEffectSetups`) into `0x00535E`. Animation call-outs `0x00BF0A..0x00BF2A`
    (prisoner `+0x5E` bits, parent `+0x14` bit 7) and `0x061028` (item at rest: `+0x34 = 0` stops `+0x26`).
  - Combat exit registers: `dispatch_combat_actor_attack_in_work_ram` reports the D2/D3 that `0x077F98` /
    `0x077CC0` leave (`exit_d2` / `exit_d3`; unknown once a hit reached the damage code); the projectile body
    hands them to the water query `0x098770` as its sweep.
  - Combat exit registers after a damaging hit: the hit direction (`0x077F04`) calls P2 `0x2E053E`, which leaves
    D2.b = `0x80` for a negative dx and D3.b = `0xFF` when exactly one of dx / dy is negative; nothing else in
    `0x077D94` or the kill splat `0x0785CA` touches D2/D3, so the exit registers stay exact
    (`CombatAttackHitResult::atan_d2_d3_low`).
  - Animation call-outs: grenadier throw `0x048B18` (attack box `0x048BC2`; no hit throws the grenade `0x048838`
    at (-0x38, 0x14) with `+0x5B`, the target and `+0x84`; a hit leaves the burst `0x048984`), structure part
    spawns `0x0C1E06` / `0x0C1E2A` (`0x0C1C08` / `0x0C1CB4`), the structure missile `0x0C1E74` (`0x0C20DA` under
    the parent, shifted by `0x0C1E54[(+0x82 - 1) & 7]`, facing from `+0x82` and the parent's `+0x6E`),
    `0x0C1EEA` (parent `+0x5E = 0xFF`), `0x0C1EF6` (back to `0x0C1A48`), `0x08BA2E` (`+0x13` bit 5), the POW item
    drop `0x04A614` (`0x05E520`, then the sweep `0x09A2C4` to (+-0x10, 8)) and the centipede spawn `0x0AE32E`
    (`0x0AC030` and `0x0AC1DC` at (0, -8)).
  - Grenadier's grenade set-up `0x048838` into `0x0488C8`: refresh; the attack box `0x048BF2` hitting a target
    whose `+0x3C` long is within `0x20..0x100` drops the target; heading `+0x82 = (+0x84 & 0x1F) << 3` with its
    velocity (`0x04899C`), countdown `0x0F`, depth `0xE0EF`, palette `0x3FA`, script `0x048DFC`. Structure part
    set-ups `0x0C1C08` (palettes `0x478` and `0x38A` into `+0x15`, script `0x0C0E76`, the parent's pose) into
    `0x0C1C50`, and `0x0C1CB4` (palette `0x476`, script `0x0C0F52`) into `0x0C1CE8`.
  - Results: boundaries 1500..1699: 199/199 single steps and one chained run of 199 frames. Boundaries
    1700..3699 (`replay_20261217_015722_552354`): 1880/1999 single steps match.
- Batch 6 (2026-12-19): stops reached in live play from the frame-1000 start state (`MSlug2`), and a new lockstep
  window, boundaries 1000..1499 (`replay_20261219_023158_500886`, captured with `mission1_capture.py replay
  --trace-frame-lockstep 1000:500`).
  - Verified against MAME in that window: the ladder set-ups `0x087588` / `0x087592` (frame 1034, now dispatched into
    the existing `init_ladder_actor_in_work_ram`); the camera-script call `0x053644` (frame 1038: the layer 0x10C538
    copied over 0x10D5BE keeping its sprite base, `0x09701C`, then its column heights masked, `0x096B86`); the
    patrolling platform set-up `0x068E22` with its part `0x069250` (frame 1356), its turn `0x068F14` / `0x068F3E`
    (frame 1399; the patrol now adds its step before the turn check, as the original does), the flash call-out
    `0x0688B6` and part `0x069118` (frame 1421); the third prisoner entry `0x00AE5C` (frame 1416).
  - Not yet verified (no recording exercises them): the shield soldier's bomb set-up `0x045FDA` (its flight
    `0x046036` matches in frames 1000..1016; `0x046080` now despawns like `0x045DA8`); the crouching attacks
    `0x093DDA` / `0x093DEC` / `0x093F00` (knife, the weapon tables 0x093E72 and 0x092144, follow-up window +0x7E)
    and the stand-up `0x093C34`; the player death dispatch `0x094298` by cause +0x58 (default `0x094682`, slashed
    `0x094538` / `0x0944FE`, burn `0x0943D4` / `0x094466` with the original's bit-1 slip, cut-down `0x094378` /
    `0x0943BA`, form 2 `0x09433E` / `0x094350`), the death tail `0x0947C6` (the fling's exit now waits out instead
    of declining) and the character-3 extra `0x096150`. The pit / drowning death `0x09462E` / `0x09458A` still declines.
  - Results: 1000..1499 497/499 (the two stops are dispatch-limit frames 1001 and 1367); the other windows unchanged.
- Whole-frame lockstep batch 5 (2026-12-19): the "MISSION COMPLETE" banner (P1 0x06FE94..0x0702AB).
  - The controller `0x06FE94` (spawned by the director's `0x08F4E8`): +0x7B = 1, its node at (0, 0x1FF) without a parent
    (`0x002EA6`, then the refresh), depth 0xFFFF, +0x70 = 0; the letters from 8-byte records (`0x0701EE`: +0x5E letter,
    +0x5F, +0x70 delay, +0x6C / +0x6E target; `0x0036A0` runs even on the scratch slot): the list 0x06FD68 when the stage
    byte 0x10C31F is 5, otherwise the big letter `0x06FFF6` and the list 0x06FCE6. Then the existing wait `0x06FEEC`
    (each landed letter bumps +0x5F), `0x06FF16` into the counter `0x06FF1C`, and the end `0x06FF32` (+0x5E = 0xFF
    sends the letters off, the director's +0x5E = 1, despawn).
  - The letter set-ups `0x06FF62` / `0x06FFF6`: the same parked node, +0x72 = +0x70, the front layer, then their delays
    `0x06FF88` / `0x07001C` in the same frame. The big letter's launch `0x070026` (it used to decline) differs from
    `0x06FF92` only in leaving the depth alone and in its script `0x0704AC[D0.w]`, where D0.w is the word 0x10C31E with
    its low byte cleared above 5 (the high byte stays in the index).
  - Results: 3700..5304 1581/1604 (3779 of 3802, 99.4%); chained 3953 -> 5282 (1329 frames), stopping at the stage
    advance `0x08F556`.
- Whole-frame lockstep batch 4 (2026-12-19): the POW tally (P1 0x051FCC..0x052F43), one block in the attached-part
  runner.
  - The tally actor `0x052744` (spawned by the director's `0x08F4B8`): sound commands 0x0A / 0x80 (`0x002790`), the fade
    toward (-8, -8, -8) over 5 steps, then the delay `0x052768`. Its borrow `0x052772` reads the region byte 0x100000
    (+0x8E: English 0x052684 at column 0x0A, attribute 0x400, otherwise Japanese 0x05269B at 0x0F, 0x100), spawns a
    per-player tally `0x052906` for each targetable player (`0x0032A8`) and clears the POW count of an absent one; with
    nobody it goes straight to the end. `0x052850` waits while the per-player tallies bump +0x5E (A / B sets the skip
    byte +0x5F); the end `0x0528B8` clears 0x22 x 0x16 fix cells, fades back and holds in `0x0528E2`, which sets the
    director's +0x5E.
  - The per-player tally `0x052906`: the box (`0x052074`), the bar (`0x052188`), "1P" / "2P", +0x80 = +0x84 = the POW count
    `0x105BDA` / `0x105BDE` and +0x82 = the two specials (record bytes +2 / +3); result bits in +0x8D (none rescued,
    10 or more alone, a tie or the higher count with two players), the vehicle brought back (`0x10C324` / `0x10C325`),
    the name holder `0x052904` (+0x6C), and the first running prisoner.
  - Counting `0x052B1C`: a running prisoner `0x052DA4` flies from its box slot toward the player's box (velocity from
    the P2 angle and trig tables), and on arrival (`0x052E7C`, sound 0x10D6, +0x5E = 0xFF) the rescue step `0x052554`
    adds a name line: a random name from 0x04E9DA (989) or 0x050770 (1000) and a rank through the 0x40-byte pick
    tables, or the fixed specials (Hyakutaro / Rumi Aikawa), into the 7-line ring (`0x05235A` / `0x0523CC`); +0x8A
    counts up in BCD; 10000 points each (`0x0522D4`, the score by `0x0CBA62`), 30000 for a special. The RNG order is
    rng(count) then rng(0x40).
  - Then `0x052BB6` (the vehicle picture `0x052E98` and sound 0x1083), the existing vehicle bonus `0x052BDE`, the
    result line `0x052C36` / `0x052C9A` (blinking every 8 frames; a winner gets 100000 by a plain `add.l` on +0x70), and
    `0x052D68` into the existing close `0x052D74`.
  - Fixed: the banner's `0x052F26` falls into `0x052F2C` in the same frame (it used to stop after setting the handler).
  - Fix-layer text uses `plan_fix_draw_japanese_string` (`0x078E92` with `0x0798FE`) and the digits `0x078BF2`; these are
    LSPC writes, so the RAM lockstep does not check them.
  - Results: 3700..5304 1577/1604 (3775 of 3802, 99.3%); chained 3953 -> 5098 (1145 frames) through the boss and the
    whole tally.
- Whole-frame lockstep batch 3 (2026-12-19): the boss defeat and the start of the mission-clear sequence.
  - Boss hull defeat (attached-part runner): `0x09F4EE` runs `0x09F5F4` (sound 0x1032; the flag actor `0x09F652` and
    smoke vent `0x09FF44`; the link's drift `0x0A145E` cleared; the bob `0x09F98A`; the damaged map redrawn by
    `0x09FF3C`: records 8 / 9 plus 0x0A + each listed damage bit; `mission_complete_in_work_ram` = `0x08FB48`; the music
    stopped by `0x0A111A`, `0x0026B6` = queue command 0x0C then the request) and falls into `0x09F4F8`. `0x09F512` runs
    `0x09F658` (sound 0x1028, +0x80 = 0x38, link +0x98 bit 6, camera shake `0x09B13C`, the debris shower `0x09F74E`,
    three explosions `0x0A08A2`, then `0x0A1474`: the emitters of 0x0A2BC8, `0x096A74` and `0x096E7C` for the wreck map,
    +0x67) and falls into `0x09F522`. `0x09F574` spawns the timed screen flash `0x0D360C` under 0x1013EC (`0x0D3650`)
    and counts with `0x09F58E`. `0x09F5A0` refreshes and runs `0x09F7CC` (the hull's descendants freed, LSPC
    auto-animation speed 0x10, sound 0x1033, the boss layer hidden and its map cleared, 0x14 wreck chunks `0x0A0762`,
    shake 0x80000) and hands over to `0x09F5B6`; `0x09F5CC` runs `0x08FB18` and hands over to `0x09F5DE`.
    - `0x096A74` after `0x09F7CC` takes D0 / D1 as the sound request left them: D0 = 0x1033, and D1 = 0x1000 for a
      filtered request, otherwise (write index before the low byte + 1) & 0x1F.
    - `0x0A0762` (wreck chunk, debris runner): its launch velocity comes from `0x073068`
      (`ballistic_launch_velocity`); the RNG order is rng(0xC5), rng(0x32), rng(5), rng word, rng word.
  - `draw_stage_layer_rect_and_sync_in_work_ram` = `0x096E7C` on work RAM: column heights (`0x0966F4`), the rectangle
    (`0x096C62`, with D0 sign-extended by `0x0966F4`), then the window from the world position.
  - Mission complete (`0x08FB48`): `0x10640D` / `0x10640F`, the effect root `0x1013EC` reset by `0x0023F8` (traps unless
    its depth is 0), `make_players_invulnerable_in_work_ram` (`0x09253E`), `0x10C322` / `0x10C323`, the input overrides
    `0x08FBA2`, and the vehicle kinds (`player_vehicle_kind_in_work_ram`, `0x0D4320`).
  - Director (`0x08F6D4`): with `0x10C31D` set and a living player it runs the clear branch `0x08F71C` (`0x098C14`, the
    players invulnerable, the continue countdown reset to 0x09FF; at the end of the stage list 0x10C31C and `0x08F4AC`;
    the next-area hand-off `0x08F3EE` declines). The wait runner covers `0x08F4AC` / `0x08F4B8` (0x1E frames, then the
    stats `0x08700E`, the actor pause `0x101098` and the POW tally `0x052744`), `0x08F4E8` (after the tally: banner
    `0x06FE94`, sounds 0x20 / 0x1137), `0x08F52C` (its borrow starts the fade to black, `0x085F4E`, and falls into
    `0x08F54E`). The stage advance `0x08F556` declines.
  - Player: the tank ride ends at mission complete (`0x094848`): grounded, the pad word gets bits 2 / 3 and the player
    leaps off (`0x0949B4` into `0x0949D2`); vehicle mode 4 (eject `0x0948FA`) declines. The stop-pose entries
    `0x0937EC..0x09381C` lead to `0x0938D8`. The knife strike `0x0958DA` reads its attack box from the script payload,
    which lives in the P2 bank window (`read_script_payload_u32` / `_u16`, also used by two other call-outs).
  - The boss turret's tail `0x0A0BA0`: once the link is destroyed, the burst piece `0x03B730` (set-up into
    `0x03B76C`), +0x58 = 1, +0x14 bit 7 and the death reaction `0x08B78E` (a reaction whose body runs in the same frame
    declines, as elsewhere).
  - `tick_actor_animation_track_in_work_ram` allows 32 call-outs per tick (was 8); the boss limb pose script
    `0x0A1948` runs nine in a row.
  - Results: 1500..1699 199/199 (one chain), 1700..3699 1999/1999, 3700..5304 1555/1604 (3753 of 3802, 98.7%);
    chained 3953 -> 4940 (987 frames). Per-handler regression: 60/60 captures PASS (the other session's capture
    `replay_20261217_174936_180672` checked with `--only adee,ae3a`; `0x00AE5C` is not translated).
- Whole-frame lockstep batch 2 (2026-12-17): boundaries 1700..3699 and 3700..5304.
  - Frame runner (`run_native_frame_in_work_ram`), interrupt placement:
    - The wait polls once before its interrupts: a VBlank that arrived after the previous scene hand-off may already
      have set the flag, and such a frame has no wait interrupt.
    - Render-time interrupts in the palette update or the conversions it calls (`0x0809D6..0x0845AD`), in the
      scheduler loop with A6 = the root (`0x002468..0x002477`) or at `0x0015BA` run before the palette update: the
      update sets the ready flag `0x10C247` only at its end, so they flush nothing of this frame.
    - Those after the hand-off spin (`0x07F99A..0x07F9C3`) or after the staging call returned (`0x0015F0..0x00164F`)
      run after the scene staging: their sprite flush sees the staged buffer ready.
    - The capture script tracks both the running actor (recovering it for allocator `0x002344` calls) and the
      1-based `a@<ordinal>` dispatch position within the actor pass, resolving re-visited slot ordering at
      boundary `2248 -> 2249` (`build/allocator_irq_verified_2248`).
    - Known gap: a frame whose first wait VBlank does not set the flag in MAME (boundaries 2663..2670) is not
      modelled yet.
  - Player: the aim changes `0x09583C..0x095896` into the transition `0x0958B2`, the knife `0x0951F2` / `0x09522E`
    (an enemy in reach, `+0x98` bit 0), and the dying fall's end `0x0947F0` (it waits for the director's word
    `0x1013B4` and despawns).
  - Bomb crate `0x05D260` (`0x092676`: ten bombs, at most 99, on foot only) raises the text popup `0x05DF48`
    (`0x05E47E`: one letter actor `0x05E14A` per character of `0x05F15C[kind + 3]`) or, refused, the score popup.
  - Enemy deaths: the common set-up `0x08BA52` (with the floor probe `0x09A21E`, `probe_terrain_floor_in_work_ram`),
    the class tables `0x08B78E` (grounded / airborne) and `0x08B8A2` (`apply_enemy_death_reaction_in_work_ram`), the
    death set-ups `0x08BAE8..0x08BEB0` (`run_enemy_death_setup_in_work_ram`; `0x08BB54` runs `0x08BBB8` and the body
    inline), the states `0x08B87A`, `0x08B91E`, `0x08BD66` and `0x08BBB8`; `0x08BE8C` now re-dispatches a hit.
    Some set-ups branch on the P2 rng call's N flag (its closing `eor.w`), one on D1 as the floor probe leaves it.
  - Structures: the gun break-up `0x0C1AE2` (wreck `0x0C0ADC[+0x6E]`, body `0x08B87A`, burst `0x005096`, smoke
    emitter `0x0C1420`), the part set-ups `0x0C1C08` / `0x0C1CB4` / `0x0C1B9A`, and the call-outs `0x0C1E06`,
    `0x0C1E2A`, `0x0C1E74`, `0x0C1EEA`, `0x0C1EF6`, plus the structure break-up countdown transitions
    (`0x0C166E..0x0C1743`, `0x0C17D6..0x0C1829`, `0x0C1D0A..0x0C1D29`, `0x0C1D6E`, and `0x053662..0x05368A`).
  - Centipede: muzzle `0x0ABF78`, shots `0x0AC008` / `0x0AC01C` / `0x0AC030`, casing `0x0AC1DC`, burst `0x0AC884`
    (floor snap), and the call-out `0x0AE32E`.
  - Others: the grenadier's throw call-out `0x048B18` and grenade `0x048838`, the soldier's throw call-outs `0x0428EA`
    / `0x042918` and run entry `0x0417EC`, the POW item drop `0x04A614`, the countdown expiry `0x06FF92`, the set-ups
    `0x008452`, `0x06B64A`, `0x00AF00`, `0x00AF36`, `0x05E7F4`, and `continue_as` for set-ups that fall into a state
    translated in another runner. `0x003076` (`0x002EA6`) now always refreshes the node (`0x002EDA`).
  - Results: 1500..1699 199/199 (one chain), 1700..3699 (`build/allocator_irq_verified_2248`) 1956/1999 (longest
    chain 909 consecutive frames from 1700 -> 2609, stopping at `0x1024FC` `0x08CE16`),
    3700..5304 (`replay_20261217_142206_192391`) 1465/1604: 3620 of 3802 Mission 1 frames (95.2%) match as single
    steps.
  - Whole-frame lockstep continuation (`2496..2583` chain closure, 2026-12-17):
    - Player HUD header clear/redraw (`player_hud_header_clear` P1 `0x098F84..0x098FA9` and `0x099340..0x099385`; data
      `player_hud_header_strings` `0x098ECA..0x098F29`) when `+0x84 == 0`: fills the `16x3` fix rect at `+0x72` with
      `0x0320` via `plan_fix_fill_rect` (precondition/trap: VRAM address >= `0x7500`), draws header strings at `+0x74`
      (`0x098ECA`/`0x098EE8`) and `+0x76` (`0x098F06`), sets `+0x87 |= 0x04`, `+0x89 = 0xFF`, and zeroes `+0x7A`.
    - Stage-swap apply (`stage_swap_apply` P1 `0x053692..0x0537D5`; data `stage_swap_sprite_config` `0x053178..0x0531A5`,
      `stage_swap_height_records` `0x053240..0x053267`): runs LSPC sprite config script `0x053178`, copies the `0x26`-byte
      camera template `0x10E76A` to layers `0x10C538`/`0x10D5BE`/`0x10E644`/`0x10E6CA`, positions `0x10E644`, sets up and
      redraws all four layers with their descriptors/height records, adjusts `0x10E644` `+0x26/+0x28 = 0x78` and `0x10C538`
      `+0x80 |= 0x08`, enables all four layers, clears palette flash `0x10C246`, and despawns self.
    - Ambusher controller setup (`ambusher_controller_setup` P1 `0x059844..0x05990F`: guards `+0x6E != 0`, clears `+0x7C`/
      `+0x7A`, sets `+0x7B = 2`, shifts `+0x70`, spawns two `0x05995A` children with records `0x0596F2`/`0x0596E6`, enters
      `0x0598F8` which draws bounded RNG `[0, 0x1E) + 0x14` into `+0x78` and falls through into `0x059910`), ambusher part
      setup (`ambusher_part_setup` P1 `0x05995A..0x0599DF`: hurtbox `0x059824`, palette `0x92`, depth `0x8820`, X offset
      table `0x059830`, floor snap, script `[+0x74]`, falls through into `0x0599E0`), and ambusher pop-up start
      (`ambusher_popup_start` P1 `0x059A26..0x059A3D`: script `[+0x74+4]`, falls through into `0x059A3E`).
    - Destructible prop setup (`destructible_prop_setup` P1 `0x059CF2..0x059D7F`; data `destructible_prop_hp_table`
      `0x0F77A8..0x0F77E9`): difficulty HP `+0x4E` from `0x0F77A8`, hurtbox `0x059BC2`, palette `0x95`, depth `0x8800`,
      script `0x059BDA`, floor snap, terrain probe, dynamic terrain slot `0x059B92`, interaction registry `0x059BB4`, and
      falls through into `0x059D80` (note: destruction path `+0x14` bit 7 inside `0x059D80` remains untranslated and
      declines).
    - Animation opcode `0x14` callback dispatch (`src/recomp/stage_data.cpp`) now routes `0x0008091C`
      (`select_actor_front_lspc_layer_in_work_ram`) and `0x0008093E` (`select_actor_back_lspc_layer_in_work_ram`),
      unblocking the GO prompt `0x0BE1E6` script `0x0BDC6A` at boundary `2497`.
    - Frame runner (`src/recomp/frame_runner.cpp`, `run_native_frame_in_work_ram`): tracks the last dispatched non-`before_actor`
      actor (`last_actor_a6`, `last_actor_ordinal`) so multiple VBlank interrupts firing inside the same long-running
      actor invocation (e.g., four VBlanks during `0x053692` layer redraw at boundary `2497`) apply cleanly in order
      without re-scanning the actor list.
    - Verified on `build/allocator_irq_verified_2248`: all 6 routines and 4 data tables exercised and matched bit-for-bit
      against MAME (`2496` HUD header clear, `2497` stage swap & GO prompt `0x08091C`, `2536`/`2537` ambusher controller &
      parts, `2563` destructible prop, `2582` ambusher pop-up).
  - Whole-frame lockstep continuation (`2583..2609` chain closure & `2624` prop debris landing, 2026-12-17):
    - SV-001 spawn and idle entry (`sv001_spawn_setup` P1 `0x06ACFC..0x06AD61`, `sv001_enter_idle` P1
      `0x06AD62..0x06ADA1`, `sv001_spawn_in_arrow` P1 `0x06BBBA..0x06BBD7`): initializes depth `0x8810`, hurtbox
      `0x069B60`, floor snap (`0x09A01C`), animation table `0x069BFC`, mount offset `(-16, 0)` at `+0x76`, spawns
      smoke/cannon part `0x0738F8` (`d0 = 0x0E`, `+0x6C = actor + 0x76`, `+0x70 = 0`), sets open hatch `+0x7A = 0x0380`;
      on idle entry clears hit/death flags, acquires palette `0x03FF`, selects animation script 2 (`0x06B6D2`), spawns
      vacant indicator arrow child `0x06BABE` (`vehicle_in_arrow_setup` P1 `0x06BABE..0x06BAFF`: script `0x06B950`,
      palette `0x03AD`, depth `0xFFF1`, offset `(-3, 0x28)` -> falls through into `0x06BB00`), and falls through into
      `0x06ADA2`.
    - Vehicle smoke/cannon part setup (`vehicle_smoke_part_setup` P1 `0x0738F8..0x073971`; data
      `vehicle_smoke_part_tables` P1 `0x0738D8..0x0738F7`): reads signed byte offset pair `(+0x6C)` relative to parent,
      initializes motion (`0x002EA6`), sets `+0x7A` and palette from `0x0738D8`/`0x0738F0` indexed by `+0x70`, defaults
      `+0x71 = 2` and `+0x73 = 5`, initializes script `0x073154`, and transitions to `0x073972`.
    - Destructible prop destruction and debris cascade (`destructible_prop_standing` `0x059D90..0x059DF3`, despawn tail
      `0x059E1A..0x059E31`, `rock_scatter_spawn_prop` P1 `0x0CA7DC..0x0CA7FB`, `rock_scatter_spawn_core` P1
      `0x0CA724..0x0CA7BB`, `destructible_prop_debris_spawner` P1 `0x059ECC..0x059F53`,
      `destructible_prop_debris_piece_setup` P1 `0x059F54..0x059FCD`, `destructible_prop_debris_piece_land` P1
      `0x05A03C..0x05A061`; data `destructible_prop_debris_table` P1 `0x059E32..0x059ECB`): on `+0x14` bit 7 set in
      `0x059D80`, clears hurtboxes, spawns debris spawner `0x059ECC` at `(0, 0x10)` with `3 + (rng & 1)` pieces,
      scatters 16 falling rocks `0x0CA68C` under `0x1013EC` with RNG velocity/variant (`0x0CA63C`/`0x0CA66C`), spawns
      blast `0x0050AE` at depth `0x1001`, and advances to `0x059E1A` (sound `0x102E`, `release_dynamic_terrain_slot`,
      `despawn_self`). The spawner picks a bitmask `0x059EC4[rng(7)]` and emits `+0x6E` debris pieces `0x059F54` from
      16-byte entries `0x059E32` into `0x059F44` (`despawn_self` when `+0x70 == 0`); each piece acquires palette
      `0x00A3`, sets horizontal flip from `+0x30` sign, picks animation speed `0x059EB2` -> `0x059FCE`, and on landing
      (`0x05A03C`) zeroes velocity and falls through into `0x05A062`. (Note: destructible prop non-zero `+0x70` wait in
      `0x059F44` stays active without additional side effects until children finish.)
    - Verified on `build/allocator_irq_verified_2248`: boundaries `2583`, `2584`, `2597`, `2598`, and `2624` match MAME
      bit-for-bit, extending the consecutive chain from `1700` to **909 frames** (`1700 -> 2609`, stopping at
      `0x1024FC` `0x08CE16`).
  - Whole-frame lockstep continuation (`2609..2645` chain closure & `2657` prop overlay clear, 2026-12-17):
    - Terrain segment work-RAM probe (`probe_terrain_segment_from_offset_in_work_ram`, P1 `0x09A18E..0x09A1D1` /
      `terrain_probe_segment_from_offset`): configures `0x10C356..0x10C35F`, sweeps segment `(start_x, start_y) -> (end_x, end_y)`
      in `actor +0x28/+0x2C` via `0x0982E2`, commits scratch `0x10C366`/`0x10C376`/`0x10C3B0`, and returns `D6` flags.
    - Breakable armoured prop setup, children, and terrain overlay writer (`breakable_prop_armoured_setup` P1
      `0x053E26..0x053EC5`, `prop_part_mirror_setup` P1 `0x054026..0x05405B`, `prop_platform_setup` P1
      `0x0540C4..0x0540E9`, `apply_terrain_overlay_in_work_ram` P1 `0x09B664..0x09B751`; data
      `breakable_prop_armoured_hp_table` P1 `0x0F973C..0x0F977D`, `prop_platform_overlay_tables` P1
      `0x05422A..0x054299`): sets HP `+0x4E` / half-threshold `+0x74`, hurtbox `0x0541B8`, palette `0x46E`, depth `0x87E8`
      with `0x003094`, spawns mirror child `0x054026` at `(0, 0)` and platform child `0x0540C4` at `(0, 0x80)` (`0x0540C4`
      floor-snaps via `0x09A01C`, probes `0x099D0E`, writes overlays `0x05422A`/`0x05425E` into the `0x10C538`/`0x10D5BE`
      terrain grid via `0x09B664`, and falls through into `0x0540EA`). Updated `0x0540EA` so destroyed parent (`+0x14` bit 7)
      always updates the dynamic slot first and then clears overlays (`0x054244`, `0x05427C` via `0x09B664`), releases the
      dynamic terrain slot (`0x098956`), and transitions to `0x053BDA`.
    - Patrolling grenadier branch setup (`patrol_grenadier_setup_branch` P1 `0x06711C..0x067131`, `patrol_grenadier_setup`
      P1 `0x067154..0x06722B`; data `patrol_grenadier_hp_table` P1 `0x0F7CF4..0x0F7D35`): sets `+0x72 = 3`, guards
      `+0x6C <= 1`, initializes flags/timers/depth `0x8800`, HP `+0x4E` from `0x0F7CF4`, hurtbox `0x065AAC`, interaction
      registry `0x065AD4`/`0x065AE2` (`0x0783F4`), palettes `0x9C`/`0x9D`/`0x1D` plus `0x002E00(0x30B)`, refreshes motion,
      faces right when `X < 0xA0`, snaps to floor (`0x09A01C`), and falls through into `0x06722C`.
    - Charging rebel setup (`charging_rebel_setup` P1 `0x08C310..0x08C4AF`; data `rebel_difficulty_scales` P1
      `0x0F97E4..0x0F9929`): initializes `+0x7A`, palette `0x20E`, depth `0x8820`, difficulty-scaled `+0x6E`/`+0x70`
      (`0x0F9866`/`0x0F97E4`), facing, and branches on `+0x6C == 0` into `0x08C496` -> `0x08C4B0` or floor-snaps (`0x09A01C`)
      into `0x08C39C` -> `0x08C442` (advance toward wait with `0x08CA9C` attack check and `0x08C628` tail).
    - Rebel sunbathe/startle state machine & steering/target helpers (`rebel_sunbathe_setup` P1 `0x08CE16..0x08CE23`,
      `rebel_sunbathe_common_init` P1 `0x08CBE6..0x08CCC9`, `rebel_sunbathe_mode_dispatch` P1 `0x08CE86..0x08CF57`,
      `rebel_sunbathe_steering_update` P1 `0x08C6B6..0x08C865`, `rebel_sunbathe_target_sense` P1 `0x08C866..0x08CA8B`,
      `rebel_sunbathe_idle_and_startle` P1 `0x08E010..0x08E16F`, `rebel_sunbathe_tick_tail` P1 `0x08E180..0x08E1CF`,
      opcode `0x14` callback `enemy_palette_reset_default` P1 `0x08B736..0x08B74B`; data `rebel_sunbathe_idle_tables` P1
      `0x08DFF8..0x08E00F`, `rebel_sunbathe_cull_boxes` P1 `0x08E170..0x08E17F`): note P2 `0x2E0050` N-flag tests (`8c9b6`,
      `8ca04`) read bit 15 of the XOR-updated lag word in work RAM. Known unreached declines on Mission 1 path: fallback
      `D7` surface branch inside `0x08CE86`, airborne `0x08D95A` branch inside `0x08E03A`, and `EnemyDeathReaction::run_body`
      inside `sunbathe_tail`.
    - Verified on `build/allocator_irq_verified_2248`: all 16 Mission 1 stops (`2609..2623` and `2657`) match MAME bit-for-bit,
      raising single-step parity on `1700..3699` to **1972/1999** (**3636/3802 = 95.6%** overall) and extending the
      consecutive native chain from boundary `1700` to **945 frames** (`1700 -> 2645`, stopping at `0x103954` `0x06ADA2`).
  - Whole-frame lockstep continuation (`2645..2955` SV-001 boarding & combat/overrun closure, 2026-12-17):
    - Overrun wait VBlank IRQs (`src/recomp/frame_runner.cpp`): run all `during_wait` VBlanks before calling
      `poll_and_finish_frame_vblank_in_work_ram`, handling slow VBlanks (`0x42` scanline timers) that finish with
      `0x10008D = 0xFF` and deliver a back-to-back pending VBlank at `PC = 0x001656` on `RTE` before `0x001650: bclr #7, 0x10008D`
      (boundaries `2663`, `2664`, `2669`).
    - SV-001 boarding, turret setup, and player vehicle-ride entry (`vehicle_record_claim` P1 `0x0D4070..0x0D4103`,
      `vehicle_board_configure` P1 `0x0D414A..0x0D41A5`, `sv001_boarded_setup` P1 `0x06AE5A..0x06AEA1`,
      `sv001_turret_setup` P1 `0x06B594..0x06B60D`, `player_vehicle_ride_entry` P1 `0x094804..0x09482D`,
      `player_upper_state_reset` P1 `0x092A48..0x092A63`; data within `tank_tables` P1 `0x069B4C..0x069BF3` plus
      `sv001_turret_anim_tables` P1 `0x06A0E4..0x06A0F3`; fixed `tank_tread_dust_callbacks` P1 `0x06B548..0x06B593`): `0x06ADA2` selects the closer boarding slot (`0x0D3F20` + RNG
      tie-break), claims the vehicle record (`0x10E882`/`0x10E8A6`), configures vehicle HUD (`0x10C314`/`0x10C318`), and enters
      `0x06AE5A` (which spawns `0x06B594` inheriting motion via `0x003076 -> 0x002EA6 -> 0x002EDA`, allocates hull/turret
      palettes, and falls through to `0x06B00A -> 0x06B020`); `0x094804` initializes seat flags/upper body and enters `0x09482E`.
    - Charging rebel attack & death reaction (`rebel_charge_attack` P1 `0x08C566..0x08C589`, opcode `0x14` callback
      `enemy_palette_reset_alt_08b720` P1 `0x08B720..0x08B735`, and `apply_enemy_death_reaction_in_work_ram` on `+0x14` bit 7
      in `0x08C442`/`0x08C4B0`/`0x08C58A` tail `0x08C61A`).
    - Breakable armoured prop destroy & map redraw (`armoured_prop_destroy` P1 `0x053FB2..0x053FFD`,
      `armoured_prop_redraw_map` P1 `0x054138..0x054169`, `spawn_sixteen_debris_pieces` P1 `0x00631E..0x006321`; data
      `armoured_prop_destroy_emitter` P1 `0x0541FA..0x05420B`, `armoured_prop_destroy_map` P1 `0x05430C..0x05431B`): sound
      `0x1035`, 16 debris `0x005C10`, emitter `0x0541FA`, window-clipped map redraw on `0x10E6CA` and `0x10D5BE` via `0x096C10`,
      script `0x054348`, and fallthrough to `0x053FFE`.
    - Effect setups (`slug_effect_73c70_setup` P1 `0x073C70..0x073C93`, `slug_effect_d04f0_setup` P1 `0x0D04F0..0x0D051F`) falling
      through into `0x073C94` and `0x0D0520`.
    - Verified on `build/allocator_irq_verified_2248`: boundaries `2645`, `2646`, `2654`, `2658`, `2663`, `2664`, `2669`, `2773`,
      and `2819` all match MAME bit-for-bit, raising single-step parity on `1700..3699` to **1981/1999** (**3645/3802 = 95.9%**
      overall) and extending the consecutive native chain from boundary `1700` to **1255 frames** (`1700 -> 2955`, stopping at
      `0x103D44` `0x05DDB4`).
  - Whole-frame lockstep closure (`2955..3699` -> **1999/1999 (100.0%)** unbroken chain `1700 -> 3699`, 2026-12-17):
    - **SV-001 bomb crate vehicle allow (`vehicle_ammo_grant_check` P1 `0x0D41A8..0x0D4255`):** inside `0x05D260`, permits
      on-foot (`record_word == 0`) or vehicle types `2` (SV-001) and `5` to collect bombs cleanly (`D1 = 0`, carry clear);
      other vehicle types continue to decline cleanly. Precondition: `collector_d0 < 2`.
    - **Auto-animated scenery & flying debris (`auto_scenery_53cea_setup` P1 `0x053CEA..0x053D0F`, entry `0x053CF0` preserving
      `+0x76`; `debris_variant_56b8` P1 `0x0056B8..0x0056C3` index `0x13`, palette `0x020A` -> `0x00597C`):** falls through into
      `0x053D10` and `0x005A48` respectively. Unknowns: unused `D0`/`D1` entry variants beyond `0x11..0x16` outside this path.
    - **Alternate prisoner setup (`prisoner_alt_setup_ae3a` P1 `0x00AE3A..0x00AE5B`):** sets depth `0x8800`, `+0x13` bit 2,
      `+0x91 = 1`, `+0x93 = 0xFF`, then shares `0x00AE78..0x00AEFF` into `0x00AF00`. Precondition: valid P1 difficulty tables.
    - **Centipede manager, head, body, destroy & blast chain (`centipede_manager_setup` P1 `0x0AC8F0..0x0AC95F`,
      `centipede_head_spawn_init` P1 `0x0AC9F8..0x0ACA07`, `centipede_body_wait_setup` P1 `0x0ACB6E..0x0ACC29`,
      `centipede_wait_delay_init` P1 `0x0ADF8A..0x0ADF99`, `centipede_mirrored_part_setup` P1 `0x0ABE08..0x0ABE57`,
      `centipede_segment_destroy` P1 `0x0ACDA2..0x0ACDE1`, `bonus_score_mark_award` P1 `0x05E8F2..0x05E98D`,
      `centipede_segment_burst` P1 `0x0AD086..0x0AD13D`, `centipede_blast_launch_setups` P1 `0x0AD13E..0x0AD1EF`; data tables
      `centipede_manager_delay_table` P1 `0x0F7F2A..0x0F7F6B`, `centipede_body_hp_table` P1 `0x0F7E64..0x0F7EA5`):**
      covers full spawn (`+0x70` `0x0AC9F8` heads -> immediate fallthrough into `0x0ACA08`), body wait/flash setup +
      `0x0ABE08` mirror child, and segment kill cascade (`0x05E8F2` score/mark `0x05E7F4`, stage rebase `0x00305A`, smoke vent
      `0x005EEC`/`0x0AE464`, four quadrant `0x0AD1F0` blast emitters, `0x1021` SFX, `0x005096` burst -> `0x00535E`).
      Preconditions: `head` count `1..32`, valid grandparent manager slot, valid P2 polar LUT.
    - **Mission 1 boss entry, stage layer init & attached parts (`boss_hull_entry_wait` P1 `0x09F3C0..0x09F3D5`,
      `boss_bgm_delay_spawn` P1 `0x0D7A80..0x0D7AA7`, `boss_bgm_fade_setup` P1 `0x0D7AA8..0x0D7AD9`, `boss_bgm_stage_index` P1
      `0x0D7AFE..0x0D7B41`, `boss_hull_spawn_setup` P1 `0x09F3D6..0x09F46B`, `boss_hull_layer_init` P1 `0x0A1166..0x0A1221`,
      `boss_hull_state_init` P1 `0x0A1222..0x0A12B9`, `boss_hull_palette_reset` P1 `0x09F8F2..0x09F8FD`, `boss_hull_bob_clear_x`
      P1 `0x09F976..0x09F97F`, `boss_hull_bob_clear_y` P1 `0x09F980..0x09F989`, `boss_wing_turret_setup` P1 `0x0A022E..0x0A027D`,
      `boss_engine_part_setup` P1 `0x0A0320..0x0A0397`, `boss_ambient_effect_setup` P1 `0x0A061A..0x0A063B`,
      `boss_ambient_effect_pos_copy` P1 `0x0A0688..0x0A069D`, `boss_door_part_setup` P1 `0x0A0040..0x0A0073`; data tables
      `boss_bgm_fade_table` P1 `0x0D7B42..0x0D7B55`, `boss_hull_hp_table` P1 `0x0F0012..0x0F0023`, `boss_engine_hp_table` P1
      `0x0F0054..0x0F0065`, `boss_hull_phase_table` P1 `0x0F0066..0x0F0077`):**
      handles BGM fadeout spawn/fallback, full `0x10C538` foreground boss hull layer takeover (hide sprites, clear 4 KiB
      terrain grid & 2,048 SCB1 VRAM words, `0x0A287A`/`0x0A28B6` initial rect draw, priority 3), boss state init & fallthrough
      into `0x09F46C`, four child setups (`0x0A022E/38 -> 0x0A027E`, `0x0A0320/2A -> 0x0A0398`), ambient exhaust (`0x0A061A ->
      0x0A063C`), and boss door (`0x0A0040 -> 0x0A0074`). Known unreached paths: late boss phase transitions beyond `3699`.
    - **Verified on `build/allocator_irq_verified_2248`:** **1,999 / 1,999 single steps (100.0%, 0 unsupported, 0 byte diffs)**
      and **1,999 unbroken consecutive native frames (`1700 -> 3699`) in 1 single run** (**3,663 / 3,802 = 96.3%** across Mission 1
      overall).
  - Boss mid-fight closure (`3700 -> 3863` -> **2,163 unbroken consecutive frames from `1700`**, 2026-12-17):
    - **Boss door reinforcement cycle & low-HP turret pair spawner (`boss_door_open_init` P1 `0x0A0092..0x0A0121`,
      `boss_door_close_wait_init` P1 `0x0A0168..0x0A0173`, `boss_door_close_anim_init` P1 `0x0A0192..0x0A01A7`,
      `boss_door_closed_gate_init` P1 `0x0A01C2..0x0A01DF`, `boss_door_spawn_wave` P1 `0x0A0E74..0x0A0F47`,
      `boss_turret_spawn_pair` P1 `0x0A0936..0x0A09CB`, `boss_turret_init` P1 `0x0A09CC..0x0A09D5`; data tables
      `boss_door_diff_ptrs_a` P1 `0x0A2A6A..0x0A2A89`, `boss_door_spawn_table` P1 `0x0A2A92..0x0A2AA5`,
      `boss_door_diff_tables_0` P1 `0x0F0540..0x0F084F`, `boss_door_diff_tables_1` P1 `0x0F0914..0x0F0A5B`):**
      reconstructs full door open -> timed wave spawns (`0x0A0E8C` -> `0x040CE0/E/FC` placed via `0x002FFA`) or
      low-HP (`+0x99 == 8`) twin `0x0A09CC`/`0x0A0AD0` turrets -> close wait -> close anim -> reinforcement gate
      (`0x0A01E0`) -> `0x0A0200` -> `0x0A005E`.
    - **Boss hull damage-bit break, homing sparks & wing smoke (`boss_hull_damage_break` P1 `0x09FE44..0x09FF3B`,
      `boss_hull_damage_burst` P1 `0x0A13CC..0x0A145D`, `boss_homing_spark_init` P1 `0x0A06AC..0x0A0709`,
      `boss_homing_spark_style` P1 `0x0A0850..0x0A08A1`, `boss_wing_smoke_init` P1 `0x09FFAA..0x09FFF1`,
      `boss_wing_smoke_tick` P1 `0x09FFF2..0x0A003F`; data tables `boss_homing_spark_tables` P1 `0x0A2BDE..0x0A2BFB`,
      `boss_wing_smoke_6140` P1 `0x0A2B0A..0x0A2B1B`):**
      processes `0x09FDB0..0x09FDE0` bit diffs (`+0x72 ^ +0x74`), spawning 4x `0x0A06AC` sparks (`0x0A0850` 5-style RNG,
      overlapping `+0x7C/+0x7E` polar target -> `0x0A070A`), SFX `0x1023`, wing smoke emitters `0x09FFAA -> 0x09FFF2`
      on bits `0` / `0x0A` (`SYNTHETIC`: bits `0`/`0x0A` not reached in the Mission 1 recording), and grouped/single
      `0x0A12BA` stage-layer redraws (`0x0A2A21`/`0x0A2A26`).
    - **Ridden SV-001 rider release (`vehicle_release_rider` P1 `0x0D410C..0x0D4149`):** implements `0x06B76A` exit
      conditions (`0x10C31C`, destroyed hull reason `0`, grounded Down+Jump reason `1`) -> `0x0D410C` -> `0x06AD62`
      -> `0x06ADA2` (`SYNTHETIC` for `0x0D410C` until player vehicle-exit `0x09482E` at frame `3864` is translated).
    - **Verified on `replay_20261217_142206_192391` (`3700..5304`) & `allocator_irq_verified_2248` (`1700..3699`):**
      **1,999 / 1,999** on `1700..3699` and **1,510 / 1,604** on `3700..5304` (**3,708 / 3,802 = 97.5%** across Mission 1
      overall; **2,163 unbroken consecutive frames `1700 -> 3863`**).
- Existing ticks wired into native dispatch:
  - The ladder actor `0x0875B2` uses `tick_ladder_actor_in_work_ram`. It now reports the
    yield's next actor after a despawn and is run on a copy of work RAM.
  - The terrain-parent watcher `0x09A310` uses `tick_terrain_parent_watcher_in_work_ram`; an
    inactive parent despawns it through `0x0023B0`.
  - Results: 69 Mission 1 dispatches (ladder ×39, watcher ×30) matched complete work RAM.
- Small spawned effects (`run_small_effect_actor_in_work_ram`, `is_small_effect_actor_handler`).
  - Projectile spawn `0x00487E` (`0x00487E..0x0048B9`, `0x00492C..0x00499B`):
    - It requests sound `0x108C` and sets `+0x78 = 0x7E90`, the speed `+0x70 = 0x100000`,
      animation `0x003DB8` and palette `0x03D6` (`0x086098`).
    - Shared set-up (`0x00492C`): `+0x76 = 3`, `+0x13` bit 5 set and bit 0 clear,
      `+0x64`/`+0x1E = 0xE000`, and the velocity from the P2 polar helper (`0x2E0506`) at
      angle `+0x6C`.
    - `+0x6D`/`+0x6E` hold the angle in 16 and 64 sectors, rounded up (`+0x0F` / `+3`) when
      angle bit 5 is set.
    - It then continues as the projectile body `0x0049DC` in the same frame.
  - Attack-list effect `0x004FC2` (`0x004FC2..0x00501F`):
    - While the list at `+0x80` (P1 or work RAM) has a non-zero box, it attacks with that box
      (`0x077F98`; only the no-hit result is translated) and advances the cursor.
    - It refreshes motion, steps the animation, and despawns at the animation's end or when
      `+0x3C + 0x20 >= 0x180` or `+0x40 - 0x100 >= 0x140` (unsigned).
  - Scenery cull `0x053C18`/`0x053BDA` (`0x053BDA..0x053BE5`, `0x053C18..0x053C3F`, box
    `0x05417A`):
    - It applies the depth follow-up (`0x003094`: for `+0x64` in `0x8xxx`,
      `+0x1E = +0x64 - +0x40`), refreshes motion and steps the animation.
    - Off screen and moving away (`0x0030B2`) switches it to `0x053BDA`, which sets `+0x14`
      bit 7 and despawns.
  - Bouncing object `0x00B976` (`0x00B976..0x00B985`, physics `0x00BE7A..0x00BF09`, cull
    `0x00BB0E` with box `0x00C23A`):
    - Friction moves `+0x30` toward zero by `0xE00`. A positive velocity below `0xE00` is kept;
      a negative one always gains `0xE00`, even past zero.
    - Gravity takes `0x1000`, then `0x099D62` takes `0x5000` more and runs the
      terrain-collision entry.
    - First landing (`+0x13` bit 6 with `+0x5E` clear): it clears the bit, sets `+0x14` bit 3
      and `+0x5E = 1`, and bounces with `+0x34 = -(+0x34) asr 1`. The animation speed `+0x26`
      gains a random `0..0x1FF` (P2 RNG `0x2E007C`) minus `0x80`.
    - A second landing despawns it. Otherwise the animation steps, and leaving the screen while
      moving away (`0x0030B2`) despawns it.
- Mission director actor `0x08F6D4` (`run_mission_director_actor_in_work_ram`). The prefix is
  `0x08F6D4..0x08F88B`; after it the per-frame tail `0x08F95C` runs as
  `run_mission_frame_in_work_ram`.
  - A set `0x10C327` clears `0x10C326`. Outside the in-game mode (`0x100088 != 2`) only the
    tail runs.
  - Game over: with no continue countdown (`+0x78 == 0`), `0x098D2C` reports that nobody is
    playing when:
    - no player is in state 2 (`0x10FDB6`/`0x10FDB7`), and
    - the records `0x10127A`/`0x101322` are both 0 or 3.

    If `0x000AFA` then reports no active or pending player, the game-over sequence
    `0x08F88C` follows (declined).
  - Time display (`0x098DAA`, digit tiles `0x098D96`), drawn only while the HUD is enabled
    (`0x10C51F`):
    - Normally the high byte of the time word `+0x70` is drawn as two 2×2 fix blocks at
      `0x7243`/`0x7283` (`0x078B98`, each block followed by the `0x8200` address write).
    - `0xFF` draws the 4×2 block `0x5904` instead.
  - Time countdown:
    - It applies while a player is alive (`0x08FE7C`: active and `+0x14` bit 7 clear), or the
      object `0x1011F4` is inactive or has `+0x8B` set (`0x098C4A`).
    - In that case the mission-clear flag `0x10C31D` leads to `0x08F71C` (declined).
    - Otherwise the time word drops by 2 per frame. It does not drop while interaction is
      inhibited (`0x10C521`), while `0x10C322` is set, when the timer is off (`0x10F003`), or
      when the time is `0xFFFF` (no limit).
    - Reaching 2 or less takes the time-up path `0x08F792` (declined).
  - Continue countdown `+0x78`:
    - It drops by 5 per frame. Below `0x780`, a start press (raw input byte `+1` bit 5 of a
      player in state 2, `0x08FCBA`) drops it instead to the previous `0x100` boundary plus
      `0x80` (`(+0x78 & 0xFF00 | 0x80) - 0x100`, clamped to 0).
    - `+0x76` keeps the old value.
    - While it is non-zero and nobody has continued (state 1), the timer is on and
      interaction is not inhibited, the actor:
      - requests sound `0x10D4` when the countdown's high byte changes;
      - sits at (`0xA0`, `0x170`) with `+0x12 = 0xFE`, `+0x1E = 0xFFFF` and `+0x1C` from the
        P2 sine table `0x2E0086` (index = the doubled low byte, `0x80` on signed overflow,
        minus 1 and clamped at 0);
      - selects the front sprite layer (`0x08091C`) and steps its animation.
  - A tail that needs a camera-script host command declines the whole frame.
  - Results:
    - Attract: 26 dispatches matched complete work RAM and 120 LSPC register writes.
    - Mission 1: 47 dispatches matched complete work RAM and 1,166 LSPC register writes
      (time drawing and camera layer uploads). In 43 of them the time counted down.
    - The continue countdown never ran in either capture (the recording has no game over),
      so it is translated but not yet verified against MAME.
- Attached parts (`run_attached_part_actor_in_work_ram`, `is_attached_part_actor_handler`). These actors
  follow their parent (`+0x0C`) or a linked object (`+0x6C`).
  - `0x06B60E` (`0x06B60E..0x06B649`, `0x06B6D2..0x06B6ED`):
    - It refreshes motion, then despawns (`0x0023B0`) when parent `+0x83` is set.
    - Otherwise it copies parent `+0x1E` and `+0x7A`. When parent `+0x74` differs from its own,
      it takes it and starts animation `[+0x70][index]`. Then the animation steps.
  - `0x0A027E` (`0x0A027E..0x0A031F`, tables `0x0A1688`/`0x0A1694`):
    - The pose is 1 when the linked object's `+0x72` bit (0, or 11 when `+0x7D` is set) is
      set, and 2 when its `+0x7A` bit (0, or 1) is set; otherwise 0.
    - A new pose restarts the animation from the table chosen by `+0x7D`. Motion refreshes,
      the animation steps, and linked `+0x98` bit 6 despawns the part.
  - `0x0C1B7A`: parent `+0x8F` set → subtree despawn (`0x0023D4`); otherwise refresh and
    animate.
  - `0x0C1C50` (`0x0C1C50..0x0C1CB3`):
    - Parent `+0x14` bit 7 despawns it. Otherwise it copies parent `+0x82`, and a new,
      non-negative parent `+0x7A` restarts animation `0x0C0EC6`.
    - It refreshes motion, steps the hit flash from the parent (`0x002DD6`) and the
      animation. The animation's end despawns it.
  - `0x0C1CE8`: refresh and animate; at the animation's end it sets parent `+0x5E = 0xFF` and
    despawns.
  - Partial handlers. Only these paths are translated; the rest are declined:
    - `0x0C17A0` idles (refresh, animate) while parent `+0x91` is clear, then switches to
      `0x0C17C0`, which counts `+0x8A` down. Reaching zero (`0x0C17D6`, a sound request and
      launch) is declined.
    - `0x0C18DA` idles while parent `+0x5F` is clear. The other path calls code in P2
      (`0x2E053E`) and is declined.
  - `0x0ABE58` (`0x0ABE58..0x0ABEC3`):
    - Parent `+0x5F` despawns it. Otherwise it copies parent `+0x94` and `+0x13` bit 0.
    - A value above 7 mirrors to `0x0E - value`; with its own `+0x5E` set, bit 0 also flips.
    - Then it refreshes motion and steps the hit flash and the animation.
  - `0x07013A` (`0x07013A..0x07016F`): it steps the animation unless `+0x5F` is set and parent
    `+0x70` bit 3 is set. Parent `+0x5E = 0xFF` switches it to `0x070170`.
  - `0x070170`/`0x07017C` (`0x070170..0x0701ED`, box `0x0704C4`) flies away from the point
    (`0xA0`, `0x190`):
    - `0x070170` clears the speed `+0x76` and switches to `0x07017C`.
    - Each frame the speed grows by `0x1FF`; when it would go negative it holds at `0x7FFF`.
    - The angle to the point comes from the P2 atan2 (`0x2E053E`, `p2_atan2_byte`), turned
      half a circle (`+0x80`).
    - The P2 polar helper (`0x2E0506`, P2 file `0x1E0506`, `p2_polar_vector`) scales the
      sine/cosine table `0x2E0086` by the speed into `+0x30`/`+0x34`. It is the byte-angle twin
      of the grounded projection `0x2E0522`.
    - Motion advances (`0x002F46`) and the animation steps. Leaving the screen while moving
      away (`0x0030B2`) despawns it.
  - Results:
    - 261 Mission 1 dispatches matched complete work RAM: `0x06B60E` ×13, `0x0A027E` ×61,
      `0x0ABE58` ×20, `0x0C17A0` ×9, `0x0C17C0` ×11, `0x0C18DA` ×3, `0x0C1B7A` ×7, `0x0C1C50`
      ×40, `0x0C1CE8` ×53, `0x07013A` ×60, `0x070170` ×17, `0x07017C` ×7.
    - 2 `0x0C17C0` samples reached the untranslated launch path and were declined with RAM
      unchanged.
- `run_native_actor_segment_in_work_ram` (`native_actor_segment`, P1 `0x00246E..0x002477`,
  reference-observed for the bounded cases below) composes the original post-handler continuation with the native actor registry. It
  follows the link of the returned A6 after each handler, accumulating ordered LSPC writes and
  stopping before a caller-selected actor boundary, an unknown or rejected handler, an invalid
  link, or the dispatch limit. The returned cursor permits retrying the pending actor. Each
  rejected handler normally runs on a private RAM copy; earlier successful handlers remain committed.
  The frame runner explicitly selects in-place dispatch instead, consistent with its existing
  partial-frame-on-failure contract. A rejected handler may then leave partial RAM changes and
  its caller must stop or restore a snapshot outside the runtime. The
  host supplies valid ROMs, BIOS values, scheduling and a suitable boundary, and must submit the
  returned writes in order. `check_actor_dispatch.py --segment` matched 142 one-handler Mission 1
  segments across indexed-limit, mission-wait, credit and player-HUD actors, including 1,119
  LSPC writes and work RAM outside stack/interrupt scratch. `check_actor_segment_chain.py`
  matched 35 consecutive two-handler segments from an aligned replay: 25 dead-slot pairs and
  10 `0x00A2F6`-to-dead-slot pairs; none emitted LSPC writes. A later capture matched 53
  gameplay pairs and 450 LSPC writes with `--terrain-scratch`; this additionally excludes the
  solver scratch documented in `check_terrain_entry.py` (a difference at `0x10C36B` occurs without
  that exclusion). The same capture also matched nine eight-actor segments with 360 ordered LSPC
  writes and five twelve-actor segments with no LSPC writes. All five stopped at the recorded
  root actor `0x1010A4` with handler `0x0015BA`. Other actor sequences, execution of the root
  handler after the boundary, and exact interrupt timing remain unverified; the helper does not
  run the root frame, interrupts or audio.
- Structure setup (`structure_spawn_setup`, P1 `0x0C1526..0x0C15DD`) allocates three `0x0C1866`
  children and two `0x0C1756` children, initializes their fields and the parent, and draws one RNG word.
  The following camera wait (`structure_camera_wait`, P1 `0x0C15DE..0x0C15F5`) compares the signed
  camera word at `0x10E7A0` with parent `+0x6C`, restores parent `+0x67` from `+0x92` when reached,
  and falls through to the existing arena trigger. These paths require a valid object list, free-list
  state, RNG state and actor address. One aligned Mission 1 dispatch of the setup matched complete
  work RAM and resume A6 against MAME, with four interrupt-written bytes excluded. Allocation failure
  and unobserved camera/lock combinations remain unverified; the dispatcher may decline invalid states.
  Unit tests cover the spawned children and the camera gate.
- Structure part setup (`structure_part_spawn_setup`, P1 `0x0C1756..0x0C179F`) assigns palette `0x472`,
  initializes position relative to `0x10C538`, selects a sprite layer, sets depth and animation `0x0C13C6`,
  then executes the existing `0x0C17A0` state. It requires valid palette, parent and animation state;
  unobserved palette failures and animation paths are unverified. Two aligned Mission 1 dispatches
  matched MAME work RAM and resume A6, excluding eight interrupt-written bytes. A synthetic unit test
  also checks the setup.
- Structure cannon setup (`structure_cannon_spawn_setup`, P1 `0x0C1866..0x0C18D9`) loads two palette
  slots, difficulty-dependent health, the `0x0C1D7A` hurtbox, position table `0x0C13D0`, and animation
  table `0x0C0AD0`. It falls through to the idle path `0x0C18DA..0x0C18F3`, which refreshes and animates
  while parent `+0x5F` is zero. The nonzero branch (`structure_cannon_launch`, P1
  `0x0C18F4..0x0C1943`) aims with the P2 atan and polar helpers, requests sound `0x1074`, and runs the
  existing rising state `0x0C1944` in the same dispatch. It requires valid P2 math tables, the indexed
  target table and sound queue. The launch matched the recorded chained frames, excluding the established
  stack and terrain scratch regions. Invalid or unsupported states are declined.
  Preconditions include valid object, parent, palette, RNG, ROM table and animation state; unobserved
  table indices and allocation failure are not verified. Three aligned Mission 1 setup dispatches matched
  MAME work RAM and resume A6, with twelve interrupt-written bytes excluded. A synthetic test covers idle
  and invalid-input decline.
- Prisoner ground setup (`prisoner_ground_setup`, P1 `0x00ADEE..0x00AE39`) snaps to the floor, assigns depth
  and enters the common setup (`0x00AE78..0x00AEFF`), which resets palettes, takes three difficulty values
  from `0x0F8F76..0x0F8FAB`, clears state bytes and schedules `0x00AF00`. The native path currently accepts
  only `+0x72 == 0xFFFF`; other values require the untranslated event-spawn branch and decline without
  committing RAM. It requires valid actor, terrain, palette, ROM and RNG state; unusual failures and other
  entry variants remain unverified. One captured setup matched MAME work RAM and resume A6, excluding
  four interrupt-written bytes. A synthetic unit test covers the declined event-spawn path.
- Mission timer grant actor (`mission_timer_grant_actor`, P1 `0x08FD06..0x08FD3D`) reads the already
  fingerprinted soft-DIP time table and, unless it returns `0xFF`, writes `(seconds << 8) | 0xFF` to
  `0x1013B4`, then unlinks and yields. The calculation in D1 does not affect that ROM write. Preconditions
  include a valid actor list and P1 image; synthetic tests cover finite, unlimited and missing-ROM cases.
  The observed path matched the chained MAME frame, excluding the established stack and terrain scratch regions.
- Debris entries `0x0056D0..0x0056E7` use the shared launch `0x00597C..0x005A47`: the ROM-selected
  animation and cull pointers at `0x006674..0x00667B` and `0x0066E8..0x0066EF`, palette `0x20B`, three RNG draws, velocity,
  gravity and flip flags, then the existing `0x005A48` falling-debris tick in the same dispatch. It requires
  valid palette, ROM, RNG, terrain and animation state. Other variants of the shared launch are not exposed;
  invalid RNG is declined transactionally and covered by a synthetic test. Twenty `0x0056D0` dispatches
  matched MAME work RAM and resume A6, excluding interrupt-written bytes; both variants also matched in
  chained whole-frame replay with the established stack and terrain scratch exclusions.
- Mission actor wait (`mission_actor_wait`, P1 `0x08F52C..0x08F533`, reference-observed for the
  non-expired cases below): decrement the
  actor's `+0x76` word with 16-bit wraparound; an original value of zero branches to `0x08F534`,
  otherwise to the mission-frame tail `0x08F95C`. The actor wrapper composes the non-expired path
  with the independently fingerprinted mission-frame implementation; expiry and unsupported tail
  paths are declined transactionally. It requires a valid even work-RAM actor and the original ROMs.
  Unit tests cover the decrement, branch and rejected expiry. Nine non-expired Mission 1 actor
  dispatches matched work RAM outside stack/interrupt scratch, resume A6 and LSPC writes; expiry
  has not been observed in the native wrapper and remains unsupported.
- Indexed-limit actor (`indexed_limit_actor`, P1 `0x05E104..0x05E149`, reference-observed for the
  bounded case below): the handler
  indexes work RAM at `0x105C8C + 2 * actor[0x84]` and compares its unsigned word with the
  16-bit wrapping sum of `actor[0x7E] + 4`. A smaller sum despawns the actor subtree; otherwise
  `actor[0x81] == 0` despawns only the actor, and a nonzero byte leaves it active. The work-RAM
  actor list must be valid for either despawn path; unsupported list layouts are declined without
  mutation. Unit tests cover equality, wraparound and both despawn decisions. In 102 natural Mission 1
  dispatches (99 keep-alive and three self-removal), work RAM outside stack/interrupt scratch,
  resume A6 and LSPC writes matched with `check_actor_dispatch.py`; subtree removal remains synthetic. The origin and lifetime
  of the indexed limits and unobserved game situations remain to be established.
- Credit display actor (`run_credit_display_actor_in_work_ram`, P1 `0x08EC88..0x08EC95` and
  `0x08E986..0x08E9BD`). It runs every mission frame.
  - While object `0x101344` is active (`0x0022D4`), it copies `0x10C313` into `+0x70`.
  - When that byte is nonzero now and was nonzero last frame, and Soft-DIP `0x10FD91` bit 1
    is set (`0x0013B2`), it redraws the credit HUD (`0x002478`) with D0 = `0x709D`, D2 =
    `0x737D` and attribute 3.
  - Per credit slot it draws `"CREDIT    "` or `"CREDITS   "` (BCD ≥ 2) with `0x078E7C`. It
    then steps back two columns and draws two compact hex digits (`0x078C88`; a leading zero
    is skipped).
  - A single slot draws at D2, not D0. The static `plan_credit_hud_draw` models the single
    slot at D0 and places the digits at `label - 0x40` instead of after the label; the
    actor translation does not use it.
  - Each character is one `0x078BD2` call, which makes three LSPC writes: `0x3C0000` = VRAM
    address, `0x3C0002` = tile, then `0x3C0000` = `0x8200`.
  - Credits come from `0x100004` (AES, `0x10FD82` clear), `0x10FE00` (`0x10FE80` set) or the
    BIOS backup RAM `0xD00034` (MVS). The MVS bytes are host state (`NativeActorHost`).
  - Unsupported (rejected without writes): the object inactive (`0x08ECEE` teardown), the
    rising edge of `0x10C313` (`0x08E5FC`, the "INSERT COIN" draw), escape codes, and MVS
    credits without host state.
  - Results: 44 Mission 1 dispatches (MVS credits from the BIOS bytes) matched complete work
    RAM and every LSPC write in order. The actor does not run in attract mode.
- Player HUD actor, steady state (`run_player_hud_actor_in_work_ram`, P1 `0x099306..0x099345`,
  `0x099386..0x0994DF`, `0x0997A8..0x0997AF`, `0x099800..0x0999F9`).
  - There is one actor per player:
    - `+0x6C` = the player;
    - `+0x6E` = the player actor;
    - `+0x74`/`+0x76` = the Fix VRAM bases.
  - Each frame it checks the player actor is active and that `0x10C51F` (HUD enabled) is set. When the
    header has not yet been drawn (`+0x84 == 0`, `0x098F84`), it clears the `16x3` fix rect at `+0x72` with tile
    `0x0320`, draws the player label `0x098ECA`/`0x098EE8` at `+0x74` and row labels `0x098F06` at `+0x76`, sets `+0x87`
    bit 2 and `+0x89 = 0xFF`, and zeroes `+0x7A`. It then draws:
    - lives `+0x82` (compact decimal `0x078D08`, attribute `0x103`);
    - the score, 7 BCD nibbles of `0x10E86E`/`0x10E878` (`0x078C3C`), where the skipped high
      nibble of the first byte disables zero blanking;
    - ammo (`0x092324`): padded decimal (`0x078CA0`), or the infinity glyphs `0x098F2A` in a
      vehicle or at `0xFFFF`;
    - the bomb icon when the type class changes (`0x098F40`, or `0x098F34`/`0x098F4C` for
      types ≥ 3, with 5 = `0x098F4C`), then the bomb count (`0x09234C`).
  - A number that changed this frame toggles bit 0 of `+0x87` and is drawn with attribute
    `0x303` when the bit was clear. Ammo and bombs share the bit, so an unchanged bomb count
    clears it again in the same frame.
  - Vehicle gauge `0x099800`:
    - It uses `0x0D4378` with D1 = 0: carry for vehicle kinds 1, 3 and 4. The record is
      `0x10E882`/`0x10E8A6`: `+0x18` health, `+0x14` maximum.
    - The ratio `health·0x3000/max` goes to `+0x7C`. Bit 3 of `+0x87` marks a falling value.
    - The shown value `+0x7A` moves toward it: by at most `0x200` per frame when rising, and by
      ¾ of the gap when falling.
    - It is drawn as 8 tiles `0xA5`, 6 × `0xA6..0xAE`, `0xAF` with palette `0x6B`. Palette
      `0x7B` blinks every 8 frames below `0x1800`.
    - When not in a vehicle it clears `+0x7A`/`+0x7C` once, and draws once more.
  - Segment bar `0x099974`: `0x105BDA`/`0x105BDE`, clamped to 14, is drawn as filled `0x0310`
    and empty `0x0320` tiles from `0x707C` (rightward) or `0x749C` (leftward), only when it
    changed (`+0x89`). The gauge and the bar write `0x3C0000` as longs (address, tile).
  - With `0x10C51F` clear it only clears `+0x84` and `+0x8B`.
  - Unsupported (rejected without writes):
    - the player actor inactive (`0x099284`, the respawn path);
    - header fill VRAM address `>= 0x7500` (trap check in `plan_fix_fill_rect`);
    - vehicle-query traps.
  - Results: 45 Mission 1 dispatches matched complete work RAM and every LSPC write in order
    (lives, score, ammo with flashing, bombs). None of the sampled frames drew the vehicle
    gauge or a changed segment bar. A sampling run biased to a visible gauge (`+0x7A ≥ 1`)
    found none, because the recorded player never boards a vehicle. Those two paths are
    covered by unit tests only.
- Native actor dispatch now returns the handler's LSPC register writes in program order
  (`NativeActorDispatchResult::lspc_writes`). It takes `NativeActorHost` (BIOS `0xD00046`,
  and the MVS credit bytes when known).
  - The sampler records the three BIOS bytes as six hex digits.
  - `check_actor_dispatch.py` compares the handler's non-interrupt LSPC writes with the
    native list. Before this change it rejected any such write.
- Native actor dispatch (`dispatch_native_actor_in_work_ram`, `is_native_actor_handler`) routes
  one frame-loop dispatch by the handler at `+0x00` to whichever translation exists.

  `check_actor_dispatch.py` (Lua `reference_actor_dispatch.lua`) is a generic checker for any
  handlers with native translations:
  - `--handlers` lists the handlers to sample. Entry points (`--entries`) and dispatches whose
    word at an offset reaches a value (`--word 6e:c8`) are always taken.
  - It compares all of work RAM, including the render buffer, and the resume A6.
  - Mission 1 replays use `--trace-actor-dispatch HANDLERS`.
  - Results for the GO prompt: 51 attract dispatches (30 at or past the prompt threshold) and
    80 Mission 1 dispatches passed.

- Actor census (`--trace-actor-census`, `actor_census.py`): once per frame, it walks the
  dispatched actor list and counts actors per handler.
  - The Mission 1 replay has 577 distinct handler addresses and 465,628 actor-frames.
  - The native handlers now make 68.1% of those actor-frames natively dispatchable. Earlier
    values, each measured before the named work:

    | Native share | Measured before |
    | ---: | :--- |
    | 27.2% | the projectile body |
    | 33.3% | the credit display and the player HUD |
    | 39.1% | the effects and debris |
    | 43.6% | the ambient effects and the flying chunk |
    | 51.9% | the attached parts |
    | 57.9% | the mission director |
    | 60.7% | the ladder, terrain watcher, enemy fall and death family, bound prisoners, emitters, structure states and linked chain |
  - The census counts a handler as native even when some of its paths are declined (for
    example the `0x0C17C0` launch).

  Two sampler hazards were found and fixed:
  - MAME 0.273 runs an `-autoboot_script` twice. The newer samplers now return early on the
    second load, as `record_mission1.lua` already did.
  - A tap callback that reads its own tapped address re-enters itself. It must set `suppress`
    before reading.
  - `object_has_child_in_work_ram` (`object_has_child`, `0x0022B4..0x0022C1`), `object_is_parent_active_in_work_ram`
    (`object_is_parent_active`, `0x0022C2..0x0022D3`), `object_is_active_in_work_ram` (`object_is_active`,
    `0x0022D4..0x0022E3`), `allocate_object_under_parent_in_work_ram` (`object_allocate_under_parent`,
    `0x002344..0x00234D`), `unlink_and_free_object_in_work_ram` (`object_unlink_and_free_self`, `0x00234E..0x0023AF`),
    `plan_object_despawn_self_and_yield` (`object_despawn_self_and_yield`, `0x0023B0..0x0023B9`),
    `free_object_descendants_in_work_ram` (`object_free_descendants`, `0x0023BA..0x0023D3`),
    `plan_object_despawn_subtree_and_yield` (`object_despawn_subtree_and_yield`, `0x0023D4..0x0023D7`),
    `replace_root_object_handler_in_work_ram` (`object_replace_root_handler`, `0x0023D8..0x0023F5`),
    `free_root_object_in_work_ram` (`object_free_root_actor`, `0x0023F6..0x00240D`),
    `free_root_object_children_in_work_ram` (`object_free_root_children`, `0x00240E..0x002433`),
    `free_root_object_subtree_in_work_ram` (`object_free_root_subtree_and_self`, `0x002434..0x00245B`),
    `plan_object_frame_loop_step` (`object_run_frame_loop`, `0x00245C..0x002477`),
    `plan_credit_hud_draw`
    (`credit_draw_hud_entry`, `0x002478..0x0024DF`, using P1 range `credit_hud_ascii_strings` at `0x0024E0..0x0024F5`),
    `read_credit_slot_bcd` (`credit_read_slot_bcd`, `0x0024F6..0x00252D`), `check_credit_slot_can_start`
    (`credit_check_slot_can_start`, `0x00252E..0x002583`), and `build_credit_startable_mask` (`credit_build_startable_mask`,
    `0x002584..0x00259B`): reconstruct the Core Actor Pool lifecycle runtime (child/parent/active
    predicates, deferred-unlink cascading free-list reclamation, root-actor trap #15 guards, stack-save frame scheduler loop
    at `0x001010A4` / `0x00105AD4`) and MVS/AES Credit HUD & Start-Eligibility queries (`0x100004`/`0xD00034`/`0x10FE00` BCD
    credit counters, `"CREDIT    "` vs `"CREDITS   "` Fix-layer draws, BIOS `0x00C00450` check buffer `0x10FDB0`, `0x100088 == 2`
    shared-slot override, and 2-bit startable mask), closing **`P1 0x0022B4..0x0026B5` (`1,026` zero-gap bytes)** right into
    `initialize_sound_queue`. Precondition: external cleanup callbacks (`0x002150`, `0x0021B8`), BIOS `CREDIT_CHECK` (`0x00C00450`),
    Fix draw helpers (`0x00078E7C`/`0x00078C88`), and `stack_sp` yield jumps remain caller-managed; covered by `stage_tests`,
    `credithuddraw`, `creditreadbcd`, and `creditstartmask`.
    The scheduler continuation requires the caller to execute the selected handler first and pass its
    resulting A6, including the adjusted A6 returned by a yield. It then reads `+8` from current RAM
    and selects the next handler; the earlier plan's `next_actor_a6` is only a snapshot and must not
    be used after a handler mutates the list. Both actor addresses must be valid aligned work-RAM
    objects. Handler execution, frame termination and actual stack switching remain caller-managed.
    `run_object_frame_in_work_ram` composes these steps over the same fingerprinted P1
    `0x00245C..0x002477` loop: it saves the supplied stack value, calls a host-supplied native
    handler for each selected address, and follows the post-handler A6 and updated link. The callback
    must implement each selected handler, report the A6 that the original handler would return or
    yield, and explicitly report frame completion. The dispatch bound, invalid-address rejection,
    missing-callback result and callback interface are host safety mechanisms, not ROM behavior.
    This composition has synthetic coverage including a handler that modifies the list; it is not
    yet wired to a complete native handler registry or compared end to end against the recording.
  - `continue_object_frame_loop_in_work_ram` (`object_frame_loop_continuation`, P1 `0x00246E..0x002477`,
    reference-observed): After the selected handler returns or yields, reads the updated next link
    from its resulting A6 and selects the next handler from work RAM; the saved stack value is passed
    through. In a silent full Mission 1 replay, `check_mission_object_frame.py` compared 9,978
    completed continuations from 81 returned actor addresses and 254 handlers: selected A6 and
    handler matched the following original dispatch. The trace samples at most one per frame and
    observes only monitored actor slots. It does not compare handler execution, stack switching,
    condition codes or arbitrary memory; invalid addresses and the mutating-list case are synthetic.
  - `plan_terrain_grounded_unbounded_entry` (`terrain_grounded_collision_unbounded_entry`, `0x099EE2..0x099EEB`),
    `evaluate_terrain_grounded_step_or_rollback` (`terrain_grounded_step_or_rollback`, `0x099FDC..0x09A01B`),
    `apply_terrain_snap_to_floor` (`terrain_snap_to_floor_unbounded` `0x09A01C..0x09A061` and `terrain_snap_to_floor_bounded`
    `0x09A062..0x09A069`), `find_terrain_spawn_floor_x` (`terrain_find_spawn_floor_x`, `0x09A06A..0x09A11B`),
    `evaluate_terrain_probe_ledge_step` (`terrain_probe_ledge_step`, `0x09A11C..0x09A18D`),
    `plan_terrain_probe_segment_from_offset` (`terrain_probe_segment_from_offset`, `0x09A18E..0x09A1D1`),
    `evaluate_terrain_probe_wall_hit` (`terrain_probe_wall_hit`, `0x09A1D2..0x09A21D`),
    `evaluate_terrain_probe_floor_distance` (`terrain_probe_floor_distance`, `0x09A21E..0x09A28B`),
    `plan_terrain_query_point_offset` (`terrain_query_point_offset`, `0x09A28C..0x09A2C3`),
    `apply_terrain_place_child_at_offset` (`terrain_place_child_at_offset`, `0x09A2C4..0x09A30F`),
    `tick_terrain_parent_watcher_in_work_ram` (`terrain_parent_watcher_tick`, `0x09A310..0x09A321`),
    `spawn_terrain_parent_watcher_in_work_ram` (`terrain_spawn_parent_watcher`, `0x09A322..0x09A34B`),
    `evaluate_terrain_probe_dual_pass_to_target` (`terrain_probe_dual_pass_to_target`, `0x09A34C..0x09A3A7`),
    `compute_terrain_vector_angle_word` (`terrain_vector_to_angle_word`, `0x09A3A8..0x09A3C9`), and P2 `p2_atan2_byte`
    (`0x1E053E..0x1E059F`, using P2 `p2_atan2_log_atan_tables` at `0x1E0306..0x1E0505`, all `Static and synthetic`):
    reconstruct the shared terrain collision entry/rollback/snap suite, spawn floor search (`-3`/`+3` across screen X
    `0x001C..0x0123` for 7 consecutive floor hits), two-pass ledge probe (`0x435B = 0xFF`, `dy = -|dx| - 8 px`),
    segment/wall/floor/point/dual-pass terrain probes with dynamic surface origin adjustment, projectile/child offset
    placement (`masked d6 & 0x15`), `0x000E`-slot-guarded parent watcher lifecycle, and P2 log-atan2 vector angle conversion,
    closing contiguous **`P1 0x099D74..0x09A3C9` (`1,622` zero-gap bytes)**. Precondition: external terrain driver calls
    (`0x0982E2`, `0x0987D2`, `0x098822`), motion refresh (`0x002ED6`), and yield despawn (`0x0023B0`) remain caller-supplied
    or callback-driven; covered by `stage_tests`, `terrainrollback`, `terrainplacechild`, `terrainfloordist`, `p2atan2`, and
    `terrainvectorangle`.
  - `clear_motion_node_in_work_ram` (`motion_node_clear`, `0x002E7C..0x002EA5`, reference-observed),
    `init_actor_motion_node_integer_in_work_ram` (`motion_node_init_actor_integer`, `0x002EA6..0x002EC3`),
    `init_motion_node_fixed_in_work_ram` (`motion_node_init_fixed`, `0x002EC4..0x002ED5`),
    `resolve_actor_motion_node_address` (`motion_node_refresh_actor_entry`, `0x002ED6..0x002ED9`),
    `evaluate_terrain_vertical_no_surface` (`terrain_vertical_no_surface`, `0x0979A0..0x0979A7`),
    `evaluate_terrain_vertical_conditional_flat` (`terrain_vertical_conditional_flat`, `0x0979A8..0x0979D7`),
    `find_matching_terrain_surface_at_point` (`terrain_find_matching_surface_at_point`, `0x098770..0x0987D1`),
    `query_terrain_point_occupied` (`terrain_query_point_occupied`, `0x0987D2..0x098821`),
    `run_terrain_snap_to_floor_core` (`terrain_snap_to_floor_core`, `0x098822..0x09894D`),
    `clear_actor_dynamic_terrain_slot_index_in_work_ram` (`dynamic_terrain_slot_clear_actor_index`, `0x09894E..0x098955`),
    `release_dynamic_terrain_slot_in_work_ram` (`dynamic_terrain_slot_release`, `0x098956..0x098995`),
    `init_all_dynamic_terrain_slots_in_work_ram` (`dynamic_terrain_slots_init_all`, `0x098996..0x0989BB`),
    `tick_all_dynamic_terrain_slots_in_work_ram` (`dynamic_terrain_slots_tick_all`, `0x0989BC..0x0989E1`),
    `attach_or_update_dynamic_terrain_slot_in_work_ram` (`dynamic_terrain_slot_attach_or_update`, `0x0989E2..0x098A75`),
    `enable_interaction_inhibit_in_work_ram` (`interaction_inhibit_enable`, `0x098C14..0x098C23`), and
    `disable_interaction_inhibit_in_work_ram` (`interaction_inhibit_disable`, `0x098C24..0x098C39`, others `Static and synthetic`):
    reconstruct work-RAM motion node initialization/clearing (`0x002E7C..0x002ED9`, joining `refresh_motion`), vertical
    conditional/no-surface shape helpers, point-in-terrain matching and occupancy sweeps, the multi-step floor-snap core
    (`0x098822` with `0x003C` solid-interior skip and `0x0004` primary stage `0x0010E76A` rebase), the full 8-slot dynamic
    terrain registry (`0x0010C3B6` stride `0x2C`, attach/update/release/2-frame cooldown/trap guard), and interaction
    inhibit control (`0x0010C521`, `0x00101278`, `0x00101320`), closing contiguous `P1 0x09756E..0x097E07` (`2,202` B),
    `P1 0x0982E2..0x098C0F` (`2,350` B), and `P1 0x002E7C..0x002F59` (`222` B). Precondition: external `refresh_motion`
    (`0x002EDA`), cell decode/shape eval callbacks (`0x0974BC`, `0x09756E`, `0x09782A`), and `0x00078168` remain caller-managed;
    covered by `stage_tests`, `terrainvertcondflat`, `terrainpointmatch`, `terrainpointocc`, and `dynterrainslotdemo`.
    `tools/check_motion_clear_reference.py` seeds all 38 bytes at `0x1010CC` with `0xA5` during the first
    original clear store (PC `0x002E82`), and checks both boundary sentinels plus all node bytes at
    the final word store (PC `0x002EA4`): the first 36 bytes are zero, the final two still contain
    `0xA5`, and the pending word store has data zero and mask `0xFFFF`. A later sample confirms the
    38-byte result and preceding sentinel match `motionclearcontrolled` in both recorded instances.
    The following sentinel can change during later startup, so its boundary check is made at the last
    clear store. This controlled case does not independently observe every store, flags, all addresses
    or caller behavior.
  - `init_dual_credit_slot_flag_in_work_ram` (`init_dual_credit_slot_flag`, `0x000800..0x00083B`),
    `init_soft_dip_copy_byte_in_work_ram` (`init_soft_dip_copy_byte`, `0x00083C..0x000847`),
    `run_cartridge_user_entry_in_work_ram` (`cartridge_user_entry`, `0x000848..0x000A13`),
    `apply_player_slot_transition` (`player_slot_transition_apply`, `0x000B64..0x000B85`, using P1 range
    `player_slot_transition_table` at `0x000B54..0x000B63`),
    `set_lspc_auto_anim_speed_in_work_ram` (`lspc_set_auto_anim_speed`, `0x000D5E..0x000D91`),
    `get_lspc_auto_anim_speed_from_work_ram` (`lspc_get_auto_anim_speed`, `0x000D92..0x000DAB`),
    `reset_irq_handlers_to_nop_in_work_ram` (`irq_handlers_reset_to_nop`, `0x000DAC..0x000DC3`),
    `test_lspc_mode_bit15` (`lspc_mode_test_bit15`, `0x000DC4..0x000DD9`),
    `copy_memory_bytes` (`memory_copy_bytes`, `0x000DDA..0x000DE5`),
    `test_aabb_overlap` (`aabb_overlap_test`, `0x000DE6..0x000E63`),
    `insert_sorted_array_element` (`array_sorted_insert`, `0x000E64..0x000EB1`),
    `read_bios_active_player_mask` (`bios_active_player_mask`, `0x000EB2..0x000ED1`),
    `plan_irq_vblank_in_work_ram` (`irq_vblank_handler`, `0x000EDC..0x000F53`, now reference-observed through
    the composition below),
    `plan_irq_hblank_in_work_ram` (`irq_hblank_handler`, `0x000F54..0x000FAD`, the level-2 LSPC timer
    interrupt despite its name; now reference-observed through the composition below),
    `plan_irq_timer_ack_and_vblank_in_work_ram` (`irq_timer_ack_and_vblank`, `0x000FAE..0x000FB9`), and
    `build_fix_layer_clear_plan` (`fix_layer_clear_screen`, `0x000FBA..0x000FF5`, all otherwise `Static and synthetic`):
    reconstruct the Neo Geo `USER` vector dispatcher (`0x000848`: cold boot AES/MVS, `req=1..3` eye-catcher/title/game
    init, MVS `0x00D00100` bootleg check to `0x000BA2`, dual-slot & soft-DIP setup, IRQ vector init), 4x4 player-slot
    transition matrix (`0x000B54`), LSPC auto-anim speed & IRQ NOP utilities, `0x000DE6` 16-bit wrapping AABB overlap
    test, sorted array element insertion (`0x000E64`), BIOS active-player mask (`0x10FDB6/7`), VBlank/HBlank/Timer IRQ
    dispatchers (`0x000EDC..0x000FB9`), and the 1,280-cell Fix-layer screen clearer (`0x7000..0x74FF`), closing
    contiguous **`P1 0x000800..0x000BA1` (`930` B)** and **`P1 0x000D5E..0x000FF5` (`664` B)**. Precondition: external
    init callees (`0x000CBC3E`, `0x0008723C`, `0x000786AC`, `0x0000298C`, `0x00080960`, `0x000021C6`, `0x0000259C`,
    `0x00001404`), VBlank tick (`0x00001450`), BIOS vectors (`0x00C00438..0x00C0044A`), and LSPC VRAM commits remain
    caller-managed; covered by `stage_tests`, `aabboverlap`, `playerslottrans`, `lspcautoanim`, and `cartuserentry`.
  - `run_irq_vblank_with_host_in_work_ram` and `run_irq_timer_with_host_in_work_ram` compose the
    interrupt handlers in ROM order around host services (`IrqHandlerHost`). The plan functions
    above set `0x100001` before the callees run and omit the register restores. VBlank (vector
    `0x64` → `0x000EDE`; vector `0x6C` → `0x000FAE` acknowledges with 6 and joins at `0x000EE6`):
    1. Write `0x3C000C` = 4.
    2. If `0x10FD80` bit 7 is clear, jump to BIOS SYSTEM_INT1 (`game_running = false`).
    3. Otherwise save the `0x100010` VRAM-address and `0x100014` P2-bank mirrors.
    4. Call the user callback `[0x100006]`, the game tick `0x001450` and BIOS SYSTEM_IO
       `0xC0044A`.
    5. Write `0x3C0004 = 0` and set `0x100001` to `0xFF`/`0` from bit 3 of the `0x3C0006` read
       (the 50 Hz flag the raster shimmer reads).
    6. Restore `0x100014` (also to `0x2FFFF0`) and `0x100010` (also to `0x3C0000`).

    The timer interrupt (vector `0x68` → `0x000F54`) acknowledges with 2 and returns when
    `0x10FD80` bit 7 is clear. Otherwise it saves the mirrors, acknowledges, calls `[0x10000A]`,
    then performs the same `0x3C0004` write and restores. Unit tests cover the BIOS paths, ack 4/6,
    the PAL flag, the call order, mirror restores, a failing callee and the timer path.
    `check_irq_vblank.py` (Lua `reference_irq_vblank.lua`) samples complete interrupts from the
    `0x3C000C` acknowledge to the final `0x3C0000` restore. `recomp_probe irqvblank` reruns each one
    from its entry image with native callees:
    - user callback `0x000DAC` (rts) or the raster shimmer `0x0537EC`;
    - the hardware VBlank game tick;
    - nested timer interrupts through `run_irq_timer_with_host_in_work_ram` with the `0x053A9E`
      callback, run in the phase where the reference took them (after the callback, after the
      tick, or after SYSTEM_IO);
    - BIOS SYSTEM_IO, which is outside the cartridge: its work-RAM writes come from the trace.

    In 60 attract-mode interrupts (46 running the shimmer callback, 415 nested timer
    interrupts), all work-RAM bytes matched except call-frame scratch within 384 bytes below the
    entry SP. Also matched in order: 19,514 handler, callback and timer register writes and 6,914
    tick logical LSPC writes. Palette words, the final bank, tick watchdog writes and sound commands
    matched too. For the 323 timer interrupts that arrived during the tick, the restored
    `0x2FFFF0` and `0x3C0000` values are whatever the tick held at that instant (the tick changes
    `0x100014`); native runs them after the tick, so those two words are masked. The first
    attempt failed exactly there. With `--replay` the check reads a Mission 1 replay made with
    `mission1_capture.py replay --trace-irq-vblank` (every 211th interrupt, every 17th with the
    shimmer callback). There, 60 interrupts (37 with the shimmer callback, 464 nested timer
    interrupts, 357 during the tick) matched the same way: 16,314 register writes, 8,020 tick LSPC
    writes, 96 palette words, 120 watchdog writes and 2 sound commands. Not observed: a timer interrupt preempting the shimmer VBlank
    callback (such samples would be excluded and reported), the vector `0x6C` entry, and a
    callback other than `0x000DAC`/`0x0537EC`.
  - `begin_pause_vblank_wait_in_work_ram` (`pause_wait_palette_start`, P1 `0x0016AE..0x0016BD`,
    reference-observed in a controlled case) executes one separately fingerprinted palette frame update
    (`0x082462..0x0845AD`) and then returns the current pause-wait branch target. The caller supplies
    the P2 ROM data required by the palette update, handles its returned watchdog/video work, and
    must call this once at the original call site; subsequent wait polls use `pause_vblank_wait_target`
    without repeating the palette update. If the bounded palette update rejects ROM data it may have
    already mutated work RAM, and the wait target is not returned. `stage_tests` covers one fading
    case with a pending flush. In one forced pause with four fade steps and no pending flush,
    `check_frame_pause_controlled.py` compared the selected `0x10921A..0x10C247` RAM range and wait
    target after the original call, using the supplied P2 ROM; those results matched. Hardware
    watchdog writes, other work RAM, intermediate writes, interrupts and other palette states are
    outside that controlled comparison.
  - `resume_pause_and_continue_wait_in_work_ram` (`pause_resume_continue_wait`, P1
    `0x001658..0x00170D`, reference-observed in a controlled case) runs a bounded post-VBlank resume iteration and,
    if the root remains paused, returns the next wait decision without repeating the palette update.
    Its input, P1/P2 data, host video callback, VBlank delivery and trap preconditions are those of
    the composed routines. Earlier writes remain if a later ROM-data check fails or callback throws.
    `stage_tests` checks that a still-paused iteration preserves the fade state.
    `check_frame_input_pause_controlled.py` compares one controlled still-paused iteration from
    the VBlank resume through the next wait: selected input/root bytes, palette slot/shadow/fade
    RAM, video-register write and branch target matched. Intermediate watchdog writes, timing, other inputs and
    arbitrary interrupt schedules remain outside that comparison.
  - `resume_pause_and_run_frame_in_work_ram` (`pause_resume_frame_composition`, P1
    `0x001658..0x00170D`, reference-observed in a controlled case) composes the bounded wait-resume commit, a
    synchronous host video-register write, and the palette-aware input/root sequence. Preconditions:
    the preceding `0x082462` call and VBlank delivery are caller-managed; the root actor must be
    aligned in work RAM and the host must provide the video callback and any debug/demo data. A
    missing callback, invalid root or counter below two returns before mutation. The video callback
    runs after the counter reset and before player/input processing; exceptions propagate after the
    counter reset. Input failure after the video write is reported in the nested frame result and
    earlier effects remain. `stage_tests` checks this order and the not-ready path. The complete
    composition was compared by `check_frame_pause_controlled.py` after a forced pause: one
    completed wait-to-input-to-root sequence matched 105 selected RAM bytes and the video write.
    That controlled case does not establish other inputs, intermediate bus timing, exceptions,
    hardware side effects, trap handling or arbitrary VBlank timing.
  - `resume_pause_after_vblank_in_work_ram` (`pause_vblank_resume_commit`, P1 `0x001658..0x00166D`,
    reference-observed in controlled pause) copies `0x10008A` to `0x10008B`, clears `0x10008A`,
    and returns the original `0x82000000` long write for the caller to perform at `0x3C0000`. The
    native entry refuses to commit while the counter is below two; this readiness guard is a host
    boundary corresponding to the preceding ROM wait, not a condition inside this ROM span. A
    controlled MAME pause matched the counter bytes and both 16-bit video bus writes for count two.
    Other counts, asynchronous interrupt timing and the caller's actual video write remain unverified.
  - `pause_vblank_wait_target` (`pause_vblank_wait_target`, P1 `0x0016B4..0x0016BD`, reference-observed
    in controlled pause) reads `0x10008A` and returns the original loop target `0x0016B4` for values
    below two, otherwise `0x001658`. The caller must first perform the separate preceding call to
    `0x082462` and arrange actual VBlank updates; this function neither waits nor simulates hardware.
    `check_frame_pause_controlled.py` observed original decisions for counter values 0, 1 and 2;
    other counter values and concurrent interrupt timing have synthetic coverage only.
  - `latch_stage_scroll_layers_in_work_ram` (`stage_scroll_latch_four_layers`, P1
    `0x09AC1E..0x09AC4F`, reference-observed for recorded cases) applies the separately fingerprinted
    `0x097038..0x097057` scroll latch to fixed work-RAM bases `0x10C538`, `0x10D5BE`,
    `0x10E644` and `0x10E6CA` in ROM order. Each reads world-coordinate longs at `+0x14/+0x18`
    and carry byte `+0x25`, then writes signed pixel words at `+0x82/+0x84`. It assumes these
    fixed addresses refer to the original non-overlapping layer fields. `stage_tests` covers all
    four carry combinations. `check_mission_stage_latch.py` matched the eight output words and
    native work-RAM readback on 5,306 completed calls and 2,213 distinct input states from the
    aligned Mission 1 recording. Condition codes, CPU registers and other effects remain outside
    that comparison.
  - `stage_frame_root_scene_with_video_in_work_ram` (`frame_root_scene_stage_handoff`, P1
    `0x0015D2..0x0015F5`, reference-observed for recorded cases) composes the root scene and sprite-stage work,
    submits its ordered logical sprite writes as 16-bit address/data callback pairs at
    `0x3C0000/0x3C0002`, and issues the `0x3A0001` byte handoff only if staging has returned.
    The caller supplies P2 and a synchronous, non-reentrant video sink. Missing sink returns before
    mutations; a rejected stage can retain earlier RAM changes without submitting the partial plan;
    a waiting stage submits its completed writes but does not issue the handoff. Unlike the ROM's
    interleaved memory and video writes, this adapter submits its plan after native staging, so it
    does not model interrupt or callback reentry timing. `stage_tests` covers empty and waiting paths;
    `check_mission_sprite_stage.py --video` matched selected RAM and the ordered scene, sprite and
    handoff writes across 47 sampled calls from the aligned Mission 1 replay. Shadow mode was not
    active in those samples; RAM/video interleaving, callback timing and uncaptured cases remain unverified.
  - `finish_frame_root_sprite_handoff` (`frame_root_sprite_handoff`, P1 `0x0015F0..0x0015F5`,
    reference-observed for recorded inputs) issues the original sprite-stage callee's D0 low byte as a synchronous
    one-byte host write to `0x3A0001`. The caller must supply the returned D0 byte; sprite staging
    now exposes it after a completed (not waiting) return. Missing callback returns false without a
    write, and callback exceptions propagate. `stage_tests` covers the callback contract.
    `check_mission_sprite_handoff.py` matched 47 sampled writes using the D0 byte captured from
    the original stage callee. The native return is separately derived from the ROM's sort cursor;
    `check_mission_sprite_handoff.py` also matched the full returned D0 in all 47 sampled calls,
    covering both draw directions. The return remains unavailable while the original routine waits
    on the other buffer.
  - `begin_frame_root_wait_in_work_ram` (`frame_root_wait_entry`, P1 `0x0015F6..0x00164F`,
    reference-observed for the bounded case below) handles the path that skips the debug HUD: it clears the dead-actor counter
    `0x105AD2`, returns a word write `0x8200` to `0x3C0000`, and hands control to `0x001650`.
    When debug bit 0 is set and the root is running (`0x10008E == 1`), it declines before
    mutation because the HUD branch and its hardware read are not part of this contract. The host
    submits the write and schedules VBlank; unit tests cover accepted and rejected gates. One
    uninterrupted natural MAME call matched work RAM outside stack scratch and the video word
    using `check_frame_wait_entry.py`. CPU registers, interrupt timing, other states and the debug
    HUD path remain outside that comparison.
  - `poll_frame_vblank_wait_in_work_ram` (`frame_vblank_wait_poll`, P1 `0x001650..0x001657`,
    reference-observed for sampled cases) performs one iteration of the frame wait: it clears bit 7 of work RAM `0x10008D`
    and returns `0x001658` if that bit was set, otherwise `0x001650`. The caller supplies a valid
    RAM image and arranges VBlank flag updates between polls. It does not advance time, model an
    interrupt, return condition codes or execute the following counter/video operations. Unit tests
    cover both paths and preserving the other bits. `check_mission_frame_wait.py` matched the byte
    and next branch for 48 sampled polls from the aligned Mission 1 replay, covering both outcomes;
    interrupt timing and condition codes remain outside that comparison.
  - `poll_and_finish_frame_vblank_in_work_ram` (`frame_vblank_wait_and_handoff`, P1
    `0x001650..0x00166D`, reference-observed for the bounded cases below) composes one such poll with the counter handoff: on the ready
    branch it copies `0x10008A` to `0x10008B`, clears `0x10008A`, returns the `0x82000000` video
    write for the caller to submit and continues at `0x00166E`. While waiting it returns
    `0x001650` without touching the counters. The host schedules flag updates and video I/O; this
    helper does not model interrupts, condition codes or the earlier video-register write. Unit
    tests exercise waiting and ready cases. `check_mission_frame_wait.py --handoff` matched the
    flag and counter bytes and both ordered video words for 24 sampled ready-branch handoffs from
    the aligned replay. The continuation PC is ROM-derived; exact interrupt timing and other RAM
    and registers are not compared.
  - `poll_frame_vblank_and_run_input_in_work_ram` (`frame_vblank_input_root`, P1
    `0x001650..0x00170D`, reference-observed for the bounded cases below) connects the poll and counter handoff to the existing
    palette-aware input/root composition, submitting the long video write before input. The host
    supplies a valid root actor, ROM, input and synchronous video sink and schedules VBlank. A missing
    sink or invalid actor returns before mutation; a waiting poll does not run input. A callback
    exception or later failure may leave prior effects. Unit tests cover wait, ready and callback
    ordering. `check_mission_wait_input_root.py` matched the flag/counter bytes, ordered video
    words and 105 selected RAM bytes in 24 sampled unpaused live-input paths from the aligned
    Mission 1 replay. Input ports are captured, and interrupt timing, paused paths, other RAM and
    registers are outside that comparison.
  - `poll_frame_vblank_and_start_pause_wait_in_work_ram` (`frame_vblank_input_pause_wait`, P1
    `0x001650..0x00170D`, reference-observed in a controlled case) additionally starts the pause loop when the input/root path
    requests a VBlank wait. On first entry it executes the reconstructed palette update using P2;
    subsequent paused iterations return the wait target without repeating that update. It inherits
    the underlying actor, input, video sink and scheduling preconditions and may retain earlier
    effects on a later failure. Tests cover waiting before the frame, natural Start-button entry and
    the forced already-paused shape used by the reference case.
    `check_frame_pause_entry_controlled.py` (Lua `reference_frame_pause_entry_controlled.lua`) waits
    for a ready poll at `0x001650` with the root running (`0x10008E = 1`), writes `0x101096 = 0xFF`
    and `0x10109A = 0` in work RAM, and captures complete work RAM there and at the first
    `0x10008A` read at `0x0016B4`, plus all watchdog, system, video and palette-RAM writes and
    interrupt-vector fetches in between. `recomp_probe framewaitpauseentry` runs the native
    composition from the same 64 KiB image with captured input ports and P1/P2. The single case
    took the already-paused tick path (D0 = 0), dimmed the palette and executed the palette
    update with no interrupt in the window. All work-RAM bytes matched except five bytes of
    call-frame scratch within 64 bytes below the entry SP (return addresses the native code does
    not push); the `0x82000000` video write, 257 watchdog kicks, absence of other hardware writes
    and the `0x0016B4` wait target also matched. Natural Start-button entry, interrupts inside the
    window, CPU registers, condition codes and other fade/flush states are not covered.
  - `run_native_actors_to_root_wait_in_work_ram` (`native_actors_to_root_wait`, P1
    `0x0015BA..0x00164F` plus the separately fingerprinted scheduler continuation, synthetic)
    runs the bounded actor/root-render composition and, after a completed handoff, the no-debug
    wait entry. It appends the wait's video word to the ordered host plan. It inherits the
    actor, ROM, VBlank and root-render preconditions; the debug HUD gate may reject after the
    earlier actor and render effects. It stops before polling the VBlank flag. Unit tests cover
    a completed path; combined actor-to-wait reference comparison remains outstanding.
  - `run_native_actors_to_root_render_in_work_ram` (`native_actors_to_root_render`, P1
    `0x0015BA..0x0015F5` plus the separately fingerprinted scheduler continuation) joins the
    bounded native actor segment to the register-independent root render. The caller supplies
    the prior actor cursor, original ROMs, BIOS state, dispatch limit and optional host-signalled
    palette VBlank. Ordered actor and root video writes are returned for the host to submit;
    watchdog work reported by the palette update is not part of that video plan and must be
    handled by the host.
    no hardware timing or audio is scheduled. A missing/rejected actor or dispatch limit stops
    before the root; a root actor whose handler is not `0x0015BA` and unsupported root prerequisites
    also stop before root mutation but keep already
    completed actor work. Later root failures can leave partial RAM, palette and write effects.
    `check_actors_to_root_render.py` matched six 12-actor-to-root paths from an aligned Mission 1
    replay, including selected sprite/layer/palette RAM and 42,392 ordered video writes. No D0/D5
    values were supplied; all six used a captured VBlank flush and none wrote dirty palette slots.
    Other RAM, untouched palette-bank contents, exact interrupt timing and CPU registers were not
    compared. The root still needs shadow mode off and a sprite sort list longer than four bytes.
  - `render_frame_root_without_register_handoffs_in_work_ram` (`frame_root_register_independent`,
    P1 `0x0015BA..0x0015F5`, reference-observed for the bounded cases below) composes the existing root renderer without captured
    D0/D5 when debug shadow mode (`0x10F000` bit 2) is clear and the active sprite sort list has
    more than four bytes. D0 is unused on this shadow branch, and the ROM's quicksort replaces
    D5 before sprite streaming. A null palette pointer means no palette VBlank in the window; a
    non-null pointer signals the same host-coordinated flush as the existing wrapper. Missing sink,
    shadow mode and short lists are rejected before mutation. The caller still schedules VBlank,
    supplies P2 and a synchronous non-reentrant video sink, and handles the root continuation;
    callback exceptions or later palette/staging errors may leave earlier effects applied. With
    `check_mission_root_render.py --register-independent`, 10 uninterrupted and 13 palette-flush
    samples matched selected RAM and 143,068 ordered video writes; the latter also matched 48
    palette-bank word writes with `--palette-bus`. No D0/D5 values were taken from the recording.
    VBlank occurrence remains a captured host input, and exact interrupt timing, other RAM and
    unmodified palette-bank contents are not compared. The short-list and shadow branches need the
    original incoming registers and remain unsupported.
  - `render_frame_root_with_palette_vblank_in_work_ram` (`frame_root_render_with_palette_vblank`,
    P1 `0x0015BA..0x0015F5`, reference-observed for the bounded cases below) is host orchestration of the same root render
    span plus the separately fingerprinted `0x0845AE..0x085E2D` palette VBlank flush. It applies a
    caller-signalled flush after the display prologue and before scene staging; it does not infer
    or schedule interrupts. The caller supplies the palette-bank storage, P2 ROM, captured register
    handoffs and synchronous non-reentrant video sink. This coalesces an interrupt that the original
    may execute inside staging, so bus ordering and arbitrary interrupt timing are not represented.
    Missing sink returns before mutation; later errors may retain prior effects. `stage_tests` covers
    dirty shadow palette transfer and buffer flag clearing. `check_mission_root_render.py --flush`
    supplies the recorded flush occurrence and matched selected sprite/layer/palette RAM and
    88,504 ordered sprite/video writes across 14 samples. With `--palette-bus`, the same samples
    also matched all 48 captured dirty-slot palette-bank word writes. Initial untouched bank
    contents, bank-select writes, coalesced interrupt timing, callback interleaving, other RAM
    and uncaptured cases remain outside the evidence.
  - `render_frame_root_in_work_ram` (`frame_root_render`, P1 `0x0015BA..0x0015F5`, reference-observed
    for the bounded cases below) composes the separately fingerprinted palette/display prologue, four-layer scene
    latch, sprite stage, ordered host video writes and sprite handoff. The caller supplies P2, a
    synchronous non-reentrant video sink, and the actual D0 and D5 low bytes at the original
    callee boundaries; those register handoffs are not yet fully reconstructed upstream. Missing
    sink prevents mutations, while a later failure or callback exception can leave prior RAM and
    video effects applied. Sprite RAM/video writes are not interleaved as on the original CPU.
    `stage_tests` covers an empty frame with a pending palette flush. `check_mission_root_render.py`
    compared 10 sampled calls with no recorded palette-flush interrupt, matching selected sprite,
    layer and palette RAM plus 54,568 ordered video writes. Fourteen other sampled calls were
    explicitly excluded because the original palette VBlank flush interrupted the sequence; the
    native composition does not yet service that interrupt. Captured D0/D5 boundary values,
    watchdog writes, interrupt timing and uncaptured cases remain outside the comparison.
  - `submit_lspc_vram_writes` is host-side presentation plumbing: it forwards an already reconstructed
    ordered list of logical VRAM address/value pairs to a supplied sink. It is not a separate ROM
    routine and is not counted as a translated P1 span. Missing sink returns false without writes;
    sink exceptions propagate and earlier writes remain applied. The sink must not mutate the input
    plan or reenter game logic while it is being consumed. `stage_tests` checks ordering, repeated
    addresses and missing-sink behavior. The host must still translate these logical writes into its
    presentation representation; no video device or hardware emulator is created by this helper.
  - `stage_frame_root_scene_in_work_ram` (`frame_root_scene_and_sprite_stage`, P1
    `0x0015D2..0x0015EF`, reference-observed for recorded cases) calls the bounded shadow/scroll-latch composition,
    then the separately fingerprinted sprite staging routine. The caller supplies the original D0
    and D5 low bytes, the P2 ROM and a synchronous video callback if shadow mode is enabled. The
    staging routine's returned video-write plan must be applied by the caller before later rendering;
    its failure may leave earlier RAM mutations. `stage_tests` covers an empty staging buffer.
    `check_mission_sprite_stage.py --scene` matched the selected scene and sprite-buffer RAM plus
    ordered sprite video writes for 47 sampled calls from the aligned Mission 1 recording. All had
    shadow mode disabled, and one crossed a recorded VBlank boundary; CPU registers, uncaptured RAM,
    timing and actual host submission of the returned plan remain outside this comparison.
  - `begin_frame_root_latched_scene_in_work_ram` (`frame_root_latched_scene`, P1
    `0x0015D2..0x0015E9`, reference-observed for the recorded case) composes the optional shadow write with the
    separately fingerprinted and observed four-layer `0x09AC1E` latch. The caller supplies the
    D0 low byte and, if shadow mode is enabled, a synchronous video callback; its exceptions
    propagate. Sprite staging beginning at `0x0015EA` remains external. `stage_tests` checks that
    the shadow callback runs before the latch. `check_mission_stage_latch.py --scene` matched 5,306
    calls and 2,213 distinct layer states from the recording, comparing the selected layer words and
    absence of the shadow write. All recorded calls had debug bit 2 clear; the shadow branch remains
    synthetic.
  - `begin_frame_root_scene_in_work_ram` (`frame_root_scene_start`, P1 `0x0015D2..0x0015E9`,
    reference-observed for the no-shadow case) checks bit 2 of `0x10F000`, optionally writes the caller-supplied D0 low
    byte to `0x3A0011`, then invokes the caller-supplied `0x09AC1E` scene callback. The caller is
    responsible for the register value, callback's real semantics, and subsequent `0x07EC2C` sprite
    staging. Required missing callbacks return before side effects; callback exceptions propagate.
    `stage_tests` checks the branch and call order; the no-shadow path is also covered by the
    5,306 combined root-scene comparisons above. The separate callback's registers and effects
    outside the latch contract remain unobserved.
  - `begin_frame_root_display_in_work_ram` (`frame_root_display_start`, P1 `0x0015BA..0x0015D1`,
    reference-observed for the case below) executes the separately fingerprinted palette update and then calls the
    supplied synchronous host callback with a 16-bit zero write to `0x3C0004` and a 32-bit
    `0x82000000` write to `0x3C0000`, in that order. The caller supplies valid P2 data and handles
    watchdog work reported by the palette update. Missing callback returns before mutation; palette
    data failure may leave earlier palette mutations and suppresses video writes. Callback exceptions
    propagate. `stage_tests` covers a pending-flush path and write order. `check_frame_display_reference.py`
    compared one natural unmodified MAME call: the selected palette RAM and three 16-bit video bus
    writes matched the native palette result and two host callback operations. That capture had no
    active fade, pending flush or dirty palette slots; watchdog writes, other states, interrupts and
    subsequent sprite staging remain outside the comparison.
  - `continue_frame_root_after_pause_with_palette_in_work_ram` (`frame_root_after_pause_with_palette`,
    P1 `0x001680..0x00170D`, reference-observed in controlled cases) executes the bounded root
    continuation and its separately fingerprinted palette backup (`0x085F00..0x085F17`), restore
    (`0x085F18..0x085F4D`) and fade-start (`0x085F4E..0x085FEB`) calls in ROM order. Pause entry
    backs up the 20-byte fade state and starts a four-step RGB fade toward -16; resume restores the
    backup when the actor flag is set. Its result flags identify palette actions already applied.
    It stops at the VBlank wait or the counter trap; those continuations remain caller-managed.
    `check_frame_pause_controlled.py`, with and without `--resume`, matched selected root bytes and
    all 40 fade/backup RAM bytes in one forced transition in each direction. These controlled cases
    do not establish every fade input, hardware palette write, timing or later wait behavior.
  - `continue_frame_root_after_pause_in_work_ram` (`frame_root_after_pause`, P1 `0x001680..0x00170D`,
    reference-observed for completed unpaused cases) updates the pause mode, handles the pause/resume
    transition, checks and advances matching frame counters, then calls the reconstructed parity toggle.
    It requires an aligned root actor span in work RAM. Palette fade requests are reported for the
    caller to execute; a paused result stops at the VBlank wait, and a counter mismatch reports the
    original trap rather than assuming how its handler resumes. `check_mission_frame_root_tail.py`
    matched eight selected RAM bytes in 5,305 completed replay calls. All those calls were unpaused
    and had matching counters. `check_frame_pause_controlled.py` additionally forces a single
    unpaused-to-paused transition in disposable MAME and matches the selected bytes through the actor
    flag write; `--resume` forces a paused-to-running transition and matches selected bytes through
    return. Palette operations, the later wait, trap handling, interrupts and other side effects
    remain outside these reference comparisons; remaining host boundaries have synthetic coverage.
  - `enqueue_frame_vblank_callback_in_work_ram` (`frame_scheduler_enqueue_vblank_callback`, `0x001428..0x00144F`),
    `run_frame_vblank_game_tick_in_work_ram` (`frame_vblank_game_tick`, `0x001450..0x0014E5`, adjacent to P1
    `debug_hud_format_and_pointers` `0x0014E6..0x00159F`), `init_frame_root_actor_in_work_ram`
    (`frame_root_actor_init`, `0x0015A0..0x0015B9`), `step_frame_root_actor_tick_in_work_ram`
    (`frame_root_actor_tick`, `0x0015BA..0x00170F`), `get_frame_elapsed_vblanks_from_work_ram`
    (`frame_get_elapsed_vblanks`, `0x001710..0x001719`), `reset_frame_counters_in_work_ram` (`frame_reset_counters`,
    `0x00171A..0x001727`), `init_pause_state_in_work_ram` (`pause_state_init`, `0x001728..0x001745`),
    `enable_pause_inhibit_in_work_ram` (`pause_inhibit_enable`, `0x001746..0x00174F`),
    `disable_pause_inhibit_in_work_ram` (`pause_inhibit_disable`, `0x001750..0x001757`),
    `poll_pause_start_select_buttons_from_work_ram` (`pause_poll_start_select_buttons`, `0x001776..0x0017F7`), and
    `step_pause_check_and_tick_in_work_ram` (`pause_check_and_tick`, `0x0017F8..0x0019E1`, with P1 strings
    `pause_hud_ascii_strings` at `0x001758..0x001775`, all `Static and synthetic`): reconstruct the 0x40-byte VBlank
    callback stack (`0x101092..0x100092`), the 30 Hz VBlank game tick with busy re-entrancy guard and callback drain
    (`0x001450`), root frame loop actor lifecycle/debug CPU-load meter/pause fade transition/lockstep counter trap
    (`0x0015A0..0x001727`), and the full pause & debug-single-step state machine (`0x001728..0x0019E1`), closing
    contiguous **`P1 0x0013FA..0x0019E1` (`1,512` zero-gap bytes)**. Precondition: external input/palette/debug-menu
    callees (`0x000845AE`, `0x0007F9C4`, `0x0009AC50`, `0x00085F00`, `0x00085F18`, `0x0007A428`) and sound queue
    dispatch (`0x002704`) remain caller-managed; covered by `stage_tests`, `vblankgametick`, `pausepoll`, and `pausetick`.
    Two corrections were made against the disassembly: the bounded tick model now sets the
    frame-ready flag `0x10008D` only on the flushed-frame path (`0x0014CC..0x0014D7`); on the
    sub-cadence or unflushed paths the ROM branches to `0x0014D8` and leaves it unchanged. The
    enqueue now writes the ROM's entry layout: the continuation (`(8,A7)`, the return address two
    frames up) at `+0x3C`, the caller's A6 at `+0x38` and caller-supplied D0-D7/A0-A5 at
    `+0x00..+0x37`. Its previous parameters had the two long slots swapped and saved no registers.
  - `run_frame_vblank_game_tick_with_hardware_in_work_ram` (`frame_vblank_game_tick_hardware`, P1
    `0x001450..0x0014E5`, reference-observed for sampled natural ticks) composes the tick with its
    separately fingerprinted callees in ROM order: saturating `0x10008A` increment with watchdog
    write, busy bset on `0x10008C`, palette VBlank flush (`0x0845AE`), the two-VBlank cadence test,
    sprite VBlank flush (`0x07F9C4`) and its carry, the four-layer emit
    `emit_stage_layers_lspc_in_work_ram` (`stage_layer_emit_four_layers`, `0x09AC50..0x09AC81`,
    calling `0x097058` for `0x10C538`, `0x10D5BE`, `0x10E644`, `0x10E6CA`), the deferred
    continuation drain, `0x10008D = 0xFF`, sound dispatch (`0x002704`) and the final `0x10008C`
    clear. Host contract: the caller supplies P2, the interrupted D5 low byte for the sprite flush,
    the sound-status byte read at `0x320000`, palette banks and a synchronous logical LSPC sink
    (VRAM address, data). Each queued continuation is popped (pointer advanced first, as the ROM
    does) and handed to the host callback, which must run it before returning; the pointer is
    re-read after each. The drain restores A5 from the entry and stores the advanced pointer
    through `(-$6F6E,A5)` (`0x0014AA`), so only entries saved with the game's A5 = `0x108000`
    update `0x101092`; native rejects any other saved A5. A non-empty queue without a callback,
    an out-of-range queue pointer, such an entry, a missing sink or an invalid sound read index
    is rejected before mutation; a continuation that corrupts the queue ends the tick invalid
    with earlier effects retained. Unit tests cover the
    early, unflushed, flushed-with-two-continuations, busy, saturated and rejection paths.
    `check_vblank_game_tick.py` (Lua `reference_vblank_game_tick.lua`) samples every 37th tick of a
    40-second silent attract run and records complete work RAM at entry and at the final
    `0x10008C` write, logical LSPC writes (with the auto-increment modulus tracked from boot),
    palette RAM writes and bank selects, sound-port traffic, watchdog writes, interrupt-vector
    fetches and work-RAM writes from PCs outside the tick's call tree. In 35 samples all
    work-RAM bytes matched except call-frame scratch within 256 bytes below the entry SP, along
    with 15 frame-ready flushes, 5,044 tick LSPC writes (2,304 from layer emits), 352 palette words,
    4 sound commands, bank selection and watchdog counts. Eleven samples contained nested level-2
    raster interrupts (`0x000F54` handler, callback `0x053AA4..0x053AC8`); their 2,520 LSPC writes
    and the 71 non-stack work-RAM bytes they wrote are excluded and reported (18 of those differ
    because native does not run the handler). With `--replay`, the same check reads samples from
    a Mission 1 replay made with `mission1_capture.py replay --trace-vblank-tick`; 60 gameplay
    ticks (every 211th) from the aligned recording matched the same way, covering 23 frame-ready
    flushes, 9,790 tick LSPC writes (5,120 from layer emits), 48 palette words and 5 sound
    commands, with 26 raster-interrupt samples handled as above. Neither run, nor a queued-only
    scan of 240 attract seconds and the whole Mission 1 replay, saw a queued continuation; the
    only enqueue call site (`0x018108`) defers a `0x096C62` map-rect redraw for an actor whose
    script starts at `0x015840`. `--inject 300` is a controlled case: before the first flushing
    tick after 300 ticks the Lua writes two entries (saved A5 `0x108000`) whose continuation is
    the bare `rts` at `0x0019E2`, and the probe's host callback runs only such RTS continuations.
    That sample matched complete work RAM, both drains in order and four watchdog writes. Busy
    re-entry and a saturated counter were not observed, so those paths are synthetic only. The final `0x10008C` byte is taken
    from the observed bus write, and CPU registers, condition codes and interrupt timing are not
    compared.
  - Raster shimmer on stage layer `0x10D5BE` (`P1 0x0537D6..0x053B61`), used during Mission 1:
    `install_raster_shimmer_callbacks_in_work_ram` (`raster_shimmer_install`, `0x0537D6..0x0537EB`,
    static and synthetic) stores the timer callback `0x053A9E` at `0x10000A` and the VBlank user
    callback `0x0537EC` at `0x100006`; the IRQ handlers (`0x000EDE` VBlank, `0x000F54` timer) call
    them through those pointers.
    `run_raster_shimmer_vblank_in_work_ram` (`raster_shimmer_vblank_callback`, `0x0537EC..0x053A8D`)
    computes a line budget `(0x100001 != 0 ? 0x238 : 0x216) - [0x10D5D6] - 0x50`. If it is
    positive (signed), the callback stores it at `0x105BE8`, ORs `0xA0` into `0x100013`, writes
    `0x3C0006` (from `0x100012`), `0x3C0008 = 0`, `0x3C000A = 0x0600` and sets `0x100013` bit 4.
    Otherwise it clears bit 4. In both cases it then writes `0x3C0006` again. The wobble state mixes
    the interrupted code's D2 (left unchanged by the VBlank handler, so the host must supply it):
    `d0 = ror16([0x105BE2], [0x105BE4]) ^ [0x105BE4] + 1`,
    `[0x105BE2] = ror16(D2 + d0, d0) ^ d0 + 3`,
    `[0x105BE4] = [0x105BE6] = [0x105BE4] + (d0 & 0x3F) + 7`.
    The callback then rebuilds 21 (SCB3 address, Y/height) word pairs at `0x105BEA`. Each address
    is `[0x10D5E8] + 0x8201` plus a column that starts at `-(([0x10D5D2] + 8) >> 4) & 0x1F` and
    wraps at 32. Each Y word is `[0x10D5D6] << 7` plus that column's word at `0x10D5FE`.
    `run_raster_shimmer_timer_in_work_ram` (`raster_shimmer_timer_callback`, `0x053A9E..0x053B61`)
    subtracts 4 from `0x105BE8`. On a borrow it clears `0x100013` bit 4, writes `0x3C0006` and uses
    offset 0. Otherwise it increments the byte `0x105BE6` and takes the signed P1 table entry
    `raster_shimmer_wobble_table` (`0x053A8E`, 16 bytes) at that byte's low nibble, shifted left
    by 7, as the offset. It then makes 21 long writes to `0x3C0000` (address word, then data word
    plus the offset); the host sink receives them as word pairs. Unit tests cover installation, the
    armed, disarmed and alternate-base VBlank paths, and the timer's positive, negative and
    expired offsets plus its rejections (no sink, short P1).
    `check_raster_shimmer.py` reads samples from a Mission 1 replay made with
    `mission1_capture.py replay --trace-raster-shimmer` (Lua `reference_raster_shimmer.lua`):
    every 13th VBlank callback and every 701st timer callback, plus the first ten timer calls that
    exhaust the budget. Each sample has complete work RAM at entry (VBlank: the callback's
    `0x100001` read; timer: its `0x105BE8` read) and exit (VBlank: the next tick entry at
    `0x001450`; timer: the handler's `0x3C0004` write), all `0x3C0000..0x3C000F` word writes with
    PC, and work-RAM writes from other PCs. All 40 VBlank and 40 timer samples (30 with wobble, 10
    exhausting the budget) matched all work-RAM bytes except call-frame scratch within 64 bytes
    below the entry SP, along with 1,850 register writes in order. The only other work-RAM write
    in a sample is the VBlank handler's `jsr 0x001450`, which rewrites the callback's
    return-address slot; it is reported and set to native. Not observed: no sample had a nested
    timer interrupt inside the VBlank callback, and no VBlank call disarmed the timer (layer Y was
    always `0x108`), so those paths are synthetic only.
  - `tick_object_dead_handler_in_work_ram` (`object_dead_handler_tick`, `0x00214A..0x00214F`, reference-observed),
    `reset_object_slot_fields_in_work_ram` (`object_reset_slot_fields`, `0x002150..0x0021B7`),
    `get_object_cleanup_callbacks` (`object_cleanup_callbacks`, `0x0021B8..0x0021C5`),
    `init_all_object_pools_in_work_ram` (`object_pool_init_all`, `0x0021C6..0x0022B3`, using P1 range
    `object_root_actor_init_table` at `0x0020C6..0x002149`, **reference-observed**),
    `request_sound_with_prefix_0c` (`sound_request_with_prefix_0c`, `0x0026B6..0x0026C3`),
    `enqueue_sound_cmd_01` (`sound_enqueue_cmd_01`, `0x0026C4..0x0026C9`),
    `enable_sound_mute_flag_in_work_ram` (`sound_mute_flag_enable`, `0x0026CA..0x0026D3`),
    `disable_sound_mute_flag_in_work_ram` (`sound_mute_flag_disable`, `0x0026D4..0x0026DB`),
    `reset_sound_queue_entry` (`sound_queue_reset_entry`, `0x00274C..0x00274F`),
    `enqueue_sound_cmd_06` (`sound_enqueue_cmd_06`, `0x002750..0x002755`),
    `enqueue_sound_cmd_05` (`sound_enqueue_cmd_05`, `0x002756..0x00275B`),
    `enqueue_sound_fade_in_out` (`sound_enqueue_fade_in_out`, `0x00275C..0x00278F`),
    `enqueue_sound_cmd_0a_or_0b` (`sound_enqueue_cmd_0a_or_0b`, `0x002790..0x0027B1`),
    `enqueue_sound_bgm_cmd_09` (`sound_enqueue_bgm_cmd_09`, `0x0027B2..0x0027F3`),
    `step_actor_hit_flash_from_parent_in_work_ram` (`actor_hit_flash_step_from_parent`, `0x002DD6..0x002DFF`),
    `begin_actor_hit_flash_with_palette_in_work_ram` (`actor_hit_flash_begin_with_palette`, `0x002E00..0x002E1D`),
    `reset_actor_hit_flash_palette_copy_in_work_ram` (`actor_hit_flash_reset_palette_copy`, `0x002E1E..0x002E2B`),
    `plan_actor_hit_flash_palette_tint_in_work_ram` (`actor_hit_flash_apply_palette_tint`, `0x002E2C..0x002E4D`),
    `decrement_actor_hit_flash_in_work_ram` (`actor_hit_flash_decrement`, `0x002E4E..0x002E5D`),
    `tick_global_parity_toggle_in_work_ram` (`global_parity_toggle_tick`, `0x002E5E..0x002E6D`, reference-observed), and
    `clear_actor_motion_node_in_work_ram` (`actor_motion_node_clear_entry`, `0x002E6E..0x002E7B`, others `Static and synthetic`):
    reconstruct the 8 root-actor circular doubly-linked list + 104 free-pool slots (`0x10168C..0x105ACC`) + dummy slot (`0x1015E4`),
    slot field reset/cleanup/dead-slot tick, Z80 sound mute (`0x105AFF`), saturating/clamped fade & BGM queue commands,
    parent-to-child hit-flash copy & palette tint planning (`0x00086098`, `0x00085FFC`), global parity byte (`0x105B0A`),
    and actor motion node clear (`0x002E6E`). The latter clears exactly `0x26` bytes at actor `+0x28`
    (through `+0x4D`); it accepts an even address when those bytes fit in work RAM and leaves the
    following bytes untouched. This closes contiguous **`P1 0x00214A..0x0027F3` (`1,706` zero-gap routine bytes, plus `132` B table at `0x0020C6..0x002149`)**
    and **`P1 0x002DD6..0x002F59` (`388` zero-gap bytes)**. Precondition: external slot-reset/cleanup/palette
    callees (`0x00086090`, `0x0008E566`, `0x0008617C`, `0x0008E57E`, `0x00086098`, `0x00085FFC`) remain caller-managed;
    covered by `stage_tests`, `objpoolinit`, `soundfade`, `soundbgm09`, and `hitflashstep`.
    `tools/check_object_pool_reference.py` also compares two original-game startup snapshots with
    native `objpoolinitdump`: the free count/head and dead count, dummy handler and two links,
    eight root handlers/links/selected words, all 104 free handlers/next links, and 106 selected
    reset/initialization bytes per root and free actor (`+0x13..14`, `+0x1C..1F`, `+0x28..4D`,
    `+0x5E..5F`, `+0x6C..A7`). These are final-state observations, not independent proof of each
    reset write, so the reset helper remains synthetic. The capture is taken during the dummy's
    final link store, so that last link, other slot bytes, external reset
    callbacks, hardware writes and CPU state are not independently compared. The authenticated ROM
    and the documented callback boundaries remain preconditions; other inputs are synthetic only.
    `tools/check_object_dead_reference.py` compares naturally observed pre-increment and written
    counter words at PC `0x002150` with the native routine. The capture contains six distinct inputs;
    tap instances can record the same write more than once. The optional `--force-wrap` mode
    overrides one counter read with `0xFFFF` in a disposable MAME run; the original and native
    routine both write zero. This is a controlled input, not an observed natural wrap. Flags and
    other CPU state are not included in the comparison.
    `tools/check_parity_reference.py` compares the global parity byte before and after natural
    startup ticks; `--controlled` overrides reads with `0x80`, `0x81`, `0xFE`, and `0xFF` in a
    disposable run. These and the natural transitions match the native routine. All 256 input
    bytes have synthetic tests; condition codes and unrelated registers are not compared.
  - `enter_bootleg_warning_halt_in_work_ram` (`bootleg_warning_halt`, `0x000BA2..0x000BF1`, using P1 tables
    `bootleg_warning_palette_words` at `0x000BF2..0x000C11` and `bootleg_warning_ascii_text` at `0x000C12..0x000D5D`),
    `apply_lspc_sprite_config_entry_in_work_ram` (`lspc_sprite_config_apply_entry`, `0x002856..0x0028F1`),
    `run_lspc_sprite_config_script_in_work_ram` (`lspc_sprite_config_run_script`, `0x0028F2..0x00298B`),
    `clear_lspc_vram_and_reset_sprite_pool_in_work_ram` (`lspc_clear_vram_and_reset_sprite_pool`, `0x00298C..0x0029B5`),
    `alloc_lspc_sprite_pool_range_in_work_ram` (`lspc_sprite_pool_alloc_range`, `0x0029B6..0x0029FB`),
    `claim_remaining_lspc_sprite_pool_in_work_ram` (`lspc_sprite_pool_claim_remaining`, `0x0029FC..0x002A0D`),
    `check_actor_offscreen_moving_away_in_work_ram` (`actor_check_offscreen_moving_away`, `0x0030B2..0x00316F`),
    `check_actor_offscreen_static_in_work_ram` (`actor_check_offscreen_static`, `0x003170..0x0031E1`),
    `toggle_actor_hflip_bit_in_work_ram` (`actor_toggle_hflip_bit`, `0x0031E2..0x0031E9`), and
    `toggle_actor_vflip_bit_in_work_ram` (`actor_toggle_vflip_bit`, `0x0031EA..0x0031F1`, all `Static and synthetic`):
    reconstruct the MVS bootleg-check halt sequence (`0x10FDAF = 0`, palette `0x400000..0x40001F`, `0x00000FBA`, `0x00078E7C`),
    the complete 2-pass LIFO LSPC sprite-slot pool allocator (`0x105B00`/`0x105B02` across 380 sprites, SCB1 32K clear,
    opcode 1/2/0/3 config scripts, and remainder claim), velocity-gated and static 320x224 offscreen culling checks
    with H/V flip mirroring, and actor `+0x13` flip bit toggles, closing contiguous **`P1 0x000800..0x000ED1` (`1,746` B)**
    and **`P1 0x0020C6..0x0031F1` (`4,396` B across routines + table, minus only the 4-byte `bra.w` at `0x002CB8..0x002CBB`
    and 2-byte `rts` stubs at `0x002A36..0x002A37`, `0x002F46..0x002F49`, `0x002F9A..0x002F9B`)**. Precondition: external
    display/VRAM callbacks (`0x00078E7C`, `0x0007A802`, `0x0009ABCC`, `0x0007A84A`, `0x000967A0`) remain caller-managed;
    covered by `stage_tests`, `bootlegwarn`, `lspcpoolalloc`, `lspcscriptdemo`, and `actoroffscreen`.
  - `test_soft_dip_credit_level_bit1_in_work_ram` (`soft_dip_test_credit_level_bit1`, `0x0013B2..0x0013C9`),
    `test_soft_dip_credit_level_bit0_in_work_ram` (`soft_dip_test_credit_level_bit0`, `0x0013CA..0x0013E1`),
    `read_soft_dip_play_time_seconds_in_work_ram` (`soft_dip_read_play_time_seconds`, `0x0013EA..0x0013F9`, using
    P1 tables `soft_dip_config_english` at `0x000FF6..0x0011EB`, `soft_dip_config_japanese` at `0x0011EC..0x0013B1`,
    and `soft_dip_play_time_table` at `0x0013E2..0x0013E9`),
    `query_player_slot_playable_by_index_in_work_ram` (`player_query_slot_playable_by_index`, `0x0031F2..0x003237`),
    `query_player_actor_playable_in_work_ram` (`player_query_actor_playable`, `0x003238..0x003281`),
    `query_player_slot_alive_unhidden_in_work_ram` (`player_query_slot_alive_unhidden`, `0x003282..0x00329F`),
    `query_player_actor_alive_unhidden_in_work_ram` (`player_query_actor_alive_unhidden`, `0x0032A0..0x0032A7`),
    `query_player_slot_targetable_in_work_ram` (`player_query_slot_targetable`, `0x0032A8..0x00330B`, including
    `query_player_actor_targetable_in_work_ram` mid-entry `0x0032BC`),
    `query_player_slot_active_raw_in_work_ram` (`player_query_slot_active_raw`, `0x00330C..0x00335F`, including
    `query_player_actor_active_raw_in_work_ram` mid-entry `0x00331A`),
    `build_player_targetable_mask_in_work_ram` (`player_build_targetable_mask`, `0x003360..0x0033A1`),
    `test_actor_target_in_relative_box_in_work_ram` (`actor_test_target_in_relative_box`, `0x0033A2..0x003401`),
    `select_nearest_targetable_player_in_work_ram` (`actor_select_nearest_targetable_player`, `0x003402..0x003463`),
    `select_nearest_player_in_box_in_work_ram` (`actor_select_nearest_player_in_box`, `0x003464..0x0034AF`), and
    `select_random_targetable_player_in_work_ram` (`actor_select_random_targetable_player`, `0x0034B0..0x0034EF`,
    all `Static and synthetic`): reconstruct Neo Geo English & Japanese Soft-DIP configuration tables/queries (`0x10FD91`,
    `0x10FD8C`), P1/P2 active/playable/unhidden/targetable slot and actor queries (`0x101494`/`0x10153C`, `+0x13` bit 6,
    `+0x14` bit 7), targetable bitmask, H/V-flip-mirrored relative bounding-box checks, nearest-player and
    nearest-in-box selectors (P1 wins distance ties), and P2 RNG random player selector, sealing contiguous
    **`P1 0x000EDC..0x0019E1` (`2,822` zero-gap bytes across routines + Soft-DIP tables)** and extending
    **`P1 0x0020C6..0x0034EF` (`5,162` bytes)**. Precondition: external game status reader `0x0009F192` remains
    caller-supplied; covered by `stage_tests`, `softdiptime`, `playertargetmask`, `selectnearestplayer`, and `selectnearestinbox`.
  - `is_actor_target_in_front_in_work_ram` (`actor_is_target_in_front`, `0x0034F0..0x003523`),
    `are_all_targetable_players_in_front_in_work_ram` (`actor_all_targetable_players_in_front`, `0x003524..0x003559`),
    `is_no_targetable_player_in_front_in_work_ram` (`actor_no_targetable_player_in_front`, `0x00355A..0x003593`),
    `compute_actor_angle_to_target_origin_in_work_ram` (`actor_angle_to_target_origin`, `0x003594..0x0035AF`),
    `compute_actor_angle_to_target_hitbox_center_in_work_ram` (`actor_angle_to_target_hitbox_center`, `0x0035B0..0x0035C5`),
    `compute_actor_target_hitbox_center_in_work_ram` (`actor_get_target_hitbox_center`, `0x0035C6..0x003625`),
    `compute_actor_angle_to_target_offset_in_work_ram` (`actor_angle_to_target_offset`, `0x003626..0x003641`),
    `zero_actor_velocities_and_accel_in_work_ram` (`actor_zero_velocities_and_accel`, `0x003642..0x003651`),
    `actor_clear_carry_noop` (`actor_clear_carry_noop`, `0x003652..0x003657`),
    `is_actor_terrain_surface_slope_in_work_ram` (`actor_is_terrain_surface_slope`, `0x003658..0x00369F`),
    `spawn_child_inherit_and_offset_motion_in_work_ram` (`actor_spawn_child_inherit_and_offset_motion`, `0x0036A0..0x0036C1`),
    `inherit_actor_visual_and_flip_flags_in_work_ram` (`actor_inherit_visual_and_flip_flags`, `0x0036C2..0x003703`),
    `is_actor_surface_type_3_in_work_ram` (`actor_is_surface_type_3`, `0x003704..0x00371B`),
    `compute_octagonal_approx_distance` (`math_octagonal_approx_distance`, `0x00371C..0x00373D`),
    `is_soft_dip_demo_sound_flag_set_in_work_ram` (`soft_dip_is_demo_sound_flag_set`, `0x00373E..0x003755`),
    `are_all_targetable_players_in_box_in_work_ram` (`actor_all_targetable_players_in_box`, `0x003756..0x003793`),
    `is_any_targetable_player_in_box_in_work_ram` (`actor_any_targetable_player_in_box`, `0x003794..0x0037D1`), and
    `is_player_slot_targetable_and_in_box_in_work_ram` (`actor_is_slot_targetable_and_in_box`, `0x0037D2..0x0037ED`,
    all `Static and synthetic`): reconstruct facing-direction front checks (`+0x13` bit 0), P2 `atan2` origin/hitbox-center/offset
    aiming (with `target == 0` default `(160, 384)` and self-flip hitbox mirroring), velocity/accel clear (`0x30/0x34/0x60`),
    terrain slope (`0x09..0x0E`) & surface type `3` predicates, child visual/flip flag inheritance & offset spawn (`0x0036A0` ->
    `initialize_child_motion_in_work_ram`), fast octagonal distance `max(|dx|,|dy|) + min(|dx|,|dy|)/2`, Soft-DIP demo-sound
    flag (`0x10FD8F`), and multi-player box checks seamlessly joining `interaction_inhibit_jump` (`0x0037EE..0x0037F3`),
    closing **`P1 0x0020C6..0x0037F3` (`5,934` B)** (minus the 4-byte `bra.w` and three 2-byte `rts` stubs). Covered by
    `stage_tests`, `octdist`, `actorinfront`, `actorangle`, and `actorboxcheck`.
  - `debug_menu_rts_noop` (`debug_menu_rts_noop`, `0x0019E2..0x0019E3`),
    `remap_debug_menu_draw_char_color` (`debug_menu_draw_char_remap`, `0x0019E4..0x0019F5`),
    `poll_debug_menu_close_in_work_ram` (`debug_menu_poll_close`, `0x001A94..0x001ABF`),
    `handle_debug_menu_close_pause_in_work_ram` (`debug_menu_item_close_pause`, `0x001AC0..0x001AD1`),
    `handle_debug_menu_open_stage_select_in_work_ram` (`debug_menu_item_open_stage_select`, `0x001AD2..0x001AED`),
    `handle_debug_menu_open_test_stage_in_work_ram` (`debug_menu_item_open_test_stage`, `0x001AEE..0x001B09`),
    `handle_debug_menu_open_debug_dip_in_work_ram` (`debug_menu_item_open_debug_dip`, `0x001B0A..0x001B23`),
    `handle_debug_menu_cancel_or_default_in_work_ram` (`debug_menu_item_cancel_or_default`, `0x001B24..0x001B3F`),
    `handle_debug_menu_launch_sound_test_in_work_ram` (`debug_menu_item_launch_sound_test`, `0x001B40..0x001B69`),
    `handle_debug_menu_launch_color_bar_in_work_ram` (`debug_menu_item_launch_color_bar`, `0x001B6A..0x001B93`),
    `handle_debug_stage_select_item_in_work_ram` (`debug_stage_select_item_handler`, `0x001CAC..0x001D9F`),
    `handle_debug_test_stage_item_in_work_ram` (`debug_test_stage_item_handler`, `0x001E9A..0x001ED7`), and
    `handle_debug_dip_item_in_work_ram` (`debug_dip_item_handler`, `0x002048..0x0020C5`, using P1 ranges
    `debug_root_menu_strings_and_table` `0x0019F6..0x001A93`, `debug_stage_select_strings_and_table` `0x001B94..0x001CAB`,
    `debug_test_stage_strings_and_table` `0x001DA0..0x001E99`, and `debug_dip_strings_table_and_bit_map` `0x001ED8..0x002047`,
    all `Static and synthetic`): reconstruct the complete SNK Developer Debug Pause Menu (char color remap `3 -> 0x6B`,
    exit/Select close poll, Close/Cancel/Sound Test `0x0008E9EE`/Color Bar `0x0008EA5C`, Stage Select `%2x:%2x` warp
    `0x0008F04E`, Test Stage `d2 + 7` warp `0x0008F042`, and 12-item Debug DIP bit toggle in `0x10F000.w`), sealing
    one unbroken **`10,520`-byte** low-address region across **`P1 0x000EDC..0x0037F3`** (routines + tables, minus the
    four tiny control stubs at `0x002A36`, `0x002CB8`, `0x002F46`, `0x002F9A`). Precondition: external menu UI/stage
    launch callees (`0x000798FE`, `0x0007A1B4`, `0x0007A206`, `0x0007A2A2`, `0x0007A3B4`, `0x00078FEA`, `0x00078E92`,
    `0x0008F04E`, `0x0008F042`, `0x0008F0E4`) remain caller-managed; covered by `stage_tests`, `debugremap`,
    `debugstagesel`, and `debugdiptoggle`.
  - `plan_debug_draw_player_coords_hud_in_work_ram` (`debug_draw_player_coords_hud`, `0x0037F4..0x0038A9`, with P1
    ASCII labels `debug_player_coord_labels_ascii` `0x0038AA..0x0038AD`), `set_palette_backdrop_fill_color_in_work_ram`
    (`palette_set_backdrop_fill_color`, `0x085E2E..0x085E43`), `read_palette_backdrop_fill_pending_in_work_ram`
    (`palette_read_backdrop_fill_pending`, `0x085E44..0x085E49`), `write_palette_control_flag_in_work_ram`
    (`palette_write_control_flag`, `0x085E4A..0x085E4F`), `read_palette_control_flag_in_work_ram`
    (`palette_read_control_flag`, `0x085E50..0x085E55`), `load_static_palette_table_in_work_ram`
    (`palette_load_static_table`, `0x085E56..0x085EC7`), `free_pinned_palette_slots_in_work_ram`
    (`palette_free_pinned_slots`, `0x085EC8..0x085EFF`), `backup_palette_rgb_fade_state_in_work_ram`
    (`palette_backup_rgb_fade_state`, `0x085F00..0x085F17`), `restore_palette_rgb_fade_state_in_work_ram`
    (`palette_restore_rgb_fade_state`, `0x085F18..0x085F4D`), `start_palette_rgb_fade_in_work_ram`
    (`palette_start_rgb_fade`, `0x085F4E..0x085FEB`), `is_palette_rgb_fade_active_in_work_ram`
    (`palette_is_rgb_fade_active`, `0x085FEC..0x085FFB`), `set_palette_slot_tint_in_work_ram`
    (`palette_slot_set_tint`, `0x085FFC..0x086041`), `set_palette_slot_base_in_work_ram`
    (`palette_slot_set_base`, `0x086042..0x08608F`), `clear_actor_palette_slot_count_in_work_ram`
    (`actor_clear_palette_slot_count`, `0x086090..0x086097`), `allocate_actor_palette_slot_in_work_ram`
    (`actor_allocate_palette_slot`, `0x086098..0x08617B`), and `release_actor_palette_slots_in_work_ram`
    (`actor_release_palette_slots`, `0x08617C..0x0861B5`, all `Static and synthetic`): reconstruct the debug
    player coordinate HUD (`0x0037F4`, extending the unbroken low-address block to **`P1 0x000EDC..0x0038AD` (`10,706` B)**)
    and the complete Palette Manager & 256-Slot Dynamic Palette Allocator (`P1 0x085E2E..0x0861B5`, `904` B). Contracts &
    notes:
    1. `0x085E2E` translates a 15-bit backdrop word via the signed-offset LUT at `P2 0x114000` into `0x10C242.w` and
       queues `0x2000` in `0x10C244.w`.
    2. `0x085E56` pins static 6-byte ROM entries (`refcount = 0xFFFF`) without marking dirty on `palette_id == 0xFFFF`;
       `0x085EC8` clears only `0xFFFF` pinned slots and sets `+0x0B = 2` while preserving dynamic slots and `+0x06`.
    3. `0x085F18` restores the 20-byte RGB fade backup (`0x10C22E..0x10C241 -> 0x10C21A..0x10C22D`), returning `true`
       on `steps == 0` to arm a 1-step snap (`steps = 1`) from the current darkened RGB bytes (`0x10C21A/C/E`).
    4. Authentic ROM quirk: `0x085FFC` and `0x086042` execute `cmp.w (0x0100).w, d0` against Neo Geo header `"NE"` (`0x4E45`),
       and `0x086098` probes shared slots (`(flags & 1) == 0`) with step `+0x1F` (`+0x01F0 & 0x0FF0`), reusing matching
       shared ROM pointers even if `refcount == 0` (without re-marking dirty) and setting `table_full` on overflow.
    5. Hardware Neo Geo watchdog pokes (`0x300001`), Fix draw helper `0x00078C3C`, and unreached 68000 `trap #15` halts
       are reported as caller/result flags (`trapped`) rather than halting. Covered by `stage_tests`, `debugcoordhud`,
       `palbackdrop`, `palstatictable`, `palfade`, and `palallocdemo`.
  - `resolve_menu_selected_item_entry_in_work_ram` (`menu_resolve_selected_item_entry`, `0x079E7A..0x079E8D`),
    `plan_menu_item_callback_dispatch` (`menu_dispatch_item_callback`, `0x079E8E..0x079E9D`),
    `plan_menu_clear_window_fix_rect_in_work_ram` (`menu_clear_window_fix_rect`, `0x07A150..0x07A1A1`),
    `get_menu_window_origin_in_work_ram` (`menu_get_window_origin`, `0x07A1A2..0x07A1B3`),
    `get_menu_cursor_pos_and_item_ptr_in_work_ram` (`menu_get_cursor_pos_and_item_ptr`, `0x07A1B4..0x07A1E1`),
    `get_menu_active_palette_word_in_work_ram` (`menu_get_active_palette_word`, `0x07A1E2..0x07A1FB`),
    `set_menu_input_mask_in_work_ram` (`menu_set_input_mask`, `0x07A1FC..0x07A205`),
    `handle_menu_default_cancel_in_work_ram` (`menu_default_cancel_handler`, `0x07A206..0x07A215`),
    `set_menu_cancel_item_index_in_work_ram` (`menu_set_cancel_item_index`, `0x07A216..0x07A21F`),
    `plan_menu_clip_fix_vram_write_guard_in_work_ram` (`menu_clip_fix_vram_write_guard`, `0x07A220..0x07A22F`),
    `is_menu_fix_vram_cell_occluded_in_work_ram` (`menu_is_fix_vram_cell_occluded`, `0x07A230..0x07A283`),
    `set_menu_char_draw_callback_in_work_ram` (`menu_set_char_draw_callback`, `0x07A284..0x07A289`),
    `reset_and_push_menu_window_in_work_ram` (`menu_reset_and_push_window`, `0x07A28A..0x07A2A1`),
    `push_menu_window_in_work_ram` (`menu_push_window`, `0x07A2A2..0x07A3B3`),
    `close_top_menu_window_in_work_ram` (`menu_close_top_window`, `0x07A3B4..0x07A3C5`),
    `step_menu_cursor_in_work_ram` (`menu_step_cursor`, `0x07A3C6..0x07A411`),
    `set_menu_cursor_index_in_work_ram` (`menu_set_cursor_index`, `0x07A412..0x07A427`),
    `reset_lspc_sprite_buffers_in_work_ram` (`lspc_sprite_buffers_reset`, `0x07A802..0x07A849`), and
    `set_lspc_sprite_layer_range_in_work_ram` (`lspc_set_sprite_layer_range`, `0x07A84A..0x07A87D`, all
    `Static and synthetic`): reconstruct the Fix-layer stacked Menu UI engine (`0x07A150..0x07A427` + `0x079E7A..0x079E9D`)
    and LSPC sprite render buffer / layer range initialization (`0x07A802..0x07A87D`). Contracts & authentic ROM quirks:
    1. `0x07A2A2` auto-sizes the 14-byte window at `0x106564..0x106643` from the ROM title (`len + 2`) and
       items (`len + 4`, ignoring `0` and `0xFFFFFFFE` separators), floors against `[min_width, min_height]`, and
       records dimming of the prior window via `0x00079E9E` / `0x0007A004`.
    2. `0x07A230` faithfully preserves the 68000 unsigned OR-band check (`uint8_t(col - win_col) < width || uint8_t(row - win_row) < height`),
       meaning any cell sharing a column or row band with an upper window is treated as occluded.
    3. `0x07A28A` falls directly into `0x07A2A2`; `0x07A3C6` and `0x07A412` share item dispatch and fall back to
       stepping past null-handler separator entries; `0x07A802` preserves LSPC words `0x10920A` and `0x109214`.
    4. Fix VRAM writes (`0x3C0000/2`), custom character callbacks (`0x10664C`), and item callback execution remain
       caller/plan-driven; covered by `stage_tests`, `menupush`, `menuclip`, and `lspclayer`.
  - `plan_menu_erase_cursor_arrow_in_work_ram` (`menu_erase_cursor_arrow`, `0x079E1A..0x079E41`),
    `plan_menu_draw_cursor_arrow_in_work_ram` (`menu_draw_cursor_arrow`, `0x079E42..0x079E79`),
    `tick_menu_frame_in_work_ram` (`menu_frame_tick`, `0x07A428..0x07A651`),
    `lookup_lspc_palette_fade_ramp_lut` (`lspc_palette_fade_ramp_lut` data table `0x07A652..0x07A751`), and
    `sort_u32_range_quicksort` / `sort_u32_range_quicksort_in_work_ram` (`sort_u32_range_quicksort`, `0x07A752..0x07A801`,
    all `Static and synthetic`): complete the unbroken **`P1 0x07A150..0x07A87D` (`1,838` continuous bytes)** block with
    Fix-layer cursor arrow erase/draw planning (`0x106650`/`0x106652`), the complete 3-state menu UI frame loop
    (interactive input/pending-event dispatch, open animation auto-selecting the first non-null handler on event `6`,
    and close animation window pop/redraw), the 16x16 palette fade ramp LUT, and 33-bit `roxr.l` midpoint-partition
    quicksort with sorted-run tracking. Covered by `stage_tests`, `menutick`, `fadelut`, and `quicksortu32`.
  - `read_fix_hex_digits_ascii_table` (`fix_hex_digits_ascii_table` `0x078C8E..0x078C9F`),
    `plan_fix_draw_tile_block` (`fix_draw_tile_block`, `0x078B98..0x078BD1`),
    `plan_fix_draw_char_ascii` (`fix_draw_char_ascii`, `0x078BD2..0x078BF1`),
    `plan_fix_draw_hex_digits_space_padded` (`fix_draw_hex_digits_space_padded`, `0x078BF2..0x078C3B`),
    `plan_fix_draw_hex_digits_space_padded_default` (`fix_draw_hex_digits_space_padded_default`, `0x078C3C..0x078C41`),
    `plan_fix_draw_hex_digits_compact` (`fix_draw_hex_digits_compact`, `0x078C42..0x078C87`),
    `plan_fix_draw_hex_digits_compact_default` (`fix_draw_hex_digits_compact_default`, `0x078C88..0x078C8D`),
    `plan_menu_draw_window_border_in_work_ram` (`menu_draw_window_border`, `0x079E9E..0x079EA5`),
    `plan_menu_draw_partial_box_in_work_ram` (`menu_draw_partial_box`, `0x079EA6..0x07A003`), and
    `plan_menu_draw_window_items_in_work_ram` (`menu_draw_window_items`, `0x07A004..0x07A14F`, all
    `Static and synthetic`): seal **`P1 0x079E1A..0x07A87D` (`2,660` continuous bytes)** and **`P1 0x078B98..0x078C9F` (`264` continuous bytes)**
    with the Fix-layer tile block writer (low-byte-only tile wrapping, `vram >= 0x7500` trap), ASCII char writer,
    space-padded & compact leading-zero-suppressed hex formatters, 9-slice menu box renderer (`0x0B00`/`0xFB00`),
    centered title & `0xFFFFFFFE` horizontal divider renderer, and per-item event-5 dispatcher. Preconditions: Fix
    VRAM port writes (`0x3C0000/2`) and `0x00078E92` string rendering remain plan-driven; preserves the authentic
    68000 `bcs` occlusion skip in `0x079EA6`/`0x07A004` bypassing `addi.w #0x20, d0`. Covered by `stage_tests`,
    `fixblock`, `fixhex`, and `menudraw`.
  - `read_fix_dec_u16_powers_of_10_table` (`fix_dec_u16_powers_of_10_table` `0x078CFC..0x078D07`),
    `read_fix_printf_hex_digits_ascii_table` (`fix_printf_hex_digits_ascii_table` `0x078DAE..0x078DBF`),
    `plan_fix_draw_u16_dec_space_padded` (`fix_draw_u16_dec_space_padded`, `0x078CA0..0x078CFB`),
    `plan_fix_draw_u16_dec_compact` (`fix_draw_u16_dec_compact`, `0x078D08..0x078D63`),
    `extract_fix_hex_digit_char` (`fix_extract_hex_digit_char`, `0x078D64..0x078DAD`),
    `parse_fix_unsigned_decimal_u16` (`fix_parse_unsigned_decimal_u16`, `0x078DC0..0x078DEF`),
    `read_fix_escaped_char` (`fix_read_escaped_char`, `0x078DF0..0x078E61`),
    `compute_fix_escaped_strlen` (`fix_escaped_strlen`, `0x078E62..0x078E7B`),
    `plan_fix_draw_escaped_string_default` (`fix_draw_escaped_string_default`, `0x078E7C..0x078E91`),
    `plan_fix_draw_escaped_string_with_callback` (`fix_draw_escaped_string_with_callback`, `0x078E92..0x078EA5`),
    `plan_fix_draw_escaped_string_padded` (`fix_draw_escaped_string_padded`, `0x078EA6..0x078EC9`),
    `init_fix_printf_context_in_work_ram` (`fix_printf_init_context`, `0x078ECA..0x078EE7`),
    `step_fix_printf_char_in_work_ram` (`fix_printf_step_char`, `0x078EE8..0x078FE9`), and
    `run_fix_printf_default_in_work_ram` (`fix_printf_run_default`, `0x078FEA..0x078FF9`, all `Static and synthetic`):
    seal **`P1 0x078B98..0x078FF9` (`1,122` continuous bytes)** with the Fix decimal formatters, hex digit extractor
    for `printf`, escape-sequence parser/renderer (`\p` palette, `\c` bank, `\n` newline, `\l<col><row>` jump, `\\`
    literal), padded fixed-width string drawer, and the 24-byte streaming `printf` state machine supporting `%%`,
    `%Nx`, `%0Nx`, and `%Ns` over both Work-RAM and P1-ROM pointers. Covered by `stage_tests`, `fixdec`, `fixesc`,
    and `fixprintf`.
  - `init_palette_system_in_work_ram` (`palette_system_init`, `0x080960..0x0809D5`), `convert_palette_slot_lut`
    (`palette_convert_slot_lut`, `0x0809D6..0x080A5D`), `convert_palette_slot_fade_lut` (`palette_convert_slot_fade_lut`,
    `0x080A5E..0x08100F`), `convert_palette_slot_blend_lut` (`palette_convert_slot_blend_lut`, `0x081010..0x081849`),
    `convert_palette_slot_blend_fade_lut` (`palette_convert_slot_blend_fade_lut`, `0x08184A..0x082461`),
    `update_palette_frame_in_work_ram` (`palette_update_frame`, `0x082462..0x0845AD`), and
    `flush_palette_vblank_in_work_ram` (`palette_vblank_flush_and_backdrop_fill`, `0x0845AE..0x085E2D`, all
    `Static and synthetic`): join `0x085E2E..0x0861B5` to seal the entire **`P1 0x080960..0x0861B5` (`22,614`
    continuous bytes)** Neo Geo Palette Engine. Contracts & authentic 68000 behavior:
    1. `0x080960` zeroes all 256 slot descriptors (`+0x00..+0x0C`, setting exempt bit `+0x0B = 2`), shadow slot
       word 0 headers (`0x10A21A + slot*0x20`), RGB fade channels/targets/steps (`0x10C21A..0x10C22D`), backdrop
       pending word (`0x10C244`), control flag (`0x10C246`), and dirty-flush flag (`0x10C247`).
    2. The four 15x unrolled LUT converters (`0x0809D6`, `0x080A5E`, `0x081010`, `0x08184A`) translate entries
       `1..15` through the signed-offset P2 LUT centered at `P2 0x114000` (never modifying `dst_words[0]`); `0x081010`
       and `0x08184A` short-circuit `blend_weight == 0` -> base and `blend_weight >= 0x20` -> tint, while intermediate
       weights step RGB channels toward tint via signed byte difference before clamped RGB fade addition (`[0, 31]`).
    3. `0x082462` advances active RGB screen fade (`0x10C22D`), snaps on final step or adds 16-bit deltas mod 65536,
       sets `+0x0B |= 2` on free zero-refcount non-exempt slots when channels change while still marking bit 0 dirty,
       skips conversion if `0x10C247 != 0`, converts all dirty slots into shadow RAM with word 0 `= 0x8000`, and sets
       `0x10C247 = 0xFF`.
    4. `0x0845AE` either fills Bank 1 (`$400000..$401FFE`, `$3A001F`) downward from `$400000 + int16(pending)` via
       256 `movem.l -(A0)` passes (`word 0 = 0`, `words 1..15 = backdrop_color`, subtracting `0x2000` from `0x10C244`)
       or, when `0x10C247 != 0`, clears `0x10C247`, masks slot 0 header `& 0x8000`, flushes dirty bit-15 shadow slots to
       Bank 0 (`$3A000F`), and selects the active bank from `0x10C246`. Hardware `$300001` watchdog pokes are tracked
       in `watchdog_kicks`. Covered by `stage_tests`, `palupdate`, and `palvblankfill`.
  - `submit_lspc_metasprite_in_work_ram` (`lspc_submit_metasprite`, `0x07A87E..0x07EC2B`, `Static and synthetic`):
    seals **`P1 0x079E1A..0x07EC2B` (`19,986` continuous bytes)** with the complete 8-way P2 MetaSprite
    submitter (`!scaled`/`scaled` x `none`/`X`/`Y`/`XY` flip across 32 unrolled column loops). Contracts &
    authentic 68000 behavior:
    1. P2 bank switching writes `(swap(a0) >> 4) - 1` into `0x100014.w` (`$2FFFF0` hardware bank latch), maps
       `A0` into the `0x200000..0x2FFFFF` window, selects Work-RAM buffer `0x106658` or `0x107C2E` from
       `0x106656` bit 7, returns early without restoring `0x100014.w = 1` on buffer full (`cursor >= 0x11D0`)
       or sort-list full (`sort_bytes >= 0x400`), and otherwise writes `(sort_key_d5 << 16) | start_cursor`.
    2. Horizontal clip tests `(uint16_t)(cur_x + 8) < 0x0140` (`X` in `[-8, 311]`); each visible column writes
       3 longs (`(d1_high << 16) | d1_low`, `((Y & 0x1FF) << 23) | (scb3_h << 16) | ((X & 0x1FF) << 7) | col_bytes`,
       mapped P2 column pointer). Scaled paths round `rel_y * v_scale` with `addi.w #$80` before `asr.l #8`,
       step horizontal fractional pixels via `0x109218`/`0x109219` (`sub.b` vs `add.b`), drop zero-width columns,
       and resolve the V-shrink nibble through `P1 0x07A652`.
    3. If any column is emitted, sets bit `0x8000` on the final column's attribute word `+0x02`, advances the
       buffer cursor and sort-key count (`+4`), and restores `0x100014.w = 1`. Covered by `stage_tests` and
       `metaspritesubmit`.
  - `sort_and_stage_lspc_sprites_in_work_ram` (`lspc_sort_and_stage_scb1_sprites`, `0x07EC2C..0x07F9C3`),
    `flush_lspc_sprites_vblank_in_work_ram` (`lspc_vblank_flush_sprites`, `0x07F9C4..0x0808DF`),
    `submit_actor_metasprite_in_work_ram` (`actor_submit_metasprite`, `0x0808E0..0x08091B`),
    `select_actor_front_lspc_layer_in_work_ram` (`actor_select_front_lspc_layer`, `0x08091C..0x08093D`), and
    `select_actor_back_lspc_layer_in_work_ram` (`actor_select_back_lspc_layer`, `0x08093E..0x08095F`):
    the staging and flush routines have reference comparisons; see the generated inventory for current
    classifications. These spans connect `0x079E1A..0x07EC2B` and `0x080960..0x0861B5` into a
    `50,076`-BYTE SUPER-BLOCK (`P1 0x079E1A..0x0861B5`)** covering the complete Fix-layer Menu UI, LSPC Sprite
    Engine, and Neo Geo Palette Engine. Contracts & authentic 68000 behavior:
    1. `0x07EC2C` sorts the active sprite key array when `sort_bytes > 4` via `0x07A752`, switches to P2 bank 0,
       walks sorted entries forward or backward depending on `0x106657` bit 7, streams SCB1 tile pairs (`(A4)+`
       forward or `-(A4)` on Y-flip) below each layer's `prev_cursor (+0x08)` with an authentic `addq.b #1, D5; beq`
       zero-pad bypass every 256th column, marks staged columns with bit `0x4000`, marks the buffer ready (`+0x15D4 = 0xFF`),
       and flips `0x106656` + clears the other buffer unless the other buffer's ready flag bit 7 is still set.
       On a completed return, D0 is the sort-array cursor (`buffer + 0x11D4`), with the original
       word-sized sort-length addition in forward order; it is not reported while waiting. Full D0
       matched 47 sampled Mission 1 calls in both directions, in addition to the selected RAM and
       ordered sprite writes documented below.
    2. `0x07F9C4` inspects the staged non-active buffer, clears `+0x15D4`, emits SCB4 (`0x8401+idx`), SCB2
       (`0x8001+idx`), and SCB3 (`0x8201+idx`) writes plus SCB1 tiles for any unstaged columns (when `prev_cursor`
       grew or layer order flipped), clears trailing unused SCB3 slots between `[cur, prev_end)` to `0x0000`, and
       toggles `0x106657` for alternating forward/reverse draw order on the next frame.
    3. `0x0808E0` computes `(offset + actor[+0x3C/+0x40] - subx_bits)` using `actor[+0x4D]` bits 0..1 before
       tail-jumping to `0x07A87E`; `0x08091C` and `0x08093E` set/clear `actor[+0x13]` bit 2 (`0x04`) based on signed
       `0x109204.w < 0x10920E.w`. Covered by `stage_tests` and `lspcframe`.
    4. `check_mission_sprite_stage.py` and `check_mission_sprite_flush.py` each matched 47 sampled
       calls from the aligned Mission 1 replay, including the selected sprite-buffer RAM and the
       ordered video writes. The flush capture contains 4,019 address/data write pairs. These are
       sampled calls, not every frame; other RAM, CPU registers, timing and uncaptured behavior are
       excluded.
  - `init_fix_static_palettes_in_work_ram` (`fix_init_static_palettes`, `0x07905C..0x079079` + data table
    `fix_static_palette_table` `0x078FFC..0x07905B`), `lookup_fix_sjis_kanji_tile` (table `fix_sjis_kanji_tile_table`
    `0x07907A..0x0790FD`), `plan_fix_draw_extended_char` (`fix_draw_extended_char`, `0x0798FE..0x079CFB` + LUTs
    `fix_bank_katakana_lut` `0x0790FE..0x0792FD`, `fix_bank_kanji_lut` `0x0792FE..0x0794FD`,
    `fix_bank_hiragana_lower_lut` `0x0794FE..0x0796FD`, `fix_bank_katakana_lower_lut` `0x0796FE..0x0798FD`, and
    `fix_accent_vowel_digraph_tables` `0x079CFC..0x079E0F`), `plan_fix_draw_japanese_string`
    (`fix_draw_japanese_string`, `0x079E10..0x079E19`), and `fix_printf_run_default_rts` (`0x078FFA..0x078FFB`, all
    `Static and synthetic`): bridge `0x078B98..0x078FF9` (`1,122` B) and `0x079E1A..0x0861B5` (`50,076` B) into a
    **SINGLE UNBROKEN `54,814`-BYTE MEGA-BLOCK (`P1 0x078B98..0x0861B5`)** covering Fix-layer ASCII/numeric/printf/Japanese
    rendering, stacked Menu UI, LSPC Sprite Engine, and Neo Geo Palette Engine. Contracts & authentic behavior:
... [truncated for diff preview]

### Destructible Wall Stage 2 & Item Pickup Callbacks (2026-12-22, synthetic)

| P1 range | Fingerprint | Contract, preconditions, and unknowns |
| --- | --- | --- |
| 06DEDE..06E0D9 | `destructible_wall_stage2_06dede` | Stage 2 damage/hit states (`0x06DEDE, 0x06DF0E, 0x06DF5A, 0x06DF60, 0x06DFA8, 0x06DFBE`, HP from `0x0F9718`, terrain slot `0x06DD88`), destroy sequence (`0x06DFFC, 0x06E024, 0x06E044, 0x06E056`, releases dynamic terrain slot via `0x098956`), burst child spawn callback (`0x06E06E`), and burst child (`0x06E092, 0x06E0C2`). |
| 05D338..05D367 | `item_pickup_combo_05d338` | Combo/multiplier pickup (`0x05D338`): sound `0x1121`, `score_popup`, sets `0x105C98[collector] = 0xFF`, clears `0x105C92[collector]`, stamps combo timer. |
| 05D616..05D61D, 05D690..05D6FD, 05D7B2..05D7B9 | `item_physics_slide_05d616`, `item_physics_bounce_05d690`, `item_physics_slide_05d7b2` | Slide/fall (`0x05E442`) + grow (`+0x1C/+0x1D`) physics for kinds `0x28` and `0x40..0x42`, and bounce physics keeping horizontal velocity when vertical rebound settles (`<= 0x4000`) for kinds `0x3D..0x3F`. |
| 06033A..0635AD | `item_cb_walk_06033a`, `item_cb_speed_060884`, `item_cb_ground_06162c`, `item_cb_rest_061aa6`, `item_cb_banana_split_061ac2`, `item_cb_misc_061d20`, `item_cb_rest_062002`, `item_cb_rest_06231e`, `item_cb_rest_062456`, `item_cb_rest_062654`, `item_cb_rest_0628b6`, `item_cb_roll_06319c`, `item_cb_speed_06358c` | 20 item `0x1406` animation callbacks (rest checks including `0x061AA6` for kind `0x36`, RNG speed/state helpers, walk direction setup, banana split `0x061AC2` spawning 3 kind-`0x36` pickups, and rolling speed/decay helpers). |

Status: `SYNTHETIC` (covered by unit tests and offline replay verification against `build/native_stop_ram.bin`).

### Grenadier Charge, Muzzle Flash, Rocket & Smoke Trail (2026-12-22, synthetic)

| P1 range | Fingerprint | Contract, preconditions, and unknowns |
| --- | --- | --- |
| 068724..0687AF | `grenadier_charge_068724` | Wind-up charge child (`0x068724, 0x06877C`) spawned by patrolling grenadier `0x067990`: selects script from `0x0685DC`/`0x0685F0` by `+0x86` and `+0x7E & 3`, sets depth `0x1001`, palette `0x009D`, sound `0x10A3`, tracks parent until destroyed/dead or `+0x80` borrow underflow. |
| 068578..0685DB | `grenadier_muzzle_flash_068578` | Muzzle flash (`0x068578, 0x0685C4`): script `0x068434`/`0x0684D6` by `+0x86`, depth `0xE0F0`, palette `0x009D`, despawns on script end. |
| 066406..0669DF | `grenadier_muzzle_cb_066406` .. `grenadier_muzzle_cb_0669c4` | Eight `0x1406` muzzle-flash spawn callbacks invoked by grenadier throw scripts (`0x065C5C`/`0x065C6C`): `0x066406` allocates `0x068578` at priority `0x2C` under `0x1013EC`; the other seven at priority `0x1D` under `a6`; mirrors `dx` and copies `+0x13` bit 0, `+0x7E & 3`, and `+0x86`. |
| 067FCC..068053 | `grenadier_rocket_cb_067fcc` | Rocket launch `0x1406` callback: sound `0x1064`, spawns `0x068096` (priority `0x0E` under `0x1013EC`) with offset from `0x066BE6`/`0x066BF6`, copies `+0x7E & 3` -> `+0x6C`, `+0x86` -> `+0x74`, and `+0x13` bit 0. |
| 068096..06821D | `grenadier_rocket_068096` | Rocket projectile (`0x068096, 0x06812E`): initial velocity/angle by `+0x74` and facing, HP from `0x0F7DBE`, hurtboxes `0x065B10`, palette `0x009C`, script `0x0669E0`, terrain collision `0x099D6A`, `p2_atan2_byte` orientation update (`+0x75`), attack box table `0x06831E[+0x75]`, cull box `0x065B2C`, gravity `-0x5000`, alternating smoke spawn via `0x0CE5D4` (`0x065B3C`), burst (`0x1022`, depth `0xE0ED`, release palettes, `continue_as(0x00507E)`). |
| 0CE446..0CE56B, 0CE5D4..0CE61B | `rocket_smoke_0ce446`, `rocket_smoke_helper_0ce5d4` | Rocket smoke spawner helper (`0x0CE5D4`) and smoke puff actor (`0x0CE446, 0x0CE49E, 0x0CE4C4`): script `0x0B8E44`, palette `0x037C`, depth `0xE0ED`, velocity damping toward zero, advance motion `0x002F46`, despawn on timer or script end when `+0x76 != 0`. |

Status: `SYNTHETIC` (covered by unit tests and offline replay verification against `build/native_stop_ram.bin` and `build/native_stop_inputs.txt`).

### Debris Variant Thunks (2026-12-23, synthetic)

| P1 range | Fingerprint | Contract, preconditions, and unknowns |
| --- | --- | --- |
| 0055D4..00597B | `debris_thunks_0055d4` | All 70 12-byte debris chunk variant thunks (`0x0055D4 + i * 0x0C`, `i = 0..69`, including `0x0056AC`) and 4 palette bridges (`0x00591C..0x00597B`) feeding the shared launch body `0x00597C..0x005A47` (indices `0x00..0x1C`, palettes `0x00F7`, `0x0106`, `0x0144`, `0x0167`, `0x0168`, `0x020A`, `0x020B`, `0x0228`, `0x0277`, `0x0278`, `0x0288`, `0x029E`). Replaces the earlier 3-entry special case (`0x0056B8`, `0x0056D0`, `0x0056DC`). |

Status: `SYNTHETIC` (covered by unit tests and offline replay verification against `build/native_stop_ram.bin` and `build/native_stop_inputs.txt`).

### Rebel States, Timed Mine, Dropped Glasses and the Platform-Drop Terrain Entry (2026-12-24, synthetic)

| P1 range | Fingerprint | Contract, preconditions, and unknowns |
| --- | --- | --- |
| 08CF58..08D01D | `rebel_burst_and_background_entry` | Burst out (`0x08CF58`: one strike with box `0x08C6A6`, script `0x075966`, then `0x08D01E`) and entry through the background (`0x08CFA0`: depth from `0x003094`, scripts `0x075904` and `0x0742DE`, no motion). Tail `0x08E19A`. |
| 08D40A..08D4E9 | `rebel_platform_drop` | Step to the edge (`0x08D40A`), then fall (`0x08D450`) at `+0x30 = 0x18000` forward through entry `0x099D50` while D6 bit 9 is set, with the ladder handoff each frame, then land (`0x08D4AC`). |
| 08D5F0..08D637 | `rebel_duck` | Script `0x073EF6`, crowd note `0x100` at its own place, then `0x08DAC6`. Its script lays the mine through callback `0x076018`. |
| 08D638..08D837 | `rebel_jump_attack` | Falls back to `0x08D570` when the target rides a vehicle (`0x0D4320`). Runs in at 4 pixels a frame until within 0x40, jumps (`+0x34 = 0x8A000`), strikes with box `0x08C686` while falling (class 5 goes to `0x08D752`) and box `0x08C696`, then lands (`0x08D800`). |
| 08DA0C..08DD39 | `rebel_crowded_crouch` | Density ahead: hop off with the run speed as air speed, crouch for `(rng & 0x3F) + 0x10` frames, creep back to `+0x82` at `clamp((+0x82 - +0x3C) >> 5, +/-0x18000)`, throw, turn or stand up. `0x08DAC6` **adds** `rng & 0x1F` to the wait. Tails `0x08E180` / `0x08E19A`. |
| 08DD3A..08DF2B | `rebel_ladder_climb` | Up (`0x08DD3A..0x08DE47`) and down (`0x08DE48..0x08DF2B`) through `0x0874D8`; a missing ladder leaves for `0x08D95A`. `0x08DF2C` has no reference and is not translated. |
| 08E1D0..08E565 | `rebel_retreat` | Run back and forth round `+0x82`, hop walls and gaps, with its own tail `0x08E4C2` (see below). |
| 099D50..099D61 | `terrain_platform_drop_entry` | `0x099D6A` with `0x10C35C = 0xFF`: shape `0x3C` gives no distance in the solver **and in the ground probe `0x098544`** (`0x0979A8`). The shapes `0x40`/`0x44` are affected on the horizontal axis only. |
| 074BC2..074BE5 | `ladder_animation_callbacks` | `0x074BC2` clears `+0x13` bit 0; `0x074BCA` / `0x074BD8` move `+0x2C` by +/-0x24 and refresh (`0x002ED6`). |
| 08B70A..08B71F, 08B74C..08B761 | `enemy_palette_reset_alt_08b70a`, `enemy_palette_reset_alt_08b74c` | Release the palettes and take `0x214` / `0x221`. |
| 08C676..08C6B5, 073CF4..074BC1, 074BE6..075A49 | `rebel_attack_boxes`, `rebel_animation_scripts`, `rebel_ladder_and_drop_scripts` | Boxes and scripts read by the states above. |

Existing fingerprints now also run in a session: the mine `0x07603E..0x076213` with its collisions, script ticks and
blast; the grenade callbacks `0x075DCE` and `0x075DFC`; Fio's glasses `0x09618C` / `0x0961E2`; the crouch entry `0x093C20`.
`0x08D91C` no longer declines when it finds a crowd or rolls 1: both continue in `0x08DA0C` in the same frame.

**Leftover register words in `0x08E4C2`.** The tail loads words into D0 and D2 and then swaps them, so the upper words
its callers left behind reach the velocity `+0x86`. D2 keeps the `+0x3C` from before the terrain entry's refresh
(`0x002EE0`). D0 keeps the X of the frame drawn by `0x002A4E`, else what the entry left. When the ledge gate ran
its sweep `0x09A11C`, both come from the driver's D0 and D2 instead. The animation step reports this as `d0_high`;
paths it cannot account for (callbacks, sounds, switches, scaled frames) set `registers_lost` and the state declines.

Verification: `tools/check_actor_states_reference.py` runs each state in chains from captured work RAM with seeded field,
RNG, ladder and platform variations, and compares every frame's complete work RAM and resumed actor with silent MAME.
The runner's stack page and the dead terrain scratch are excluded.

Status: `SYNTHETIC` (controlled MAME comparison and unit tests; no MAME recording reaches these states yet).

### High-Score Name Entry, Ranking and Default Table (2026-12-24, synthetic)

| P1 range | Fingerprint | Contract, preconditions, and unknowns |
| --- | --- | --- |
| 0CC210..0CC691 | `name_entry_0cc210` | One actor per player. Set-up `0x0CC218` (rank from the score) or `0x0CC210` (fixed rank `+0x74`, spawned by `0x0CC1F8` from `0x0C77B0`), then entry `0x0CC27A` and closing `0x0CC432`, `0x0CC47C`. Waits while `0x10C313` is 0. A takes a letter, B goes back, left and right use the auto-repeat byte. It ends after 600 frames, or 300 without input. The closing timer drops twice in the frame that enters `0x0CC47C`. The end sets the parent's `+0x5E`. Player > 1 is a trap and declines. |
| 0CC692..0CC701 | `name_entry_tables` | 32 characters (the last is END), "A  ", "SNK", the cursor and the eight refused names, which become "SNK". |
| 0CBC5A..0CBD2D | `highscore_rank_0cbc5a` | Rank D0, or -1. A tie keeps the rank of the first tied row. Adds one while the other player is entering a better score (`0x10E86C`, `0x10E86D`). The span now includes that part. |
| 0CBD2E..0CBD97, 0CBD98..0CBE47 | `highscore_rank_insert_0cbd2e`, `highscore_insert_0cbd98` | Insert above any tied rows and drop row 10. `0x0CBDEE` is `moveq #10,D1`; a linear disassembly loses it behind the trap text. |
| 0CBC3E..0CBC59, 0CBAE8..0CBB4B | `highscore_load_defaults_0cbc3e`, `highscore_default_table` | The USER cold boot (`0x00089E`) loads ten rows to `0x10F00A`. `GameSession` now does this. The recorded MAME RAM holds the same 100 bytes. |

If the other player's name pushes a score out of the table during entry, the rank is -1 and the original reads its
label through `0x99994150`, in the memory card window. Without a card that reads `0xFF`, which MAME confirms.

Two HUD states were corrected with this work. `0x099746` tests the high byte of a word set to 30 (`move.b ($7e,A6)`),
so it never waits. Tied scores used to rank one place too low.

Verification: `check_actor_states_reference.py --family name` presses random buttons against random tables and compares
work RAM, video memory writes and the resumed actor with silent MAME. The MVS backup copy of the table
(`0x08723C`) is kept between launches since 2026-12-27: the block `0x10F000..0x10F077` goes to `hal::BackupMemory` one period after
SYSTEM_RETURN and comes back at power-on, before the first USER call, as in the system ROM. `check_power_on.py` compares a loop with other scores and another random seed.

Status: `SYNTHETIC` (controlled MAME comparison and unit tests; no MAME recording enters a name yet).

### Return to the System ROM, Coins and Credits (2026-12-24, reference-observed)

The cartridge ends a game and the attract sequence with `jmp $C00444` (SYSTEM_RETURN). The system ROM is not
translated. The core reports the jump (`NativeActorSegmentStop::system_return`) and `GameSession` does what MAME shows
the system ROM doing. All counts are display periods; R is the period of the jump.

| P1 range | Function | Contract |
|---|---|---|
| 08E94A..08E957, 08ECE0..08ECED | `run_credit_display_actor_in_work_ram`, `post_game_system_return` | When the last score scene sets +0x5E, the director returns to the system ROM. `0x08E940` and `0x08ECD6` do so when the object pool has no room for that scene, `0x08E7A6` and `0x08E7B4` for user requests 0 and 1. What the frame wrote before the jump stays. |
| 0D3E06..0D3E5F | `reset_vehicle_record_0d3e30`, `vehicle_record_reset` | Empties a vehicle record: +0x00, +0x14, +0x16, +0x18 words and +0x1C, +0x1F, +0x21 bytes to 0, +0x20 to 3. Two earlier copies in the director cleared three fields only. |
| 098956..098995 | `release_dynamic_terrain_slot_in_work_ram` | Now also refreshes the freed slot's motion node (`0x002EDA`), as every freed actor with a slot does. |
| 0658D8..06597B | `breakable_prop_destroyed_0658d8` | Destroyed prop: sound `0x1025`, sixteen debris `0x005AA4`, the terrain slot freed, the blast `0x0D04F0` and two pieces `0x0659F2` under `0x1013EC`, then despawn. |
| 0659F2..065AAB, 0BAE56..0BAE85 | `breakable_prop_piece_0659f2`, `breakable_prop_piece_scripts` | Thrown piece, kinds 0 to 5: snapped to the floor, then 60 updates of falling. A landing turns the speed into three quarters of it upwards and restarts the bounce script. |

What the system ROM does, as recorded:

- USER (`0x000122`) runs again at R+2, or at R+469 after the NEO-GEO logo, which only follows the attract sequence. A
  coin during the logo ends it two periods later. The screen is black from R+1 until the game draws.
- At USER the request `0x10FDAE` becomes 3 (title) with a credit and 2 (attract) without one. So a finished game goes to
  the attract sequence unless a credit is left.
- USER's set-up ends 11 periods later and the frame root first waits in the period after that.
- A coin counts on the edge of its input, starts the title clock at 30 seconds and calls COIN_SOUND. In the attract
  sequence any credit calls DEMO_END and leaves the cartridge.
- 1P Start costs one credit. On the title 2P Start asks for both players and costs two. A press that the credits do not
  cover is refused as a whole and the game is not called. The game itself refuses a player who is still playing, which
  costs nothing.
- The title clock ticks once per SYSTEM_IO on the title. A press of Start takes its turn. At zero it presses 1P Start.

Verification: `tools/check_system_return.py`. All 1,140 pictures, 571 logo states (VRAM and palettes) and 571 root waits
(complete work RAM) match, and so do the system variables in all 6,736 periods of four coin and Start sessions.
`check_actor_states_reference.py --family prop`: 819 frames match.

Limits:

- `0x10C247` at the first root wait depends on where the original's interrupt lands; the captures show both values.
- The attract comparison ends after 14 root waits, where the original needs 5 periods for one logic frame. Its particles
  scale with elapsed periods, and native play keeps 2 periods per frame (see the timing finding in the runtime plan).
- Not recorded: more than 99 credits, a second coin slot and a coin in the logo's third period.

### Power-On: Hardware Test, Logo and First Attract Loop (2026-12-25, reference-observed)

The system ROM is not translated. `run_hardware_test` (`src/runtime/system_rom_display.cpp`) repeats its display writes, recorded
in MAME on a machine that has run the game before. Time counts in pixels from power-on (6 MHz, 101,376 per display period).

- Periods 0 to 37: work RAM test, black screen. Periods 38 to 91: both palette banks, then the VRAM, are filled with `0x5555`,
  `0xAAAA` and a ramp, one word every 13 or 15 pixels. The board's own fix tiles (`sfix.sfix`) show, except for seven lines of
  period 237 with the cartridge's. Period 238: both palette banks are cleared downwards.
- Sound command 1 in period 237, 3 and 3 in 240, 2 (the jingle) in 247, 3 in 707.
- Period 240 is period 1 of the logo, which then runs as after the attract sequence. USER is called in period 708 with request 2.
- `0x10FD84` to `0x10FD93` are the operator's settings, copied from the cartridge header (P1 `0x00011E` points to the European one).
  Unused ones are `0xFF`. The operator's menu changes the copy in the backup RAM (`0xD00220` for the first slot), which the system ROM hands over again before every
  call of USER and takes back afterwards. `OperatorSettings` stands for that menu ("Operator's settings" below). `0x105AD4` keeps the frame loop's stack pointer, `0x0010F300` (P1 `0x002462`).

Verification: `tools/check_power_on.py`, native play started once and never set back. 758 of 758 pictures, all system ROM sound commands
and 1,220 of 1,220 logic frames (complete work RAM, up to the return to the system ROM) match. 1,169 of the frames take as many
periods as in MAME; at the end the two are 4 periods apart.

Limits: a machine's very first start (which sets up the backup RAM and restarts), the operator's menus of the
system ROM, the crossed hatch, other regions and system ROM versions are not reproduced. Without `sfix.sfix` the test shows no text tiles. A coin is read from period 240 on.

### Vehicle Terrain Physics, Scene Reset and the HOW TO PLAY Scene (2026-12-24, reference-observed)

The tank of the HOW TO PLAY scene used a hand-written level platform until now, although its states were registered as
OBSERVED. It never dropped in, and its attached record was never updated. It now runs the original's physics.

| P1 range | Function | Contract |
|---|---|---|
| 09A446..09ABAD | `run_vehicle_terrain_physics_in_work_ram`, `vehicle_terrain_physics` | Moves a vehicle over terrain and returns the hull angle. Four entries: falling (`0x09A446` with bounds, `0x09A45A` without) and grounded (`0x09A474`, `0x09A488`). The record at +0x88 carries two wheels 23 pixels ahead and behind (+0x72, +0x7A). Their sweeps give the contacts +0x90..+0x92 and turn the hull angle +0x6C towards +0x8E, limited to 0x2000 either way. |
| 09A34C..09A3C9, 09A3CA..09A445 | `vehicle_hull_angle_step` and the two older helpers | The two-pass wheel probe, the angle of a vector and one step of the turn rate +0x6E. |
| 09ABAE..09ABCB | `vehicle_terrain_reset` | Sets +0x8E and clears the contacts and the fall timer of the attached record. |
| 087A72..087AE9 | `step_vehicle_terrain_physics_in_work_ram` | Gravity in the air, then the physics; the angle goes to +0x82. |
| 0028F2..00298B, 0027F4..002837 | `reset_scene_sprites_in_work_ram`, `emit_scene_sprite_reset` | Every scene change turns all 380 sprites off and clears each layer's strips, in the script's order: up to the opcode 0 in order, after it backwards. The demo set-up, the stage swap `0x053692`, the game-over scene `0x08F920`, the title logo and the score scene left these writes out before. |
| 09283E..092881, 092980..0929F1 | `reset_players_09283e`, `reset_player_loadouts_092980` | Shared by the stage set-up and HOW TO PLAY, which used to skip both: spawn floor, pistol, 10 grenades, no vehicle. |
| 07A752..07A801 | `sort_u32_range_quicksort` | Now also returns D2 and D5 as the original leaves them (see below). |

Registers that outlive a frame: the sprite sort leaves its last pivot in D2 and the smallest value of its last upper part
in D5. The waiting root keeps both, so the VBlank handler finds them. D2 goes into the raster shimmer's wobble. `check_frame_lockstep.py` compares both with the registers that MAME's interrupts found in the wait: all 4,294 in the
Mission 1 recordings match. D5 counts
uploaded strips, and the upload leaves the unused rows of every 256th strip alone. A palette copy in the same VBlank
replaces D5 with the last palette's colours 10 and 11. `NativeFrameResult::wait_d2` and `wait_d5_low` carry them to the
next interrupt. A frame with fewer than two sprite entries keeps what the actors left; native play then reuses the
previous D2.

The scene's messages keep the text printer's state at `0x106546`, as `0x078FEA` does.

Verification: `check_system_return.py tutorial opening play` compares complete work RAM and VRAM at every root wait of three
scenes that the real session plays: HOW TO PLAY (1,116), Soldier Select with the Mission 1 opening (1,120), and Mission 1
with random buttons. All match. The single-actor checker also matches the scene set-ups `0x0C5382` and `0x0103E6`.

Errors that comparing random play with MAME found, now corrected:

- Crouching attacks: `0x093DE8` skips `0x093EB2`, so a grenade keeps `+0x7E` at 0. Native code set it to `0xFF`, which
  blocked turning around during the throw and chose the wrong state after it (`0x093C3C` instead of `0x093C34`).
- Continue (`0x0994E0`, `0x09954E`): the HUD's `+0x8B` is 0 while a player may continue (`0x0997A8`) and `0xFF` when the
  player cannot join (`0x0997B0`, which also blinks "PLEASE WAIT"). Native code had the two swapped. The director reads it
  through `0x098C4A`, so the mission clock ran on during the countdown.
- Last life: the item that `0x09000C` drops belongs to `0x1013EC` (`0x05E53E` through `0x002344`). Native code made it a
  child of the HUD, which moved it to the front of the update order. A spawn record of type 4 needs the floor search
  `0x09A06A` and is declined, as it already was for the player.
- Attract sequence: `0x08E818` stores the demo set-up `0x08E836` and leaves. Native code ran it in the same frame.

Limits:

- The shimmer's random wobble (`0x105BE2..0x105BE9`, `0x100013` bit 4 and 21 VRAM words) follows the D2 of the code that
  the VBlank interrupts. When that is an actor, only exact 68000 timing gives the value, so native play shows another
  wobble of the same kind. So does the original: two of its own sessions that began differently shared the phase in 3 of 555 frames.
- Driving from rest and crouching (`0x087E40`, `0x087E6E`, `0x087E90`, `0x087EBE`, `0x088254`) are declined. The scene
  does not use them; a vehicle that a player drives will.
- Frames that took the original three periods or more are played one by one from the state before them, and only their
  work RAM is compared (since the second attract demo, below). Native play keeps its full speed there.
- Where the original's logic runs over a VBlank, a sound command can leave one period earlier than in native play.

### The Second Attract Demo (2026-12-24, reference-observed)

An unattended cabinet shows another demo in every second attract loop: table `0x08E822` entry 1, stage word `0x10C31E` = 7,
two players. It needs actors that Mission 1 never uses. They are in `src/recomp/attract_demo.inc`, one struct for all of
them (`DemoActor`), and a frame that declines leaves work RAM untouched.

| P1 range | Function | Contract |
|---|---|---|
| 0BE4C0..0BE883 | `DemoActor::rebel`, `rebel_variant_0be4c0` | Rebel variant, entries `0x0BE5EC` (+0x90 = 0, watches for a stab) and `0x0BE614` (1, throws). +0x88 throw countdown, +0x70 its reload, +0x8A frames until it moves on to the handler at +0x80. |
| 039FA2..039FDD, 03A062..03A0AF, 03A110..03A275, 03A81E..03AB8D, 03B542..03B5D9 | `DemoActor::gunner` | Gunner. The three entries differ in the angle mask +0x8A and rounding +0x89. Stands, aims, fires +0x81 shots, dies. |
| 03B708..03B72F, 03B9C8..03BB69 | `DemoActor::gunner_shot` | His shot: sine table `P2 0x1E0106` / `0x1E0086` by direction +0x87, times the word from `0x0F6F56`. It bursts on terrain or a hit, water swallows it. |
| 03BC10..03C013 (parts), 03C064..03C325 (parts) | `gunner_*` helpers | Ground, reach, distance, turning, height and muzzle position. Each helper names its address. |
| 03D648..03D7A1, 03DD58..03DE3B, 03F1F2..03FC6F (parts) | `DemoActor::soldier` | Shield soldier: stands behind his shield, dies, corpse. +0x8E holds his flags. |
| 03EBF4..03EE47 | `DemoActor::shield_actor` | The shield, an actor of its own that follows the soldier. Its last hit sends the soldier to `0x03DCCE` and it flies off. |
| 03F992..03FAF1 | `run_demo_animation_callback` | Eleven hurtbox callbacks, 0x20 bytes each. The second hurtbox is used while +0x8E bit 4 is set. |
| 0C94A6..0C9625, 0C9674, 0C96EA..0C9703, 0C974C..0C99B5, 0C9D0C..0C9D1B, 0CA5BA..0CA63B, 0CA70C..0CA723 | `DemoActor::wall` | Six-panel wall, record `0x0CA7FC` + kind * 0x22. A broken panel redraws the seams to its neighbours, drops rocks (`0x0CB85A`) and throws eight items. |
| 0C9212..0C92DF | `DemoActor::dropped_prop` | Scenery on the wall. It falls when `0x10E84C` says the last panel is gone. |
| 05BE74..05C25B, 05D17C | `DemoActor::obstacle`, `obstacle_part` | Stands until the camera word `0x10E7A0` reaches +0x6C, then takes damage in stages (+0x6E). |
| 0659A0..0659F1, 06BFBE..06C019, 05E6E6..05E77D | `DemoActor::run` | One-shot effect, platform with terrain slot `0x06BF86`, and an effect that blinks out. |
| 0656A4..065749, 065376, 0654DA, 06563C | `run_demo_animation_callback` | The hut throws out one of its +0x6E items in one frame of four, and counts its frames. |
| 062D90..062E39, 062E40..062F6B, 05E568..05E5AF, 05E77E..05E7AD | `run_demo_animation_callback` | Item callbacks: turn, step counters, speed, puff, random flag, and the toss family `0x062E40..0x062F6B`. |
| 08BA36..08BA51 | `run_demo_animation_callback` | Tumbling body: the payload in pixels becomes its forward speed, +0x30 and +0x60. |
| 08CE24..08CE85 | shared with `0x08CE16` | Seven more rebel entries. Each stores its own immediate at +0x7F. |
| 0C9D4C..0C9D7B, 0C9EEA..0C9FED, 0C9FEE..0CA06D | `run_demo_stage_hook` | Functions called by camera script command `0x20`: one prop, and wall D7 at position `0x0C9FEE` + D7 * 4. |
| 05D20A, 09224A, 09262A | `item_pickup_callbacks` | Ammunition crate: ten rounds or grenades, and the text popup. |
| 08F078..08F0E3, 04A40E..04A445 | `reset_mission_state_08f078`, `reset_mission_state_08f094` | Mission reset. The demo set-up `0x08E836` calls it too. |

Comparing every frame, including those that the original needed more time for, corrected these older errors:

- `0x002E00` gives an actor a second palette for the white flash. The native soldier, shield and obstacle had none.
- `0x06231E` turns a rolling item to its direction of movement (`0x02E053E`). Only the case at rest was translated.
- The demo set-up left out the mission reset, which draws one random number and clears `0x105CC4`.
- The high-score scene starts camera script `0x0CBAD4`.
- `0x02E0050` ends with `eor.w D0,(A3)`. A `bpl` right after the call tests the word it stored in the table and not the
  number it returned (`p2_rng_stored_word_is_negative`). The title sparks (`0x0779B6`) had this wrong.
- The title sparks (`0x077978`) write D2 and D3 to their position without setting the high halves. These hold what the
  actor before them in the list left: its last drawn block, or the glow draw command at `0x077384` + letter * 8.
- Game over: `0x08F88C` runs straight on into the countdown `0x08F8BC`, so the red fade ends one frame earlier. The Game
  Over picture (`0x08F920`) had its own shortened copy of the scene set-up `0x09B180` and kept the old camera limits
  `0x10E7BA` / `0x10E7BC`. It now uses `start_scene_camera` like the other scenes. New random play found both.

Quirks of the original that are kept:

- `0x0BE7B6` loads +0x90 into the low byte of D0 and tests the word. The high byte is a frame count, so its stab branch
  almost never runs.
- `0x03F71A` loads player 1's address over player 2's, so the shield soldier compares player 1 with himself.
- `0x09224A` indexes the weapon bytes with twice the player number, so player 2's crate reads player 1's grenades.
- `0x03B5D0` and `0x03DD70` jump to themselves for ever when an actor dies without a hit class. Native code declines.

Preconditions: complete ROMs (1 MiB and 2 MiB) and a slot in the pool `0x1010A4`. Wall kinds 0 to 5 only.

Unknown or not translated: gunner states `0x03A276`, `0x03A2FE`, `0x03A3AA`, `0x03A44E`, `0x03A594`, `0x03A600`,
`0x03A722`, `0x03A796`, `0x03AB8E`, `0x03B1C0`; soldier states `0x03D7A2`, `0x03D7D6`, `0x03D82A`, `0x03D86E`, `0x03D964`,
`0x03D9DE`, `0x03DB16`, `0x03DC38`, `0x03DC58`, `0x03DCCE`, `0x03DE3C`; stage functions `0x0C9D1C`, `0x0C9D7C`,
`0x0C9DAC..0x0C9E2A`, `0x0C9E98`; the wall's way out of the screen `0x0C9626..0x0C9673`; item callback `0x062E3A`.
The demo reaches none of them. Random play in Missions 3 and 4 reaches the walking soldier (`0x03D656` with +0x6E set)
and `0x03D9DE`. The spark positions assume that the sprite list had room for the previous actor's blocks.

Evidence: OBSERVED spans ran in the demo and matched MAME. The other callbacks, rebel entries and wall positions 6 to 31
are translated from the code and tested with synthetic ROMs only (`tools/stage/attract_demo.cpp`).

### The Z80 Sound Driver and the YM2610 (2026-12-25, reference-observed)

`241-m1.m1` (128 KiB, SHA-256 `04507f3c2cbe1bd85eb7e9eda12cb61d6e6bf06e6e4442462564ee85665e4190`) holds the sound driver, its
tables, 17 songs and 222 effects. `SoundDriver` ([sound_driver.cpp](../src/recomp/sound_driver.cpp)) is the driver, routine by
routine, with the original's 2 KiB of work RAM (`0xF800..0xFFFF`) as its only state. Its spans are registered as `M1.code` and
`M1.data`, by address in the ROM.

| M1 range | Part | Contract |
|---|---|---|
| 1E00..1E7F, 1EDC..1F59 | `reset`, `command` | Reset, and the NMI that takes a byte from the 68000. 1 silences the chip and stops the driver, 3 resets it, everything else waits in a queue of 16. |
| 1E80..1EB8, 1E57..1E66 | `timer_interrupt`, `tick` | Timer A interrupts every 333 samples (5.994 ms). It only counts. Each count allows one pass of the main loop. |
| 1E3F..1E56, 1FEE..2138 | `main_loop_pass`, `next_command` | Square waves, FM, ADPCM-A, ADPCM-B, song, effects, then one queued byte. Bytes below 0x20 say what the next number means. |
| 1F5A..247B | envelopes, LFOs, slides | Building blocks of a voice, shared by its four kinds. |
| 24B3..440F | `square_*`, `fm_*`, `sample_*`, `stream_*` | The voices: each writes only the registers that changed. |
| 4410..4B71 | `find_voice`, `start_note`, `track_adjust` | The best voice for a note, by kind, priority and age. |
| 4C99..5232 | `song_*`, `tempo_*`, `effect_*` | 14 tracks of the song and eight of effects, tempo, fades. |
| 5233..5782 | `track_*` | The byte code of a track, with its jump table at 0x5385. |
| 5783..57E3 | `select_bank`, `open_pointer` | The four bank windows always show one straight piece of the ROM, so native code reads through one offset. |

Quirks of the original that are kept: a fade-in jumps to full volume; `0x4F9D` calculates the inverse logarithm of the fade speed
and does not use it; the FM level command always marks the fourth FM voice as changed.

Preconditions: the complete ROM, and song or effect numbers that exist. What follows the effect tables is other data. Some of
it hangs the original, and native code does not guard against it.

`Ym2610` ([ym2610.cpp](../src/audio/ym2610.cpp)) turns the register writes into samples of 144 clocks at 8 MHz. It is our own
integer synthesis of what the driver uses: four FM channels with the repeating envelope, three square waves with noise, six
ADPCM-A voices, the ADPCM-B stream and timer A. Timer B, the CSM and three-frequency modes, the LFO's depths and the hardware
envelope of the square waves are left out: the driver never uses them. The mix is MAME's: 0.98 for the chip's DAC, 0.56 for
each square wave. The levels of the square waves and the state of the noise generator at the start are measured from it.

`SoundSystem` ([sound_system.cpp](../src/runtime/sound_system.cpp)) joins both and gives each display period its 938 or 939
samples. The game's commands arrive at the start of a period. `GameSession` adds the system ROM's: 1, 3, 3 one period after
the attract sequence returns, the logo's jingle (2) seven periods later, and 3 one period before the cartridge starts again.

Evidence, from `tools/check_sound_driver.py`:

- OBSERVED, driver: all songs, all effects, tempo, fades and stops, the attract sequence, Mission 1 play and three returns to
  the system ROM. 185,003 passes of the main loop: work RAM without the stack, 989,575 register writes, replies and random
  numbers all equal. An instrumented copy reached 232 of 240 branches. The others belong to opcodes `0xC0`, `0xC9` and `0xD9`,
  a square wave's level command and the repeating ADPCM-B sample, which no song or effect uses.
- OBSERVED, chip: MAME's register writes give MAME's sound. 99.99% of the 16-bit samples are within 1, the largest
  difference is 2, and every sample end flag the driver read is equal.
- OBSERVED, native play: the attract sequence sends the original's 520 commands in its order. The gaps between commands of the
  system ROM are exact, with and without a coin.

Known differences and unknowns:

- The original's register writes are spread over a tick by the Z80's speed. `SoundSystem` gives each write the time of the
  port routine (358 clocks) and each voice its typical earliest place in the tick. Single writes are up to a few milliseconds
  off, so whole sessions sound the same but are not equal sample by sample.
- The driver's random numbers come from the Z80's refresh register. Native play uses a counter of its own instead.
- Commands within a period arrive at its start. The original sends them after the display work, up to 4 ms later.
- The analogue output filter of the real board is not modelled. MAME has none either.

### Mission 1 Off the Recorded Path (2026-12-25, reference-observed)

The recorded play-through shows one way through Mission 1. These states belong to the same mission, but only other play
reaches them. They are in `src/recomp/mission1_actors.inc` (`Mission1Actor`, on top of `DemoActor`) unless the table names
another place. A frame that declines leaves work RAM untouched.

| P1 range | Function | Contract |
|---|---|---|
| 06B358..06B4A9, 06B756..06B769 | `tank_attack` | SV-001 Slug Attack, button bit 7 (D) on the ground. The rider leaps off (`0x0D410C`, reason 1). The tank gains 0xB000 a frame up to 6 px, strikes the first wall with box `0x069BEC`, halts six frames and rolls back at 10 px. It leaves the list off the box `0x069B9C`. Play stopped in the tank more often than anywhere else. |
| 06B278..06B357, 06B53E | `run_attached_part_actor_in_work_ram`, lambda `sink` | SV-001 on water (surface status 5). It raises a wake and plays script 5, again at random intervals while +0x86 is set. The rider leaves once his script sets the hull's +0x81. |
| 06BC30..06BC65 | `tank_splash` | One splash while the hull's +0x87 is set; +0x88 marks it. |
| 00B146, 00B2C2..00B4A3, 00BB4C..00BCE5 | `hider` | Hiding rebel. Unseen, it creeps to the nearest player at +0x84 and strikes within 0x20 px. It hides again after eight frames in a player's sight, or once the scroll word `0x10E7A0` reaches its +0x7C. |
| 00B9F0..00BB0D | `bundle` | The bundle thrown down to it: drops, lands, unrolls, turns if mirrored, walks off at 2 px. |
| 048730..0487C7 | `grenadier_jump` | Jump of 16 px a frame (+0x70 = -0x19999) or a step off an edge (-0x5000). The speeds survive the terrain entry in +0x78 and +0x7C, so a wall does not slow it. |
| 053FEC..053FFD | `prop_leaves` | The armoured prop past its cull box: +0x67 = 0xFF, then `0x053FFE`. |
| 08C534..08C565, 08C5B0..08C619 | `charger` | Charging rebel: melee, turn, and with its patience +0x72 at zero one of the common rebel routines, picked by the N flag of a draw. |
| 0AC154..0AC1DB | `shot_burst` | A centipede shot that hit: bursts at a random -7..+8 px while it is on the screen. |
| 0ACDE2..0AD085 | `segment` | Centipede segments. Half burst at once, the rest fly off with smoke until they land or leave the box `0x0AE4C8`. `0x0ACDE2` counts the manager's +0x94 down, `0x0ACDF2` does not. |
| 04D29C..04D4E3 | `rocket_shot` | Rocket (weapon 1). +0x6C = 0 or 0x80 flies level and bobs around the target's middle; other angles fly up or down and drift to the target's X. 0x6000 faster each frame. |
| 04D6C2..04D7AB, 04D1C0..04D29B | `rocket_smoke`, `rocket_impact`, animation callback | Its smoke, and the flash that strikes once with the box in the script's payload. |
| 095DB2..095E01 | animation callback | Fires the rocket. The round is spent before the limit of shots in flight (`0x10C344`) refuses the shot. |
| 0A0BA0..0A0BF3 | `run_native_enemy_actor_in_work_ram`, lambda `turret_tail` | The boss turrets share one tail. With the link +0x6C destroyed it throws the burst piece `0x03B730` and dies. Three of the four native cases lacked it. |
| 08BB54..08BBB8 | lambda `death_reaction` | Hit class 0x0B (a knife kill) runs its new state in the same frame. Several enemies declined there. |
| 094898..0948F9, 094A0C..094A1F | `run_player_actor_in_work_ram`, case `0x094898` | The rider's side of a dismount. The record's +0x1D holds the reason: 0 the rider's death (or a leap at mission complete), 1 a leap (`0x0949B4`), 2 the vehicle sank (`0x094A0C`: speed 0x20000 up, then the fall `0x094074`), 3 and 5 on foot at once (`0x09390A`, 5 facing right), 4 the ejection, every other value a leap. |
| 040F98..040FAD | `run_attached_part_actor_in_work_ram`, soldier states | A soldier set down with surface class 3 (+0x6A) plays `0x042A5E` and waits as `0x040FAE`. |
| 08E040..08E043 | same, state `0x08E03A` | The sunbathing rebel without ground below it falls (`0x08D95A`) in the same frame. |
| 05B284..05B2D9, 0D5D2A..0D5D9B | merchant `0x05B22A`; the snow gunner's shot (a later mission) | With 0x1D free slots or fewer `0x0022E4` returns the scratch slot `0x1015E4`. The original writes the child's fields there and goes on; both refused before. |
| 04A5F8, 08B6F4, 08B762 | animation callbacks | Prisoner 0x24 px up; two more palettes for falling bodies (0x385 and 0x21A). |
| 098596..0985B7 | `probe_ground_with_lookup` (`motion.cpp`) | Ground probe with flag 0x20, set by a terrain marker: the first cell counts as empty without a lookup. The cell 8 px below is still tested. |

Weapons (`0x10C346`): 0 the shotgun, 1 the rocket launcher, 2 the flame shot, 3 the Heavy Machine Gun, 4 the laser. Mission
1's crates give only the Heavy Machine Gun (item kind 0) and the rocket launcher (item kind 2). Earlier versions of this file
called weapon 1 the shotgun and weapon 0 the rocket launcher.

Quirks of the original that are kept:

- The countdown +0x8A that would burst a flung segment in the air tests its high byte, which is always zero. `0x0ACFBE`
  therefore never runs from there.
- `0x04D75A` adds the lift to the smoke's Y speed. The random number it has just drawn is lost.
- The smoke is pulled toward its neighbour in the object list at +0x04, whatever that is.

Preconditions: complete ROMs and a slot in the pool `0x1010A4`. The hiding rebel, the segments and the splash follow
parent links that must point to objects.

Unknown or not translated: the ejection `0x0948FA` (reason 4, vehicle mode 4), which the SV-001 does not use; the prisoner
`0x00ADEE` with +0x72 other than -1 (Mission 1's only spawn has -1); the fat form's rocket `0x04D4E4` (Mission 4) and its script callback `0x095BB0`; the
charging rebel's callbacks `0x076018`, `0x0765AC` and `0x076846`, which need +0x77 set. No Mission 1 spawn sets it.

Evidence: SYNTHETIC. Every state was entered from work RAM of native Mission 1 play with seeded changes to its fields, and
each frame's work RAM and video writes matched silent MAME (`check_actor_states_reference.py`, families `hider`,
`grenadier`, `vault`, `charger`, `segment`, `tank` and `turret`, and `captured` for the rocket, the prop, the deaths, the
prisoner, the ground flag, the sinking dismount, the soldier in water, the falling rebel, the merchant and the snow gunner's shot). None of them has been recorded in an uninterrupted MAME session. Synthetic-ROM tests are in
`tools/stage/mission_one.cpp`.

### Mission 2 (2026-12-25, reference-observed)

Mission 2 (stage word `0x10C31E` = 1) has three areas (`0x10C320` = 0..2): the ruins, the tombs with their mummies, and the
shaft with the machine that follows the players up. Its 312 actor states are in `src/recomp/mission2_actors.inc`
(`Mission2Actor`, on top of `Mission1Actor`). The player states it brings are in `src/recomp/stage_data.cpp`. A frame that
declines leaves work RAM untouched.

| P1 range | Function | Contract |
|---|---|---|
| 07059E..07061B | `crate_breaks` | The falling crate `0x0704CC` broken. It strikes for eight frames with the box +0x70. With +0x6C = 1 it is the wall at the end of the first area and opens the way out (`0x054782`: three map patches, the doorway `0x0548E2`, the trigger `0x054850`). |
| 054850..05494B | `way_out`, `doorway` | While somebody lives, the players become invulnerable and walk to X +0x70 by themselves. Once everybody is inside the box +0x6C the area is over (`0x10C31D` = 0xFF). |
| 072D8C..072E2F, 08F3EE..08F49F | `wipe`, `run_mission_actor_wait_actor_in_work_ram` | The change of area: three fix columns a frame, covering and then uncovering. The director waits for its +0x5E. |
| 04D8E4..04D9F5 | `blast` | Shotgun blast (weapon 0). +0x6C is the angle. It strikes once and then loses an eighth of both speeds a frame, rounded down for negative ones too. |
| 04DE32..04E1B7 | `flame`, `flame_trail` | Flame shot (weapon 2). It slows, sinks, and licks along what it touches; after 0x0C frames only its trail is left. |
| 05DAFC..05DC6D, 0601F6 | `container` | Item containers, kinds 3..0 (+0x88). Kinds 0 and 1 may slide and fall. The script drops the item +0x6C. |
| 0148CC..014F19 | `civilian`, `civilian_effect` | Civilians who walk, hand over an item, or flee from a mummy. Hit class 0x10 turns one into a mummy. |
| 0B5784..0B6DAB | `mummy*`, `rolling_ball` (0763B8) | Mummies: wrapping breath (+0x95 = 0) or rolling ball (1); follow, stand or patrol (+0x6C = 0..2). Shot, they fall to pieces. `0x0B6562` is a sarcophagus. |
| 06CD6E..06DB47 | `bat*`, `carrier*` | Bats by +0x94: 0 a passing swarm, 1 a hunting colony of 1..32, 2 between three points, 4 a carrier that drops its load over a player. |
| 054D28..054EA7 | `scenery` | Four doorways with a terrain overlay and nine objects a passing player disturbs. |
| 048172..0482FF, 04900E..04942F, 064A70..064BAF | `buried`, `runner`, `bystander` | A buried find (two scores), the runner with a sack who tosses items when shot, and a man who can only be wrapped up. |
| 071DCA..072485 | `sand_stream`, `rockfall`, `rock`, `statue` | Sand along the shaft, falling rocks that break the floor, and the statue that rises once `0x105CD6` is set. |
| 0C8006..0C8285, 054C66..054D27 | `shaft_light`, `run_mission2_stage_hook` | The shaft's light and wall, drawn three rows of blocks at a time. The six functions the camera scripts call with command 0x20. |
| 0207C8..022263 | `boss*`, `beam_smoke`, `orb_flies` | The machine in the shaft. Its health comes from the difficulty table `0x0F0A6E`, and a second pattern starts at half of it. Its 17 parts respawn with every pose. The orbs steer by the tables at P2 `0x1E0086` / `0x1E0106` (68000 address `0x2E0086` with bank 1). |
| 09D9A2..09EEF5, 0D2DE6, 0D3F20..0D406F | `slugnoid*`, `boarding_player` | The Slugnoid, vehicle kind 3: two guns and ten shells. The boarding test is the SV-001's with another box. |
| 093122..0936E1, 0963C0 | player states | The mummy form (+0x91 = 3): wrapped until the bandages report through +0x5E, then 1.5 px a frame, its own jump, turn and spit. |
| 093736..0937A7, 096464 | player states | Growing fat and thin (form 2); the fat form raises dust when it lands. |
| 093848..09387D, 09A11C | player states | The pose at an edge: surface class 2 with the byte +0x6A. |
| 09462E..094681 | player state | Falling below the floor `0x10C354`. |
| 092DD8..092DFF, 09A06A | player state, `find_floor_beside_in_work_ram` | The respawn searches for the nearest floor beside the camera's middle. |
| 004CDA..004D93 | grenades | Grenades by the thrower's form: the mummy's by character, the fat form's upright and crouched. |

Animation callbacks added: `0x0601F6`, `0x014E40`, `0x014E74`, `0x014EA0`, `0x014F0E`, `0x0B6754`, `0x0B6794`, `0x0B679C`,
`0x0B6954`, `0x0B6D3A`, `0x0B6D5E`, `0x021D9C`, `0x022222`, `0x04930A`, `0x04934A`, `0x0493F0`, `0x064A70`, `0x09B92E`.

Quirks of the original that are kept:

- The boss tune's delay counts display periods, also the late ones. Native play has no late frames, so in a comparison the
  countdown +0x6E of the actor `0x0D7ADA` can differ. `check_system_return.py` leaves it out.
- The mummy's call `0x0B6D7A` compares its parent's X with itself, so it never acts.
- `0x0030B2` drops an actor beyond its box only when it also moves away. The last position is latched once a frame, by the
  frame number `0x105B0A`.

Preconditions: complete P1 and P2 ROMs and a slot in the pool `0x1010A4`. A mummy form grenade needs a character of 0..3.

Declined on purpose: `0x020958` when seventeen parts already exist, `0x06CF76` when its parent is not a hunting colony, and a
Slugnoid that has burnt past its last palette. None occurred in play.

Unknown or not translated: bat type 3 (`0x06CE6A`), which Mission 2 does not spawn; the fat form's rocket `0x04D4E4`; the
laser's script callback `0x095B1A` (no crate here gives it); the ejection `0x0948FA`; drowning, `0x09458A` (Mission 6).
Play went on to `0x0144F8`, the first actor of Mission 3, when this was written; see "Later missions".

Evidence: OBSERVED for the spans whose handlers ran in the uninterrupted MAME sessions listed in the handoff, SYNTHETIC for
the rest. The registry has the class of each span. Every state was also entered from work RAM of native Mission 2 play with
seeded changes (`check_actor_states_reference.py --family mission2`) and matched silent MAME in work RAM and video writes.
Synthetic-ROM tests are in `tools/stage/mission_two.cpp`.

### Later missions (2026-12-25, reference-compared)

Missions 3 to 6, the endings, the remaining attract scenes and whatever was still missing from Missions 1 and 2 are in
`src/recomp/campaign_*.cpp`: 6,719 functions behind 4,156 states, 398 animation callbacks and 94 stage hooks, sorted by the mission whose scripts reach them (`campaign_shared.cpp`: more than
one mission; `campaign_others.cpp`: the scenes outside the six missions). `campaign_dispatch.cpp` says which address names what.

**How they were made.** These files were drafted by a private tool from the disassembly of the reader's own ROM, not written by
hand, and then compared with MAME. The tool follows every path from an entry, turns register use into parameters, results and
local names, and rebuilds the control flow as `if`, `while` and a few `goto`. The result is ordinary C++ on work RAM. Nothing is
interpreted while the game runs: there is no 68000 register file, no program counter and no condition code. The tool is not part of
the repository. The files may be edited by hand; a change needs the same comparison as any other code here.

**Reading them.** A member function `f_XXXXXX` is the original routine at that address, with its span in the comment above it.
Registers it reads are parameters (`d0`, `a1`), registers its callers use are its results. `byte(0x5B)`, `word`, `lng` are the
fields of the actor A6; `r8`, `r16`, `r32`, `w8`, `w16`, `w32` address P1, work RAM or P2's second bank. Shared original routines that had a verified native
version are called by name instead (`tick()`, `stand()`, `spawn()`): the services declared in `campaign_actor.h` and defined in
`campaign_services.inc`.

| Part | Contract |
|---|---|
| States | `run_campaign_actor` runs one frame of the state an actor's handler names. Preconditions: complete P1 and P2 ROMs and an actor in the pool `0x1010A4`. |
| Second translations | A state that also has an older hand-written version runs the one in `campaign_*.cpp`. The older versions stay for their unit tests and as documentation of what the state means. Twenty states are the other way round, see below. |
| Animation callbacks | Script opcode 0x14, by address. |
| Stage hooks | The functions camera scripts call with command 0x20. |
| Failure | Whatever has no native answer (an odd or unmapped address, a handler nobody translated, more than 32 nested calls) calls `fail`. The frame is then dropped whole, with work RAM as it was, and the game stops with that address. |
| Registers from elsewhere | The scheduler `0x00245C` enters every state with A0 = its own address. Other registers hold whatever the previous actor in the list left. Where a state reads one, it gets `kFromElsewhere`. Where the value would matter, the frame is refused (the terrain query near a moving platform) or worked out by hand from the actors before it: the title's spark `0x077978`, and `0x0AA6AC` in the scene before the last boss, which makes D0 and D1 the origin of an empty layer (`left_by_scene_parts`: the scene's step, and `0x0F00` over the animation wait looked at last). The score screen's texts keep A2 as the printer's argument pointer (`0x106554`, `0x10E806`). It is `0x109204`, which `0x07A84A` leaves at the end of the scene renderer. The texts have no arguments, so nothing reads it. |
| Writes to ROM | Lost, as on the cartridge. |

**What a routine leaves in registers.** Some callers read registers a routine changed only in passing. These are modelled, because
they show on screen or decide something:

- `0x002EDA` (refresh): D0, D1 the new position, D2, D3 the old one, D4 the reference object's X with its fraction.
- `0x07A87E` (sprite): clears D4 above its low byte, unless there is no frame or the sprite list is full. `0x09EAB8` compares a word of
  which only the low byte was loaded, so a Slugnoid whose list was full can keep a gun that is already gone.
- `0x078186` (hurt boxes): D0 is the clipped left edge, the list cursor or 0xFFFF, with +0x58 in the low byte.
- `0x086098` (palette): D0 is the slot, with the high word 0xFFFF for a new and 0 for an old slot; D1 = +0x1B.
- `0x002FFA`, `0x0030B2`, `0x0036A0`, `0x099EEC`, `0x09A2C4`: positions, distances and the ground's offset.

**Hand-written on purpose.** The tool cannot express these: the rebel states that read what `0x002A4E` or a ledge test leaves in D2
(`0x08D01E` to `0x08D91C`, `0x08E2A4` to `0x08E49E`), the event script interpreter, which saves its stack pointer (`0x0906D6`,
`0x0906E0`, `0x090B82`, `0x090B98`), `0x0770A0`, `0x09F5A0`, `0x0BE79E`, the title's spark, and the rooms that call the system ROM
(`0x08E772` to `0x08ECE0`).

**Errors of older translations found by comparing both.** The time-over banner `0x08F666` waited a frame too long. The rebel's sway
`0x08E010`/`0x08E03A` was off by 1/65536 pixel per frame. `0x00DFB0`, `0x03B718`, `0x093B42` and `0x0CBF5A` differed in cases the earlier recordings did not
reach. Play now uses the exact versions.

**Found by long play** (`tools/check_full_play.py`, 2026-12-25), where no comparison of single frames had shown them:

- `0x08C6B6`, the spring that pulls a sunbathing rebel: with no player on the field `0x08C6D2` skips the `swap`, so the pull's low word is the follow
  centre's X, not 0. The hand-written version had 0; the drafted one was right.
- **An actor with children that leaves stays in the list.** `0x002372` only marks it dead (`0x214A`) until its children are gone, and the
  scheduler resumes at the actor itself. A state that runs another one in the same frame took "resumes at itself" for "still alive" and went on with
  its own rest. Seen with `0x08BE8C`: a tumbling body, already blinking, is hit again, spawns a splash and leaves; its body then ran a
  second time. `actor_left` now looks at the handler as well: the ROM writes `0x214A` to (A6) nowhere but in `0x00234E`.
- `0x07F994`, the wait for the previous sprite list, was missing. See "Joined-on frames" in [runtime-plan.md](runtime-plan.md). Without it a coin
  on every other frame of the title stopped native play.

**Faults of the original in states play cannot reach.** The comparison enters states from random work RAM. In these the original
itself crashes or hangs, and native play stops with the address instead:

- `0x07A8E4` and `0x07A8F6` return with ROM bank 0 mapped when the sprite list is full. A state that then reads P2's second bank gets
  the wrong data until the next bank switch (`0x030512`, `0x030540`, `0x03078C`).
- `0x09896C` executes `trap #15` when +0x68 is 8 to 0xFE.
- `0x099128` looks for a free character for ever when `0x10C51E` has all four bits set, which takes four players.
- Null or odd pointers in place of a parent, a script or a scene: address errors at `0x077FC0`, `0x064F90`, `0x0860AC`.

**Not reproducible.** The heat shimmer's wobble (`0x0537D6`) mixes in D2 of whatever code the VBlank interrupted. After a frame that
took the original longer, that value depends on 68000 timing to the cycle.

**A register from the actor before.** `0x0ACDA2`, a destroyed centipede segment, loads only the low byte of D0, and `0x05E934` compares the
whole word with 3 (both players have hit). The high byte is what the actor before it in the list left. That is always the segment's own node
(`0x0ACA6C`, `0x0ACB1E`): `0x0022E4` inserts a new actor right behind its creator, and the node creates its segment (`0x0ACA46`) and nothing else. The
node ends with D0 = +0x5F + 0x8E, a byte. So the high byte is 0, as in native play.

Unknown: what most of these routines are for. Names were given only to what somebody has read. Native play (random players and a
player that follows the camera script, in every area) never entered 841 of the translated states: 153 can be reached from a stage
script, 461 belong to kinds of actors no script names, 227 have no known path. Another 468 addresses that look like handlers have no
path either and are left out.

Evidence: SYNTHETIC in the registry. Every callback and hook and every state was run in silent MAME and natively from the same work
RAM and compared (work RAM, video writes, the actor to go on with), at least one frame each with the final code. The work RAM came
from native play, from seeded changes to it and, for states play never entered, from another actor with the handler replaced. In three of
those (`0x011F30`, `0x033EA4`, `0x0595DC`) both sides only stopped at once on the foreign actor's data; they were really compared on 2026-12-26,
on actors of their own kind (327 frames, all equal). Not
settled by that comparison: the title's spark (depends on the actor before it) and the score screen's argument pointer, both exact in
whole sessions, and the memory-card rooms `0x08E772`, `0x08E7DC`, `0x08E906`, `0x08E972`, where the system ROM takes over: their
frames differ in the card bytes `0x10FCF4`, `0x10FD01` to `0x10FD03`, `0x10FDC4`, `0x10FDCE` and `0x10FDCF`. Recorded sessions of every mission are compared by `check_system_return.py --random KIND:SEED:MISSION.AREA`, in
stretches: native play starts again from the original's state at least every 60 logic frames and at every slow frame; see
the [handoff](handoff.md) for which were run. The data tables these routines read are not registered one by one: they are read from
the player's ROM at run time, whose SHA-256 is checked as a whole.

### Checked as a graph (2026-12-26, reference-compared)

Playing shows only the places somebody gets to. This looks at the program itself: `tools/rom_graph.py` and `tools/check_branches.py`, usage in
[infrastructure.md](infrastructure.md).

**Is everything translated?** From the vectors and the cartridge header, along branches, calls and jump tables, 15,119 instructions can be reached.
With every state, animation callback and stage hook that scripts or tables name it is 111,280 (110,457 before the developers' menu was followed). All of them are in a
registered translation but 38, in the known places below. The sound program has 7,534 instructions reachable from reset, timer and command, all registered. 229 pieces that had been translated were
missing from the registry and are in it now (`campaign_part_XXXXXX`, `sunbathing_rebel_in_view_gate`), and 12 of the sound program.

| Place | What it is |
|---|---|
| `0x04E874` | A camera command's hook that creates `0x072E86`. Nothing names the script at `0x04E77A` that calls it. |
| `0x053B90` | The state that `0x053B8A` sets, in a routine at `0x053B64` that nothing names. |
| `0x0601F0`, `0x0D0026` | Data that decodes as instructions: tile numbers, and words of the tables at `0x0154D4`. |

`trap #$F` (`0x000ED4`) stops the game with the system ROM's error screen. A message in text follows it (`Pattern ptr error`, `tk254 takasa err`), which is
no code. Outside the graph, 3,530 bytes in 46 places still decode as plausible instructions; no code and no data names them.

**Does each branch go the right way?** The conditional branches have 26,788 ways out. 25,740 of them (96.1 %) were taken in runs that were equal on both
sides (24,546 of 26,566 on 2026-12-26, before the developers' menu was followed). The recorded whole games alone take two thirds. The rest comes from single routines on made-up work RAM:
actor states, animation callbacks and stage hooks, about 4,000 altogether. `build/branches/cases` holds the 14,440 states that take them and run in a minute.

Searching once more with **every state and callback counted by itself** (`--each`) tries shared code from each place that uses it: 103,684 states, 55 of
which differ, for the reasons below. With the limits that these reasons gave the search, 18,382 of 18,476 further states agree, 5 differ (the memory card rooms) and in 89 the original
itself fails. The 15,621 drawings of `--sprites` all agree, and so do 7,976 states without a free actor.

What is left, 1,048 ways out (2026-12-29). `check_branches.py --why` gives the reason for 849 of them, either proved by `tools/prove_branches.py` from the ROM alone or read from the code
and written down in `tools/branch_reasons.txt`:

| Ways out | Why no run takes them |
|---:|---|
| 489 | Copies of the drawing loop for columns that need a sprite 13, 18 or more than 20 tiles wide. The ROM's 20,816 sprites have none. |
| 106 | Proved: whatever is in work RAM, the numbers that the code has just set never open them. |
| 48 | The same value was tested the same way just before, often because a routine is called twice. |
| 56 | The original's own error stop (`trap #$F`). |
| 49 | Power-on and interrupt code. No single routine reaches it; `check_power_on.py` and the whole games compare it along the way that the machine goes. |
| 26 | The developers' switches `0x10F000` and `0x10F001`. Only their menu sets them; native play declines them. |
| 24 | A terrain surface outside its own cell (unit test `surfaces_stay_in_their_cell`). |
| 51 | Characters that no text has, a failing memory card, a cabinet switch that this board lacks, and eight smaller reasons, all in the file. |

**199 ways (0.7 %) have neither a comparison nor a reason.** Their native code comes from the same listing, but nothing confirms these ways. Aimed walks through the code and
6,680 states that changed several inputs at once closed one or two each at the end, and no state that MAME accepts gave a difference. 93 are in the actors' code, 38 around the terrain and the
continue screen, 29 in scene changes and palettes, 17 in the shared library, 16 in text and sprites, 6 are carries of a long division. Many of them look impossible as well, for instance because a
caller has asked the same thing before, but nobody has shown it.

For the sound program it is 1,668 of 1,778 (93.8 %), from its recordings.

**Faults found and fixed.** Three routines answered differently from the original in states that play can hold, a fourth only far off the screen, and two places stopped native play:

- `0x0982E2`, the terrain driver, beside a moving platform: which object's frame the loop ends in (see `drive_discovered_terrain_collision` above). Test: `foundation`.
- `0x09000C`, the weapon a player drops with the last life, when fewer than 30 actors are free. `0x0022E4` then hands out the spare actor `0x1015E4`, and the original
  goes on writing to it; native code left that out. Test: `campaign`.
- `0x0030B2` and `0x003170` (is a box on the screen?) subtract 16-bit words and look at the sign of the result. Native code compared signed numbers, which gives another
  answer for differences beyond 32,767. Test: `system_io`.
- `0x07A428`: when a menu window closes, the windows under it are drawn again, and their letters stay hidden where another window covers them. Test `closing_menu_window` in `campaign`.
- `0x011DBA` looks at the time that the animation step `0x002A4E` leaves in D0. Native play stopped there when the animation had just ended. It is worked out now
  (`player_animation_time_left`). Test `animation_leaves_its_time` in `campaign`.
- `0x0023B0` as a **state**: an actor whose only task is to leave. The routine was translated, but the dispatcher did not know it as a state, so native play would have stopped there (2026-12-28). Test
  `state_that_only_leaves` in `campaign`.

**Combinations.** The first of these was not found branch by branch: each branch had been equal in some state. It took a platform that comes last in the list and moves
against the actor, and a two-player game showed it. Hence two more comparisons, which do not ask for new branches. `--platforms` puts moving platforms at random beside
the actors of all 2,578 routines that use the terrain, half of them into a corner between a wall and a floor: 35,000 states, no difference. Of the last 20,000 of these the old
code gets 33 wrong. `--random` gives every routine states with 1 to 16 changes: of 74,012 states of about 4,000 routines
7 differ, all of the kinds below. In 395 more the original itself crashes or never ends. `--items` is for one thing that neither games nor the search had reached:
the bonus for coins (`0x05F312`, `0x05F32A`) collected within 15 frames of each other (`0x05D466`). All 74 items of the table at `0x05F1DA`, in 70,000 pickups by either
player, both or a third, with every weapon, near the ammunition's limits, in vehicles and as a mummy: no difference. Where a third takes a weapon crate, both sides stop:
the original has a `trap #15` there.

**Differences that remain, and what they are.** They come from work RAM that play cannot hold:

- The states of the director `0x08E75E` to `0x08E972`, where the system ROM takes over: these runs have no memory card service. With it they are compared in
  whole sessions ("Memory card and menus" below).
- A full sprite list (`0x11D0` bytes of sprites, or `0x400` bytes, 256 entries, to sort): `0x07A87E` then returns at `0x07A8E4` or `0x07A8F6` with P2's bank 0 in
  place. The next routine or script in P2 is then read from there, where there are only zeros: a random number (`0x2E0050`, called from hundreds of
  places) would run through them to the end of the ROM and out of it. Native play has no banks and goes on. In 24 scripted games of 16,000 to 22,000 frames, half of
  them with two players, the lists never held more than `0x75C` and `0x174` bytes.
- The terrain table pointer `0x10C360`, the actor table `0x106386`, the free list `0x105ACC` and its count, a pointer that leads somewhere else or into a mirror of work RAM,
  and a place beyond the 32 of the sound ring (`0x105AF8`), whose end lies on the read position.
- Numbers beyond a table: a mode of `0x0600` at `0x0D4D1C` jumps far past its jump table; a health of the Mission 6 boss `0x0BF69C` that is no multiple of 5 would give it a
  fifth stage, for which `0x0C02F0` fades to whatever is in D1. All its values at `0x0F70A2` are multiples of 5.
- Positions, speeds or a camera near the ends of their words, where the two sides round or clip in a different order (`0x02AF20`, `0x02FDD4`, `0x043826`,
  `0x04188C`, `0x08D170`, `0x0CD84A` and others) or a division overflows (`0x0A0E62`).
- `0x01F244` reads ROM word `0x00006C` through a forgotten A6. That is in the vectors, which the system ROM swaps for its own after a crash; the comparison
  now selects the cartridge's vectors for every case, as they are in play.
- `0x04D334`, the older rocket: a level attack box whose left edge is below 0 and that is cut by the screen's edge leaves D0 = `0xFFFF0000` when nothing is hit
  (`CombatAttackDispatchResult::miss_d0`). The rocket's own box `0x04D170` begins at 0, so play never sees it. Both translations do it now.

**Memory.** The search found one place where native code could write outside work RAM: the hurt boxes' list position `0x105FDA` is used without a
limit (`0x07828C`), and play only ever counts it down from `0x300`. The type of work RAM (`WorkRam`) now wraps every index at 64 KiB, as the hardware repeats it up to
`0x1FFFFF`; the drafted files did so before.

### Terrain code block by block, and counted cycles (2026-12-27, reference-compared)

Actors in play now move through the terrain with `recomp::detail::Terrain` (`src/recomp/terrain.cpp`), a translation of `0x09745E..0x09ABAD` block by block: the entries
for actors and players, the driver `0x0982E2`, the probes, the vehicle's physics, the scan of pushing actors `0x07844E` and the node refresh `0x002EDA`. It leaves the whole
scratch block `0x10C356..0x10C3B5` as the original does. The functions in `motion.h` that take work RAM are its callers; the older ones that take values, `drive_discovered_terrain_collision` among them, remain
for the reference checks and unit tests.

It fails (`ok` false, `nullopt` outside) only where the original does: an address outside the machine's memory, its TRAP, a search without an end.

**Cycles.** This code and the other routines that actors share add the 68000 cycles of the path they took to `CartridgeRam::cycles`. The counts follow the instruction timing tables, with the
entry's RTS and without the caller's JSR. The pacing model reads them ([runtime-plan.md](runtime-plan.md), "Original pacing"); they change nothing in a frame's result.
Since 2026-12-31 these count too: the path scripts' `0x010DEC` with `0x011018`, the second copies of the map drawing `0x096C62` and of the column heights `0x0966F4` that the campaign code uses, `0x0A12BA`, `0x0022D4`, `0x0030B2`, `0x003170`, `0x0032A8`, `0x003400`, `0x003462`, `0x078678`, `0x08C6B6`, `0x08C848`, `0x08FC02`, `0x092882` and `0x09F1BC`, the paths of `0x08E03A`, the heat shimmer's VBlank callback `0x0537EC` (what it takes beyond the RTS at `0x000DAC`), and the animation
scripts' own calls of `0x04A5F8` and `0x04A606` (a step up or down with a refresh of the position), which were 408 cycles short.
`check_branches.py --shared SEED` lets silent MAME and native code run the same routine from the same work RAM and compares the cycles of every call as well as its result. Of 13,751
calls with seed 7, 13,661 agree and in 86 the original itself fails. Four differ or are declined, all from work RAM that play cannot hold: a full sprite list, which leaves P2's bank 0
in place ("Differences that remain" above; `0x002A52`, `0x096F36`), and animation counters 32 steps behind or a pass count that never comes round, for which native code stops after 64 steps
(`0x002A4E`, `0x002A52`).

### Memory card and menus (2026-12-27, reference-compared)

**What the cartridge does.** With a card in the arcade machine's slot, the director asks two questions through the window code `0x079E1A..0x07A5CC` that the
home console's menus use as well:

| P1 | When | What |
|---|---|---|
| `0x086D40` | A game was started (state `0x08EBA2` waits) | Looks for the game's file (0x0241). If there is one: "DATA LOAD ?" (`0x0868B0`). YES loads it, then "LOAD OK." (`0x086A2A`) and "STAGE SELECT" (`0x086A8A`) up to the last mission reached, or "LOAD NG." (`0x086A12`) if its sum is wrong. |
| `0x086DC2` | A game has ended (state `0x08ECAA` waits) | "DATA SAVE ?" (`0x086B7C`). YES deletes file 0, saves the record and calls CARD_ERROR, then "SAVE OK." (`0x086C6C`) or "NO SAVE." (`0x086C84`). |

The record is 32 bytes at `0x10C248` with its sum at `0x10C266`. `0x086D16`, which makes an empty one, counts one too many and also clears `0x10C268`.
A closing window draws its blanks with the high byte of D1 that the actor before it has left. That is the director, which has just drawn the credits (3).
The code is `src/recomp/campaign_menus.cpp`; `NativeMemoryCard` in `NativeActorHost` stands for the system ROM's two calls.

**The system ROM's service** (`runtime/memory_card.h`), read from its disassembly and compared with recordings. CARD (`0xC00468`): command `0x10FDC4` (0 format, 1 search,
2 load, 3 save, 4 delete), answer `0x10FDC6` (0x80 no card, 0x81 not formatted, 0x82 no such file, 0x83 damaged, 0x84 full). The header of `memory_card.h` describes the
2 KB layout. Files are chains of 64-byte blocks; a save writes the new chain before it frees the old one, and either copy of the block table repairs the other.
CARD_ERROR (`0xC0046E`) on an arcade machine formats a card that a save found unformatted or damaged, and saves again. A format takes 2.93 display periods, the other calls
0.003 to 0.062; `CartridgeRam::cycles` gets them, so the pacing includes them.

**Power-on.** The hardware test looks at the card in period 237. A formatted one costs 3,066 pixels, an unformatted one 274,552: the test overwrites it with patterns, leaves it
unformatted and calls USER three periods later.

**The reminder.** When a finished game returns with a card in the slot, the system ROM shows "YOUR CARD IS STILL INSERTED." in its own font from the third period on,
lit for 22 of 32 periods, and calls USER after 260 periods, not 2. Sound commands: 1 in period 1, 3 in 2, 1 in 258, 3 and 3 in 259. The system ROM's loop (`0xC1155E`) looks only at its
count and at the card, so a coin does not shorten it, and only the way back from a game leads to it.

Verification (`check_system_return.py`): the scenes `card_save`, `card_refused`, `card_new`, `card_load`, `card_unused`, `card_again` and `card_damaged`, 2,767 frame root waits
with complete work RAM and VRAM; the case `card`, 262 pictures of the reminder and the restart behind it. `check_power_on.py`: 32 pictures each around the test of a formatted and of a new card.
Unit test: `test_memory_card` in `display_tests`.

Limits: a card cannot be pulled out or changed during play (the original ends the reminder then). CARD_ERROR's own screens for a full, damaged or write-protected card are not drawn; a card that only
this game uses never fills up. Without `sfix.sfix` the reminder has no letters.

**The developers' menu.** What this documentation called "the operator's test menu" is none. The code at `0x001996` opens it from a pause, and a pause needs `0x101099`, the copy of
the system ROM's developer byte `0x10FE80`, which is 0 on every machine that was sold; the operator's menus are in the system ROM. It holds SNK's own tools ("SET DEBUG DIP", "TEST STAGE", "COLOR BAR",
"TEST2 for YAMADA" and more). The menu, the rooms it leads to and the home console's set-up menu (`0x0861B6..0x0868AF`) are translated (`0x001A94..0x001E9A`, `0x058DCE`, `0x059126`, `0x08E9BE..0x08EAF0`).
Their 15 states were compared with MAME by `check_branches.py --random 40`: 519 of 520 states agree; the other has a window pointer that leads nowhere. Before that, `step_pause_check_and_tick_in_work_ram`
had the menu's answer the wrong way round: 0 means that it is still open. Native play itself does not run the pause; it would stop there with the "root actor" message.

### Operator's settings (2026-12-28, reference-compared)

The cartridge names its settings itself, once per region (P1 `0x000FF6` for Europe and the USA, `0x0011EC` for Japan): 16 bytes of name, 16 of defaults, then the texts of the menu.

| Byte | Name in the ROM | Read by |
|---|---|---|
| `0x10FD88` | HERO, 1 to 99 | `0x099154`: lives of a player who begins |
| `0x10FD8A` | CONTINUE | `0x0994E0` |
| `0x10FD8B` | DIFFICULTY | `0x0207FA` and the level tables, `0x08E620` (display) |
| `0x10FD8C` | PLAY TIME | `0x0013EA`: 60, 70, 80 or 90 from `0x0013E2` |
| `0x10FD8D` | DEMO SOUND | `0x002686` |
| `0x10FD8E` | PLAY MANUAL | `0x08EBB4`: the HOW TO PLAY scene |
| `0x10FD8F` | BLOOD | `0x00373E`, `0x05BE22`: which palette, red or white |
| `0x10FD91` | CREDIT/LEVEL | `0x0013B2` (bit 1, credits), `0x0013CA` (bit 0, level) |
| `0x10FD92` | LANGUAGE | `0x00083C`, into `0x100000`; read at `0x052772`, `0x0C5748` and `0x0C754A` |

All of these were translated before; the settings only had no way in. `runtime/operator_settings.h` is that way, in place of the system ROM's menu. The menu itself is not reproduced, nor are the switches on the board.

Verification: `check_full_play.py --settings`, complete work RAM and VRAM in every logic frame, the original with the same bytes in its backup RAM: nine games over Missions 1 to 6, 168,021 frames, all exact.
Between them they use difficulty 1, 2, 3, 7 and 8, lives 1, 9 and 99, play time 60, 70 and 80, the four languages, the corners with nothing, credits and both, red blood, no continues, no demo sound and no HOW TO PLAY scene. Exact as well: 2,502 frames of
Mission 1 with play time 90, a Game Over with one life, continues off and only the level shown (10,774), the attract sequence without sound and HOW TO PLAY (1,282) and a session report with settings (6,482). With a wrong setting on one side the same comparison fails in the first frame.
Unit test: `test_operator_settings` in `display_tests`.
