#!/usr/bin/env python3
"""Check the game over a network (include/mslug2/runtime/online_game.h) on real play of all six missions.

    python tools/check_online_game.py                   all missions and the two programs side by side, about a minute
    python tools/check_online_game.py --missions 3 --frames 6000 --seed 7

  * A machine player plays each mission for two on one machine. Then two machines play the same over a simulated network with
    delay, jitter, loss and a clock that runs differently, and the second one shows it with the smooth display. Work RAM must
    be the same once per second, and at the end pictures, sound and work RAM of two more seconds.
  * Two real MSlug2 processes find each other over UDP on this computer only, and play random presses: once at the original's
    speed, and once with two mods and as fast as they can. Their last common checksums must be the same.

tools/online_tests.cpp has the rest: leaving, refusing, nonsense from the network. No MAME, no sound device, no window.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from audit_recomp import ROOT

OUTPUT = ROOT / "build/online"
# One way in ms, jitter in ms, share of lost packets, how much faster the second clock runs.
NETWORKS = {1: (0.5, 0.5, 0, 0), 2: (15, 5, 0.01, 0.0001), 3: (30, 30, 0.05, -0.0002), 4: (45, 25, 0.03, 0.0002), 5: (75, 20, 0.02, 0), 6: (110, 40, 0.05, 0.0001)}


def play(tool, mission, frames, seed):
    script = OUTPUT / f"mission_{mission}_seed_{seed}.txt"
    network = [str(value) for value in NETWORKS[mission]]
    result = subprocess.run([str(tool), "online", str(ROOT / "ROM/extracted"), str(mission), "2", str(frames), str(seed), str(script), *network],
                            capture_output=True, text=True)
    lines = [line for line in result.stdout.splitlines() if line.startswith(("ONLINE", "THEN", "COST", "STOP")) or "differs" in line]
    good = result.returncode == 0 and sum(line.startswith("THEN") for line in lines) == 2
    return good, f"mission {mission}, {network[0]} ms: {'ok' if good else 'FAIL'}\n    " + "\n    ".join(lines + result.stderr.splitlines()[-3:])


def two_programs(game, port, periods, seed, more=(), guest=()):
    """The host plays longer than the other one, which says goodbye."""
    environment = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    common = [str(game), "--roms", str(ROOT / "ROM/extracted"), "--no-save", "--no-mods", *more]
    sides = [["--host", f"127.0.0.1:{port}", "--periods", str(periods + 60), "--random-pads", str(seed), "--lives", "9"],
             ["--join", f"127.0.0.1:{port}", "--periods", str(periods), "--random-pads", str(seed + 1), "--smooth", "--rate", "120", *guest]]
    running = [subprocess.Popen(common + side, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=environment, cwd=OUTPUT) for side in sides]
    texts = []
    limit = periods / 59 + 240      # seconds; the two wait for each other, which takes several times as long on a busy computer
    for process in running:
        try:
            texts.append(process.communicate(timeout=limit)[0])
        except subprocess.TimeoutExpired:
            process.kill()
            texts.append(process.communicate()[0] + f"\n(it did not end in {limit:.0f} seconds)")
    found = [re.search(r"Online: player (\d).*, checked: (.*)", text) for text in texts]
    good = all(found) and [match[1] for match in found] == ["1", "2"] and all("DIFFERENT" not in text for text in texts)
    sums = [dict(re.findall(r"(\d+)=([0-9a-f]+)", match[2])) for match in found] if good else [{}, {}]
    common_periods = sorted(set(sums[0]) & set(sums[1]), key=int)
    good = good and len(common_periods) >= 3 and all(sums[0][period] == sums[1][period] for period in common_periods)
    name = f"two programs on port {port}{' ' + ' '.join(more) if more else ''}{', the guest with ' + ' '.join(guest) if guest else ''}"
    return good, f"{name}: {'ok' if good else 'FAIL'}, the same before periods {', '.join(common_periods) if good else '-'}\n    " + \
        "\n    ".join(line for text in texts for line in text.splitlines())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--missions", nargs="*", type=int, default=[1, 2, 3, 4, 5, 6])
    parser.add_argument("--frames", type=int, default=2400, help="logic frames per mission, 30 per second")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--port", type=int, default=7950, help="the first of four UDP ports for the two programs, on 127.0.0.1")
    parser.add_argument("--tool", type=Path, default=ROOT / "build/Release/play_scripts.exe")
    parser.add_argument("--game", type=Path, help="default: the current launch copy")
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    game = args.game or Path(json.loads((ROOT / "build/launch/Release/current.json").read_text())["executable"])
    OUTPUT.mkdir(parents=True, exist_ok=True)
    good = True
    with ThreadPoolExecutor(args.jobs) as pool:
        work = [pool.submit(two_programs, game, args.port, 2400, args.seed),
                pool.submit(two_programs, game, args.port + 2, 5000, args.seed + 10, ("--unpaced", "--mods", "double-jump,endless-ammo"), ("--direct-picture",))]
        work += [pool.submit(play, args.tool, mission, args.frames, args.seed) for mission in args.missions]
        for ok, text in (job.result() for job in work):
            print(text, flush=True)
            good = good and ok
    print("PASS" if good else "FAIL")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
