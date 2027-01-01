#!/usr/bin/env python3
"""Check the new renderer and the new sound (docs/new-engine.md) on real play of all six missions.

    python tools/check_engine.py                    about a minute
    python tools/check_engine.py --periods 6000 --missions 2 --seed 9
    python tools/check_engine.py --sound-only       without a graphics card

A machine player plays each mission twice at once: with the new part and without it. In every display period

  * work RAM, the exact picture and the original's sound must be the same: neither part ever touches the game;
  * the picture that the graphics card puts together must be the one that the usual renderer draws, pixel for pixel: at sizes from
    1 to 8, exact, smooth, wide and both, also without the original's video chip, with Direct3D 12 and with Vulkan;
  * the new sound, as it is when nothing else is chosen, must be the original's, within 2 of 32768 but for peaks, and as strong above
    9.5 kHz, also after going back in time as the online game does.

No MAME, no sound device, no window. Without a graphics card the pictures are skipped, and the report says so.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import sys

from audit_recomp import ROOT

ROMS = str(ROOT / "ROM/extracted")
WINDOWS = sys.platform == "win32"


def run(name, *arguments):
    tool = ROOT / "build/Release" / (name + ".exe" if WINDOWS else name)
    result = subprocess.run([str(tool), ROMS, *map(str, arguments)], capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr).strip()


def values(text):
    return {key: float(value) for key, value in re.findall(r"(\w+) (-?\d+(?:\.\d+)?(?:e-?\d+)?)", text)}


def picture(mission, display, driver, periods, seed):
    code, text = run("card_probe", mission, periods, seed, display, *([driver] if driver else []))
    seen = values(text)
    good = code == 0 and seen.get("pictures") == periods and all(seen.get(key) == 0 for key in ("wrong", "ram", "sound", "exact"))
    return "skipped" if code == 3 else "ok" if good else "FAIL", f"mission {mission} picture {display:11} {text}"


def sound(mission, periods, seed):
    code, text = run("mixer_probe", mission, periods, seed)
    seen = values(text)
    good = code == 0 and seen.get("ram") == 0 and seen.get("sound") == 0 and seen.get("farthest", 99) <= 2 and abs(seen["high_after"] - seen["high_before"]) < 0.1
    return "ok" if good else "FAIL", f"mission {mission} sound               {text}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--missions", nargs="+", type=int, default=[1, 2, 3, 4, 5, 6])
    parser.add_argument("--periods", type=int, default=1200, help="display periods per run, 59 per second")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--sound-only", action="store_true")
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    drivers = ["direct3d12", "vulkan"] if WINDOWS else ["vulkan"]
    with ThreadPoolExecutor(args.jobs) as pool:
        work = [pool.submit(sound, mission, 2 * args.periods, args.seed) for mission in args.missions]
        if not args.sound_only:
            work += [pool.submit(picture, mission, display, drivers[(mission + number) % len(drivers)], args.periods, args.seed + number)
                     for mission in args.missions for number, display in enumerate(("plain", "wide", "smooth", "both", "direct-both"))]
        results = [one.result() for one in work]
    for state, text in results:
        print(f"{state:7} {text}")
    count = {state: sum(1 for one, _ in results if one == state) for state in ("ok", "skipped", "FAIL")}
    print(f"{count['ok']} ok, {count['skipped']} skipped, {count['FAIL']} failed")
    return 1 if count["FAIL"] else 0


if __name__ == "__main__":
    sys.exit(main())
