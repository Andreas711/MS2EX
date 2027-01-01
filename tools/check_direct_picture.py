#!/usr/bin/env python3
"""Check the picture that is drawn without the original's video chip (docs/new-engine.md) on real play of all six missions.

    python tools/check_direct_picture.py                    about two minutes
    python tools/check_direct_picture.py --frames 9000 --missions 1 --seed 9

A machine player leads through each mission. The same buttons go to several games at once, one of them drawn directly and the others
by the model of the video chip, whose pictures are compared with MAME elsewhere (check_display_renderer.py). In every display period

  * work RAM and sound must be the same: how the picture is drawn never touches the game;
  * with as much room as the original has, and without the chip's limit of 96 strips on a line, both pictures must be the same;
  * as it is shown the direct picture must be the chip's, unless the chip had to leave something out, or showed leftovers of another
    figure below one that is drawn smaller. How often that was so is in the report;
  * a game that changes from one to the other at random, and goes back in time, must always show one of the two;
  * the smooth and the wide display must show the same with both, moved parts and all.

Two missions are played by four players as well. No MAME, no sound device, no window.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import sys

from audit_recomp import ROOT

OUTPUT = ROOT / "build/direct_picture"
MUST_BE_ZERO = ("work RAM", "sound", "original's room", "unexplained", "while changing")


def play(tool, kind, mission, frames, seed, four):
    name = f"{'four_' if four else ''}{kind}_{mission}_seed_{seed}"
    script = OUTPUT / f"{name}.txt"
    start = [str(tool), "four" if four else kind, str(ROOT / "ROM/extracted"), str(mission), "2" if four else "1", str(frames), str(seed), str(script)]
    result = subprocess.run(start + ([kind] if four else ["", str(OUTPUT / name)]), capture_output=True, text=True)
    text = result.stdout
    counts = {what: re.search(re.escape(what) + r" (\d+)", text) for what in MUST_BE_ZERO}
    pictures = re.search(r"directly (\d+)", text)
    moved = re.search(r"DISPLAYS pictures (\d+) different (\d+)", text)
    good = result.returncode == 0 and all(count and count[1] == "0" for count in counts.values()) and pictures and int(pictures[1]) > 0
    good = good and moved and moved[2] == "0" and (kind == "direct" or int(moved[1]) > 0)
    lines = [line for line in text.splitlines() if line.startswith(("DIRECT", "MORE", "DISPLAYS", "COST", "STOP")) or "period" in line and not line.startswith("DIRECT")]
    about = f"mission {mission}, {'four players, ' if four else ''}{'with the smooth and the wide display' if kind == 'displays' else 'the exact picture'}"
    return bool(good), f"{about}: {'ok' if good else 'FAIL'}\n    " + "\n    ".join(lines + result.stderr.splitlines()[-3:])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--missions", nargs="+", type=int, default=[1, 2, 3, 4, 5, 6])
    parser.add_argument("--frames", type=int, default=2000, help="logic frames per mission, 30 per second; a third of them with the other displays")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--tool", type=Path, default=ROOT / "build/Release/play_scripts.exe")
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    OUTPUT.mkdir(parents=True, exist_ok=True)
    third = max(args.frames // 3, 1)
    runs = [("displays", mission, third, args.seed, False) for mission in args.missions]
    runs += [("direct", mission, args.frames, args.seed, False) for mission in args.missions]
    runs += [("direct", mission, max(args.frames // 2, 1), args.seed, True) for mission in args.missions if mission in (2, 6)]
    runs += [("direct", mission, third, args.seed + 7, False) for mission in args.missions]     # other moments for changing over
    good = True
    with ThreadPoolExecutor(args.jobs) as pool:
        for ok, text in pool.map(lambda run: play(args.tool, *run), runs):
            print(text, flush=True)
            good = good and ok
    print("PASS" if good else "FAIL")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
