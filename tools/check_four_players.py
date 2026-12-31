#!/usr/bin/env python3
"""Check the mod with players 3 and 4 (include/mslug2/runtime/second_pair.h) on real play of all six missions.

    python tools/check_four_players.py                          everything, about a minute
    python tools/check_four_players.py --missions 3 --frames 20000 --seed 7

  * Four machine players go through all areas of each mission, once with the debug menu's invincibility and once without it: nothing
    may stop, players 3 and 4 must play most of the time, and the object pool must not run low. In Mission 4 they also have to get
    into the vehicles.
  * The same beside a second session with the smooth and the wide display, and beside one that begins every second as a copy of the
    first, with two rule mods: work RAM, picture and sound must be the same, and the picture that was worked out ahead the one that came.
  * What seldom happens by itself is acted out: the first pair leaves and comes back, everybody leaves and a new game begins, the time
    runs out, somebody joins on HOW TO PLAY and at the choice of a soldier.
  * The real MSlug2 plays random presses of four players and records them: tools/display_probe.cpp must end with the same picture.

The original has no four players, so there is nothing to compare with in MAME. That the mod changes nothing while it is off is what all
other checks show: they play without it. No sound device, no window.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

from audit_recomp import ROOT

OUTPUT = ROOT / "build/four_players"
ROMS = ROOT / "ROM/extracted"
# Fewer free places than this in the object pool, and the game would leave out things that belong there.
FREE = 10
# Who plays (1, 2, 4 and 8 for players 1 to 4) at which frame.
CASES = {
    "the first two leave and come back": (1, 2, "600:join3,1000:kill1,1000:kill2,1900:back1,2100:join4,2300:back2", {900: 7, 1800: 4, 2050: 5, 2250: 13, 2500: 15}),
    "all leave, a new game": (1, 2, "600:join3,640:join4,1000:kill1,1000:kill2,1000:kill3,1000:kill4,2600:back1,2600:back2,3300:back3,3340:back4", {900: 15, 1500: 0, 3200: 3, 3500: 15}),
    "the time runs out": (1, 1, "600:join3,640:join4,1200:timeup", {900: 13, 1400: 0, 1600: 13}),
    "joining before play begins": (1, 2, "250:join3,480:join4", {300: 3, 400: 7, 900: 15}),
    "one of each pair": (3, 1, "600:join4,1200:kill1,2000:back1", {900: 9, 1900: 8, 2300: 9}),
}


def run(tool, name, mission, players, frames, seed, ways):
    script = OUTPUT / f"{name.replace(' ', '_')}.txt"
    result = subprocess.run([str(tool), "four", str(ROMS), str(mission), str(players), str(frames), str(seed), str(script), ways], capture_output=True, text=True)
    text = result.stdout
    (OUTPUT / f"{name.replace(' ', '_')}.log").write_text(text + result.stderr)
    return result.returncode == 0 and "STOP" not in text, text + result.stderr


def play(tool, mission, frames, seed, ways):
    name = f"mission {mission} {re.sub('[^a-z]+', ' ', ways.split('mods=')[0]).strip() or 'vehicles'}"
    good, text = run(tool, name, mission, 2, frames, seed, ways)
    found = re.search(r"FOUR played (\d+) (\d+) joined (\d+) (\d+) died (\d+) (\d+) rode (\d+) (\d+) free (\d+)", text)
    if not found:
        return False, f"{name}: FAIL\n{text}"
    played, free = [int(found[1]), int(found[2])], int(found[9])
    areas = len(re.findall(r"^STAGE", text, re.M)) - 1
    good = good and min(played) > (frames - 600) * 0.7 and free >= FREE and (ways != "" or int(found[7]) + int(found[8]) > 100)
    lines = [line for line in text.splitlines() if line.startswith(("SMOOTH", "COMPARED", "STOP", "WIDE")) or "differs" in line]
    return good, f"{name}: {'ok' if good else 'FAIL'}, {areas} areas, " + found[0][5:] + "".join(f"\n    {line[:200]}" for line in lines)


def case(tool, name):
    mission, players, events, wanted = CASES[name]
    good, text = run(tool, name, mission, players, max(wanted) + 60, 1, events)
    changes = [(int(frame), int(who)) for frame, who in re.findall(r"^PLAY (\d+) (\d+)", text, re.M)]
    seen = {frame: ([0] + [who for at, who in changes if at <= frame])[-1] for frame in wanted}
    good = good and seen == wanted
    return good, f"{name}: {'ok' if good else 'FAIL'}" + ("" if good else f", {seen} instead of {wanted}\n{text}")


def recording(game, probe, periods, seed):
    """The player's program and the tool that replays what it has recorded."""
    environment = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    files = {name: OUTPUT / f"recording_{seed}.{name}" for name in ("inputs", "bmp", "rgb", "ram", "vram")}
    for file in files.values():
        file.unlink(missing_ok=True)
    played = subprocess.run([str(game), "--roms", str(ROMS), "--no-save", "--no-mods", "--four-players", "--start", "machine", "--unpaced", "--silent", "--random-pads", str(seed),
                             "--periods", str(periods), "--record", str(files["inputs"]), "--screenshot", str(files["bmp"])], capture_output=True, text=True, env=environment, cwd=OUTPUT)
    if played.returncode or not files["inputs"].exists() or not files["bmp"].exists():
        return False, f"recording: FAIL\n{played.stdout}{played.stderr}"
    replayed = subprocess.run([str(probe), "play", str(ROMS), "machine", str(periods), "0:slowdown=1," + files["inputs"].read_text().strip(), str(files["rgb"]), str(files["ram"]), str(files["vram"])],
                              capture_output=True, text=True)
    if replayed.returncode or " STOP " in replayed.stdout:
        return False, f"recording: FAIL\n{replayed.stdout}{replayed.stderr}"
    good = pixels(files["bmp"]) == files["rgb"].read_bytes()
    return good, f"recording with seed {seed}: {'ok' if good else 'FAIL, another picture'} after {periods} periods"


