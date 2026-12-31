#!/usr/bin/env python3
"""Measure the original's frame costs in MAME for the pacing model (src/runtime/original_pacing.cpp).

  record NAME [--script FILE] [--events ...] [--pokes ...] [--stop N]
      Play one session in silent MAME with tools/reference_frame_cost.lua, into build/frame_cost/NAME.txt. FILE is an input
      script of display_probe; its period 0 is MAME's frame 1210, and a coin is inserted at frame 1200.
  record NAME --play FILE
      The same for a script of tools/check_full_play.py (build/full_play/*.txt): long play, by logic frame. What native play
      needs to follow it, the length of every frame, is kept in build/frame_cost/plays for `count`.
  count [NAME...]
      Play those games natively (display_probe follow) and note beside the cost of every actor's frame how much of it the
      translated code counts by itself (CartridgeRam::cycles). Needed again whenever more of the code counts.
  fit     Print what the counts of the interrupts and of the staging leave: the constants of original_pacing.h and frame_runner.cpp.
  table   Write the cost of every recorded actor state to src/runtime/original_pacing_table.inc.
  check   Compare the length of every recorded frame, in display periods, with the model's (display_probe pacing).

A state's cost here is what the translation does not count. It has two, the average of the frames that stay in it and of those that
leave it, and a few states a third, for every sprite they draw. Recordings that `count` has not followed (short scenes) give the whole
cost, for the states that no other has. Only frames after the first 900 matter. The recordings hold nothing of the game but handler
addresses and times; they stay under build/.
"""
import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess

from audit_recomp import ROOT
from check_full_play import last_place
from mission1_capture import DEFAULT_MAME, DEFAULT_ROMS, check_roms
from reference_environment import clean_reference_environment

OUTPUT = ROOT / "build/frame_cost"
TABLE = ROOT / "src/runtime/original_pacing_table.inc"
PLAYS = OUTPUT / "plays"
FRAME_FIELDS = 5      # of a VBlank interrupt, "I"; `count` adds a sixth
WELL_FORMED = re.compile(r"A( [0-9a-f]+:-?\d+(/-?\d+,-?\d+(/\d+)?)?x?)*\s*|[FI]( -?\d+)+\s*|N \d+ \d+ \d+ [0-9a-f]+\s*")
Frame = collections.namedtuple("Frame", "at actors root palette staging words sprites counted interrupts timers callback periods")


