#!/usr/bin/env python3
"""Compare long native play with silent MAME, a whole mission or more at a time, without ever setting native play back.

    python tools/check_full_play.py                         all six missions, each from power-on into the next one, the
                                                            attract loop, coins that interrupt it, and a coin and a
                                                            Start in an awkward moment of play (--coins: only these)
    python tools/check_full_play.py --missions 3 --seed 7   one mission, played differently; --players 2 for two players
    python tools/check_full_play.py --missions 1 --settings difficulty=8,lives=5
                                                            with the arcade operator's settings changed
                                                            (names and values: include/mslug2/runtime/operator_settings.h)
    python tools/check_full_play.py --report FILE           what you played: F6 in MSlug2 writes build/native_capture_report.txt
    python tools/check_full_play.py SCRIPT...               scripts of your own

A script gives the buttons and work RAM writes of every logic frame, counted from power-on or from a start state that both
sides load ("NAME.state" next to "NAME.txt"). tools/play_scripts.cpp makes them, tools/reference_full_play.lua describes them.
MAME plays the script once, and its work RAM and VRAM are recorded at every wait of the frame root. Native play then follows
and must agree in every frame.

  * Each byte must equal the native one right after the frame or right before the next one: the original's wait may lie before
    or after a VBlank.
  * How long the original was busy with each frame is taken from the recording. The game's logic sees it in one place only,
    the boss tune's delay (P1 0x00170E). How well the pacing model predicts it is printed and does not fail the check. A frame
    of three periods has its palettes copied in the second, which leaves the next one more time. So there are scenes in which frames
    of two and three take turns; after one slip the model takes them in the opposite order, and nearly none has the right length.
  * Left out: the bytes that tools/check_power_on.py leaves out, and registers that a put-off map upload saves but never reads.

Recordings are made under build/full_play/ (about 10 MB per 1,000 frames), and deleted when everything matches, unless --keep
is given. They must not be committed.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import shutil
import subprocess
import sys

from audit_recomp import ROOT
from check_power_on import LEFT_OUT, SHIMMER
from mission1_capture import DEFAULT_MAME, DEFAULT_ROMS, check_roms
from reference_environment import clean_reference_environment

OUTPUT = ROOT / "build/full_play"
# Seed and logic frames of a machine player that gets from power-on through the mission into the next one, or to the ending.
MISSIONS = {1: (1, 16000), 2: (2, 16000), 3: (1, 16000), 4: (1, 16000), 5: (1, 16000), 6: (3, 22000)}
# Logic frames of the attract sequence with a coin: odd and even ones, the last ones of a picture and the first of the next. The
# coin of frame 1 is left out. It starts the phase described in docs/runtime-plan.md, "Joined-on frames", with one known
# difference in one frame: 0x10920A..0x10920B, which nothing reads before they are written again.
COINS = (2, 34, 35, 36, 61, 90, 91)
# Mission 5, seed 9: the wait after frame 650 begins just after the VBlank that shows the frame. A coin or 2P Start pressed there
# counts one VBlank later, after the next frame has begun; the follower must not hand it to the interrupt before.
LATE_MISSION, LATE_SEED, LATE_FRAME, LATE_PRESSES = 5, 9, 650, {"coin": "10", "start": "4"}
LOAD_AT = 2030      # with a state: MAME plays the Mission 1 opening by then (check_system_return.py)
TO_THE_OPENING = "1200:0:10,1206:0:0,1300:0:1,1304:0:0,1308:8:0,1312:0:0,1330:10:0,1334:0:0,1600:10:0,1606:0:0"


def run_scripts_tool(probe, *arguments):
    tool = probe.with_name("play_scripts" + probe.suffix)
    result = subprocess.run([str(tool), *map(str, arguments)], capture_output=True, text=True)
    if result.returncode:
        raise SystemExit(f"FAIL: {' '.join(map(str, arguments))}: {result.stdout[-500:]} {result.stderr[-500:]}")
    return result.stdout


def named(name, settings):
    """A recording with other settings has a name of its own."""
    return "_".join([name, *re.split("[=,]", settings)]) if settings else name


def mission_script(probe, mission, seed, frames, players, settings=""):
    script = OUTPUT / (named(f"mission_{mission}_seed_{seed}{'_two_players' if players == 2 else ''}", settings) + ".txt")
    text = run_scripts_tool(probe, "mission", ROOT / "ROM/extracted", mission, players, frames, seed, script, *[settings] * bool(settings))
    places = [line.split() for line in text.splitlines() if line.startswith("AREA")]
    return script, "played " + ", ".join(f"{place} from frame {frame}" for _, frame, place in places)


def coin_script(frame):
    script = OUTPUT / f"coin_in_frame_{frame}.txt"
    script.write_text(f"1.0:0:0,1.{frame}:0:10,1.{frame + 2}:0:0,2.0:0:0,2.40:0:0")
    return script


def attract_script():
    script = OUTPUT / "attract_loop.txt"
    script.write_text("1.0:0:0,2.0:0:0,2.60:0:0")
    return script


def late_scripts(probe):
    """The beginning of that mission, with one of the presses in that wait."""
    play, _ = mission_script(probe, LATE_MISSION, LATE_SEED, 1200, 1, "")
    entries = [item for item in play.read_text().strip().split(",") if item]
    place = [int(part) for part in f"2.{LATE_FRAME}".split(".")]
    kept = [item for item in entries if [int(part) for part in item.split(":")[0].split(".")] <= [2, LATE_FRAME + 70]]
    at = next(i for i, item in enumerate(kept) if [int(part) for part in item.split(":")[0].split(".")] == place)
    scripts = []
    for name, start in LATE_PRESSES.items():
        script = OUTPUT / f"late_{name}.txt"
        pad = kept[at].split(":")[1]
        script.write_text(",".join([*kept[:at], f"2.{LATE_FRAME}:{pad}:{start}:0", *kept[at + 1:], f"2.{LATE_FRAME + 71}:0:0:0"]))
        scripts.append(script)
    return scripts


def last_place(script):
    entry, frame = max(tuple(int(part) for part in item.split(":")[0].split(".")) for item in script.split(",") if item.strip())
    return f"{entry}.{frame}"


def set_up(nvram, block):
    """Put the operator's settings into the backup RAM of a machine that has been used before, where the system ROM's own menu
    leaves them: 16 bytes for the first slot at 0xD00220. The system ROM hands them to the cartridge."""
    paths = list(nvram.rglob("saveram"))
    if len(paths) != 1:
        raise SystemExit(f"FAIL: MAME wrote no backup RAM in {nvram}")
    data = bytearray(paths[0].read_bytes())
    for i, byte in enumerate(block):
        data[0x220 + (i ^ 1)] = byte        # MAME stores words with the low byte first
    paths[0].write_bytes(data)


def record(script, state, mame, rompath, edges=False, block=b"", settings=""):
    """Play the script in MAME; returns the folder with the recording."""
    out = OUTPUT / (script.stem if script.stem.endswith(named("", settings)) else named(script.stem, settings))
    if (out / "play.bin").exists() and "FULL_PLAY_DONE" in (out / "mame.log").read_text(encoding="utf-8", errors="replace"):
        return out
    if out.exists():
        shutil.rmtree(out)
    folders = {"cfg_directory": "cfg", "nvram_directory": "nvram", "state_directory": "states", "homepath": "home",
               "snapshot_directory": "snapshots"}
    for name in folders.values():
        (out / name).mkdir(parents=True)
    shutil.copy(script, out / "script.txt")
    text = script.read_text().strip().rstrip(",")
    base = [str(mame), "mslug2", "-noreadconfig", "-rompath", str(rompath), "-noautosave", "-sound", "none", "-video", "none",
            "-nothrottle", "-skip_gameinfo"]
    for option, name in folders.items():
        base += ["-" + option, str(out / name)]
    quiet = {"cwd": out, "env": clean_reference_environment(), "stdin": subprocess.DEVNULL}
    # A machine that has been used before: the very first start sets up the backup RAM and restarts.
    subprocess.run(base + ["-seconds_to_run", "16"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True, timeout=300, **quiet)
    if block:
        set_up(out / "nvram", block)
    env = quiet["env"]
    env.update(MSLUG_PLAY_SCRIPT=(out / "script.txt").as_posix(), MSLUG_PLAY_OUT=(out / "play.bin").as_posix(),
               MSLUG_PLAY_STOP=last_place(text))
    if edges:
        env["MSLUG_PLAY_EDGES"] = (out / "edges.txt").as_posix()
    if state:
        env.update(MSLUG_PLAY_LOAD=state.resolve().as_posix(), MSLUG_PLAY_LOAD_AT=str(LOAD_AT), MSLUG_PLAY_LEAD=TO_THE_OPENING)
    with (out / "mame.log").open("w", encoding="utf-8") as log:
        subprocess.run(base + ["-nonvram_save", "-autoboot_delay", "0", "-autoboot_script", str(ROOT / "tools/reference_full_play.lua"),
                               "-seconds_to_run", str(4000)], stdout=log, stderr=subprocess.STDOUT, check=True, timeout=3000, **quiet)
    log = (out / "mame.log").read_text(encoding="utf-8", errors="replace")
    if "FULL_PLAY_DONE" not in log or "FULL_PLAY_ERROR" in log:
        raise SystemExit(f"FAIL: {script.name}: the recording did not finish; see {out / 'mame.log'}")
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("scripts", nargs="*", type=Path)
    parser.add_argument("--missions", type=int, nargs="+", choices=range(1, 7), metavar="1-6")
    parser.add_argument("--coins", action="store_true")
    parser.add_argument("--seed", type=int, help="another way through the missions")
    parser.add_argument("--frames", type=int, help="logic frames per mission")
    parser.add_argument("--players", type=int, choices=(1, 2), default=1)
    parser.add_argument("--settings", default="", help="what the arcade operator has set, as difficulty=8,lives=5")
    parser.add_argument("--report", type=Path, help="a *_report.txt of MSlug2")
    parser.add_argument("--probe", type=Path, default=ROOT / "build/Release/display_probe.exe")
    parser.add_argument("--jobs", type=int, default=6)
    parser.add_argument("--keep", action="store_true", help="keep the recordings")
    parser.add_argument("--edges", action="store_true",
                        help="note which branches the original took in games that are exact, for check_branches.py (build/branches/plays)")
    parser.add_argument("--mame", type=Path, default=DEFAULT_MAME)
    parser.add_argument("--rompath", type=Path, default=DEFAULT_ROMS)
    args = parser.parse_args()
    check_roms(args.rompath)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    ignored = OUTPUT / "ignored.txt"
    ignored.write_text("".join(f"ram {at:x}\n" for at in sorted(LEFT_OUT)) + "".join(f"shimmer {at:x}\n" for at in sorted(SHIMMER)))

    probe = args.probe.resolve()
    scripts = [script.resolve() for script in args.scripts]
    block = b""
    if args.settings:
        if args.report:
            parser.error("a report has its own settings")
        printed = subprocess.run([str(probe), "settings", str(ROOT / "ROM/extracted"), args.settings], capture_output=True, text=True)
        if printed.returncode:
            raise SystemExit(f"FAIL: {printed.stderr.strip()}")
        block = bytes.fromhex(printed.stdout)
    if args.report:
        name = args.report.stem.removesuffix("_report")
        print(run_scripts_tool(probe, "session", ROOT / "ROM/extracted", args.report.resolve(), OUTPUT / name).strip(), flush=True)
        scripts.append(OUTPUT / f"{name}.txt")
    everything = not (scripts or args.missions or args.coins)
    if args.coins or everything:
        scripts += [attract_script()] + [coin_script(frame) for frame in COINS] + late_scripts(probe)
    if args.missions or everything:
        def generate(mission):
            seed, frames = MISSIONS[mission]
            return mission_script(probe, mission, args.seed or seed, args.frames or frames, args.players, args.settings)
        with ThreadPoolExecutor(args.jobs) as pool:
            for script, places in pool.map(generate, args.missions or MISSIONS):
                print(f"{script.stem}: {places}", flush=True)
                scripts.append(script)

    def check(script):
        state = script.with_suffix(".state")
        state = state if state.exists() else None
        out = record(script, state, args.mame, args.rompath, args.edges, block, args.settings)
        follow = [str(probe), "--original-pacing", "follow", str(ROOT / "ROM/extracted"), str(state or "machine"),
                  str(out / "play.bin"), str(out / "script.txt"), str(ignored)] + ["settings:" + args.settings] * bool(args.settings)
        with ThreadPoolExecutor(2) as pair:
            exact, model = pair.map(lambda more: subprocess.run(follow + more, capture_output=True, text=True), ([], ["model"]))
        lengths = re.search(r"SAME_LENGTH (\d+) OF (\d+) PERIODS (\d+) (\d+)", model.stdout)
        return script, out, exact.stdout + exact.stderr, tuple(map(int, lengths.groups())) if lengths else (0, 0, 1, 1)

    failed = []
    with ThreadPoolExecutor(args.jobs) as pool:
        for script, out, text, lengths in pool.map(check, scripts):
            (out / "follow.log").write_text(text)
            summary = next((line for line in text.splitlines() if line.startswith("FOLLOWED")), "no result")
            match = re.match(r"FOLLOWED (\d+) EXACT (\d+) SAME_LENGTH (\d+) OF (\d+) .* END$", summary)
            good = bool(match) and match[1] == match[2] and match[1] != "0" and "NATIVE_SKIPPED" not in text
            same, frames, periods, modelled = lengths
            print(f"{script.stem}: " + (f"{match[2]}/{match[1]} logic frames exact; the pacing model gives {same / max(1, frames):.1%} of "
                                        f"{'them' if frames + 100 > int(match[1]) else f'{frames} that stay the same'} the right length, "
                                        f"{modelled / max(1, periods) - 1:+.2%} in all" if match else summary), flush=True)
            if not good:
                failed.append(script.stem)
                print("\n".join("  " + line[:400] for line in text.splitlines()[:6] if not line.startswith("FOLLOWED")), flush=True)
                continue
            if args.edges:
                kept = ROOT / "build/branches/plays"
                kept.mkdir(parents=True, exist_ok=True)
                shutil.copy(out / "edges.txt", kept / f"{script.stem}.txt")
            if not args.keep:
                shutil.rmtree(out)
    if failed:
        raise SystemExit("FAIL: " + ", ".join(failed))
    print("PASS")


if __name__ == "__main__":
    sys.exit(main())