def pixels(path):
    """A BMP of the game's size as RGB, line by line from the top."""
    data = path.read_bytes()
    start, width, height, bits = int.from_bytes(data[10:14], "little"), int.from_bytes(data[18:22], "little"), int.from_bytes(data[22:26], "little", signed=True), int.from_bytes(data[28:30], "little")
    size, stride = bits // 8, (width * bits // 8 + 3) & ~3
    out = bytearray()
    for y in range(abs(height)):
        line = data[start + (abs(height) - 1 - y if height > 0 else y) * stride:][:width * size]
        for x in range(0, width * size, size):
            out += line[x + 2:x + 3] + line[x + 1:x + 2] + line[x:x + 1]
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--missions", nargs="+", type=int, default=[1, 2, 3, 4, 5, 6])
    parser.add_argument("--frames", type=int, default=2200, help="logic frames per mission, 30 per second")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--tools", type=Path, default=ROOT / "build/Release")
    parser.add_argument("--jobs", type=int, default=10)
    args = parser.parse_args()
    if args.frames < 1000:
        parser.error("players 3 and 4 join after 660 and 700 frames: at least 1000 are needed to see them play")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    suffix = ".exe" if os.name == "nt" else ""
    tool, probe, game = (args.tools / (name + suffix) for name in ("play_scripts", "display_probe", "MSlug2"))
    ways = {1: "copies,tour=350", 2: "smooth,tour=250", 3: "wide,tour=250", 4: "copies,tour=350", 5: "smooth,tour=250", 6: "wide,tour=250"}
    # The slow ones first.
    work = [lambda m=m: play(tool, m, min(args.frames, 1100), args.seed, ways[m]) for m in (3, 6, 2, 5) if m in args.missions]
    work += [lambda m=m, w=w: play(tool, m, args.frames, args.seed + m, w) for m in args.missions for w in ("tour=380", "mortal,tour=380")]
    work += [lambda m=m: play(tool, m, max(args.frames // 2, 1100), args.seed, f"{ways[m]},mods={ROOT / 'mods'}:endless-ammo+double-jump") for m in (1, 4) if m in args.missions]
    if 4 in args.missions:
        work.insert(0, lambda: play(tool, 4, 4300, 11, ""))
    if len(args.missions) == 6:
        work += [lambda name=name: case(tool, name) for name in CASES]
        if game.exists():
            work.append(lambda: recording(game, probe, 7000, args.seed + 2))
    good = True
    with ThreadPoolExecutor(args.jobs) as pool:
        for ok, text in pool.map(lambda job: job(), work):
            print(text, flush=True)
            good = good and ok
    print("PASS" if good else "FAIL")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