def record(args):
    check_roms(args.rompath)
    home = OUTPUT / "mame" / args.name
    folders = [("cfg_directory", "cfg"), ("nvram_directory", "nvram"), ("state_directory", "states"), ("homepath", "home"),
               ("snapshot_directory", "snapshots")]
    for _, folder in folders:
        (home / folder).mkdir(parents=True, exist_ok=True)
    out = OUTPUT / f"{args.name}.txt"
    env = clean_reference_environment()
    env.update(MSLUG_COST_OUT=str(out), MSLUG_COST_STOP=str(args.stop), MSLUG_COST_EVENTS=args.events, MSLUG_COST_SHIFT="1210",
               MSLUG_COST_SCRIPT=str(args.script.resolve()) if args.script else "", MSLUG_COST_POKES=args.pokes)
    play = home / "play.bin"
    if args.play:
        env.update(MSLUG_COST_PLAY=str(ROOT / "tools/reference_full_play.lua"), MSLUG_PLAY_SCRIPT=str(args.play.resolve()),
                   MSLUG_PLAY_OUT=str(play), MSLUG_PLAY_STOP=last_place(args.play.read_text(encoding="ascii")), MSLUG_COST_EVENTS="")
        args.stop = 60 * 4000
    command = [str(args.mame), "mslug2", "-noreadconfig", "-rompath", str(args.rompath), "-nonvram_save", "-noautosave",
               "-sound", "none", "-video", "none", "-nothrottle", "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script",
               str(ROOT / "tools/reference_frame_cost.lua"), "-seconds_to_run", str(args.stop // 59 + 30)]
    for option, folder in folders:
        command += ["-" + option, str(home / folder)]
    if args.play:       # a machine that has been used before, as in tools/check_full_play.py
        first = [part for part in command if part != "-nonvram_save"]
        at = first.index("-autoboot_script")
        del first[at:at + 2]
        first[first.index("-seconds_to_run") + 1] = "16"
        subprocess.run(first, cwd=home, env=clean_reference_environment(), stdin=subprocess.DEVNULL, check=True, capture_output=True, timeout=300)
    run = subprocess.run(command, cwd=home, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=3000)
    if "FRAME_COST_DONE" not in run.stdout:
        raise SystemExit(f"FAIL: the recording did not finish: {(run.stdout + run.stderr)[-400:]}")
    damaged = sum(1 for line in out.open(encoding="ascii") if not WELL_FORMED.fullmatch(line))
    if damaged:
        out.unlink()
        raise SystemExit(f"FAIL: {damaged} damaged lines in the recording of {args.name}; removed")
    if args.play:
        PLAYS.mkdir(exist_ok=True)
        keep_lengths(play, PLAYS / f"{args.name}.bin")
        play.unlink()
        shutil.copy(args.play, PLAYS / f"{args.name}.txt")
    print(f"{args.name}: {sum(1 for _ in frames(out))} frames")


def keep_lengths(recording, kept):
    """A recording of tools/reference_full_play.lua without the work RAM and VRAM blocks that say nothing about time."""
    blocks = {at // 64 for at in (0x8A, 0x8D, 0x6656, 0x7C2C, 0x9202, 0xC247)}
    with recording.open("rb") as source, kept.open("wb") as target:
        while head := source.read(13):
            entry, frame, period, count, counted = struct.unpack("<HIIHB", head)
            data = source.read(66 * count)
            wanted = [data[at:at + 66] for at in range(0, len(data), 66) if struct.unpack_from("<H", data, at)[0] in blocks]
            target.write(struct.pack("<HIIHB", entry, frame, period, len(wanted), counted) + b"".join(wanted))


def count(name):
    """Join what native play counted to the recorded costs. Both list the same actors in the same frames."""
    counts = PLAYS / f"{name}.counts"
    follow = [str(ROOT / "build/Release/display_probe.exe"), "--original-pacing", "follow", str(ROOT / "ROM/extracted"), "machine",
              str(PLAYS / f"{name}.bin"), str(PLAYS / f"{name}.txt"), os.devnull, f"costs={counts}"]
    subprocess.run(follow, check=True, capture_output=True)
    # The original's list ends with an actor that ends the scheduler's loop, P1 0x0015BA.
    native, staging, vblanks = [], [], []
    for line in counts.open(encoding="ascii"):
        _, _, last_staging, last_vblanks, *items = line.split()
        native.append([re.fullmatch(r"([0-9a-f]+):(\d+)/\d+x?", item).groups() for item in items] + [("15ba", "0")])
        staging.append(last_staging)        # both belong to the frame before
        vblanks.append([] if last_vblanks == "-" else last_vblanks.split(","))
    counts.unlink()
    staging, vblanks = staging[1:] + ["0"], vblanks[1:] + [[]]
    path, lines, at, joined, found, since = OUTPUT / f"{name}.txt", [], 0, 0, None, []
    recorded = path.read_text(encoding="ascii").splitlines()
    for line in recorded:
        items = line.split()[1:]
        if line.startswith("F "):
            line = " ".join(["F", *items[:6], staging[found] if found is not None else "0"])
        elif line.startswith("I "):
            since.append(len(lines))
            line = " ".join(["I", *items[:FRAME_FIELDS]])
        elif line.startswith("N "):
            if found is not None and len(since) == len(vblanks[found]):
                for number, counted in zip(since, vblanks[found]):
                    lines[number] += f" {counted}"
            since = []
        elif line.startswith("A ") and items:
            handlers = [item.partition(":")[0] for item in items]
            # A frame that ran into the system ROM is in one of the two lists only.
            found = next((k for k in range(at, min(at + 40, len(native))) if [handler for handler, _ in native[k]] == handlers), None)
            if found is not None:
                at, joined = found + 1, joined + 1
                items = [re.sub(r"(/-?\d+,-?\d+)(/\d+)?(x?)$", lambda m: f"{m[1]}/{counted}{m[3]}", item) for item, (_, counted) in zip(items, native[found])]
            else:
                items = [re.sub(r"(/-?\d+,-?\d+)/\d+(x?)$", r"\1\2", item) for item in items]
            line = "A " + " ".join(items)
        lines.append(line)
    path.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    total = sum(1 for line in recorded if line.startswith("A ") and len(line) > 2)
    print(f"{name}: counted in {joined} of {total} frames", flush=True)


def actor(item):
    """Handler, cycles, whether it left the state, what it drew (sprites, columns) and what native play counted of the cycles;
    the last two are None in recordings without them."""
    handler, rest = item.split(":")
    cycles, *more = rest.rstrip("x").split("/")
    return (int(handler, 16), int(cycles), rest.endswith("x"), tuple(map(int, more[0].split(","))) if more else None,
            int(more[1]) if len(more) > 1 else None)


def frames(path):
    """The recorded logic frames. `interrupts` are the VBlanks from the one that began the frame to the last one in it: cycles, VRAM
    words, whether it showed a frame, palettes, and what native play counted. `counted`: that of the staging, or 0."""
    actors, body, start, vblanks, begun_by = [], None, None, [], None
    for line in path.open(encoding="ascii"):
        kind, *fields = line.split()
        if kind == "A":
            actors = [actor(item) for item in fields]
        elif kind == "F":
            body = [int(value) for value in fields]
        elif kind == "I":
            vblanks.append(tuple(int(value) for value in fields[1:]))
        elif kind == "N":
            at = int(fields[0])
            if start is not None and body is not None and begun_by is not None:
                yield Frame(start, actors, *body[1:7], [begun_by] + vblanks[:-1], int(fields[1]), int(fields[3], 16), at - start)
            start, body, begun_by, vblanks = at, None, vblanks[-1] if vblanks else None, []


def average(values):
    values.sort()
    cut = len(values) // 50
    values = values[cut:len(values) - cut]
    return round(sum(values) / len(values))


def per_sprite(samples):
    """Cycles per sprite drawn, for a state where that takes away a quarter of the average's error or more; otherwise 0."""
    samples = [(drawn[0], cycles) for cycles, drawn in samples if drawn]
    if len(samples) < 20:
        return 0
    sprites, cycles = (sum(sample[i] for sample in samples) / len(samples) for i in range(2))
    spread = sum((s - sprites) ** 2 for s, _ in samples)
    error = sum((c - cycles) ** 2 for _, c in samples)
    if not spread or not error:
        return 0
    slope = sum((s - sprites) * (c - cycles) for s, c in samples) / spread
    return round(slope) if slope > 0 and slope * slope * spread > error * (1 - 0.75 ** 2) else 0


# Games that `table` leaves out, so that `check` also says how the model does in play that the table has not seen.
KEPT_OUT = {"long_m1_s11", "long_m2_s11", "long_m3_s11", "long_m4_s11", "long_m5_s11", "long_m6_s11", "long_m6_hard", "two21_3",
            "m3_1232", "m6_1232", "m1_1250"}


def costs(paths):
    """Handler -> the average for frames that stay in the state and for those that leave it, the slope per sprite, and whether that
    is all of the cost: for a state that only recordings without `count` have."""
    seen = {True: collections.defaultdict(lambda: ([], [])), False: collections.defaultdict(lambda: ([], []))}
    for path in paths:
        for frame in frames(path):
            if frame.at >= 900:
                for handler, cycles, left, drawn, counted in frame.actors:
                    if 0x400 <= handler < 0x100000 and cycles > 0:
                        seen[counted is None][handler][left].append((cycles - (counted or 0), drawn))
    table = {}
    for whole in (True, False):         # what native play has followed takes the place of the rest
        for handler, (stay, leave) in seen[whole].items():
            slope = per_sprite(stay + leave)
            base = [average([cycles - slope * drawn[0] if slope else cycles for cycles, drawn in samples if drawn or not slope])
                    if any(drawn or not slope for _, drawn in samples) else None for samples in (stay, leave)]
            table[handler] = (base[0] if base[0] is not None else base[1], base[1] if base[1] is not None else base[0], slope, whole)
    return table


def write_table(paths):
    paths = [path for path in paths if path.stem not in KEPT_OUT]
    table = costs(paths)
    rows = [f"{{0x{handler:06X}U, {stay}, {leave}, {sprite}, {str(whole).lower()}}}," for handler, (stay, leave, sprite, whole) in sorted(table.items())]
    TABLE.write_text("\n".join("    " + " ".join(rows[i:i + 4]) for i in range(0, len(rows), 4)) + "\n", encoding="ascii",
                     newline="\n")
    print(f"{TABLE.relative_to(ROOT)}: {len(rows)} actor states from {len(paths)} recordings, {sum(row[2] != 0 for row in table.values())} "
          f"with a cost per sprite, {sum(row[3] for row in table.values())} from older recordings only")


def fit(paths):
    """Print what the counts leave of the interrupts and of the staging. Both should be constants."""
    parts = collections.defaultdict(collections.Counter)
    for path in paths:
        for f in frames(path):
            if f.at < 900:
                continue
            parts["root"][f.root] += 1
            if f.counted:
                parts["staging"][f.staging - f.counted] += 1
            for cycles, _, flip, _, *counted in f.interrupts:
                if counted:
                    parts["VBlank that shows a frame" if flip else "VBlank"][cycles - counted[0]] += 1
    for name, left in parts.items():
        total = sum(left.values())
        mean = sum(value * times for value, times in left.items()) / total
        near = sum(times for value, times in left.items() if abs(value - mean) <= 200)
        print(f"{name}: {total}, mean {mean:.0f}, {100 * near / total:.1f} % within 200 of it, most often "
              + ", ".join(f"{value} ({100 * times / total:.1f} %)" for value, times in left.most_common(5)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("record")
    one.add_argument("name")
    one.add_argument("--script", type=Path)
    one.add_argument("--play", type=Path)
    one.add_argument("--events", default="1200:coin1:6")
    one.add_argument("--pokes", default="", help="<frame>:<address>=<bytes>,... work RAM writes, hexadecimal")
    one.add_argument("--stop", type=int, default=14000)
    one.add_argument("--mame", type=Path, default=DEFAULT_MAME)
    one.add_argument("--rompath", type=Path, default=DEFAULT_ROMS)
    again = commands.add_parser("count")
    again.add_argument("names", nargs="*")
    for name in ("table", "fit", "check"):
        commands.add_parser(name)
    args = parser.parse_args()
    if args.command == "record":
        return record(args)
    if args.command == "count":
        with ThreadPoolExecutor(9) as pool:
            list(pool.map(count, args.names or sorted(path.stem for path in PLAYS.glob("*.txt"))))
        return None
    paths = sorted(OUTPUT.glob("*.txt"))
    if not paths:
        raise SystemExit("no recordings under build/frame_cost")
    if args.command == "check":
        return subprocess.run([str(ROOT / "build/Release/display_probe.exe"), "pacing", *map(str, paths)], check=True)
    (write_table if args.command == "table" else fit)(paths)


if __name__ == "__main__":
    main()
