#!/usr/bin/env python3
"""Check the game on Android: the same play as on this computer has to give the same results.

    python tools/check_android.py --serial emulator-5554
    python tools/check_android.py --serial SERIAL --abi arm64-v8a       a phone, with USB debugging switched on

Copies the programs of build/android/<abi> and the extracted ROM set to /data/local/tmp of that one device, runs the unit tests there, then

  * the machine player of tools/play_scripts.cpp through all six missions with the smooth and the wide picture: it looks at work RAM
    to find its way, so that its buttons are the same only if the game is; what it reports about the pictures has to agree as well;
  * a game of two over a simulated bad network, with its checksums;
  * one long play from the title with fixed buttons: every sample of the sound, the last picture, work RAM and VRAM.

This computer's own results are the ones compared with MAME by the other checks. Everything is removed from the device at the end. No
sound device, no window. Build before: python tools/dev.py build, and all targets of build/android/<abi> (tools/make_apk.py sets that up).
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

from audit_recomp import ROOT

SDK = Path(os.environ.get("ANDROID_HOME", ROOT / "build/android-sdk"))
OUTPUT = ROOT / "build/android/check"
THERE = "/data/local/tmp/ms2ex"
TESTS = ("recomp_tests", "stage_tests", "display_tests", "sound_tests", "mod_tests", "smooth_tests", "direct_tests", "touch_tests", "options_tests", "archive_tests", "online_tests")
TOOLS = ("play_scripts", "display_probe", "sound_probe")
BUTTONS = "90:0:1,94:0:0,120:10,124:0,900:18,960:10,964:18,1100:28,1140:8,1300:48,1320:8,1500:19,1560:11,1800:28,1840:8,2100:0:10,2110:0:1,2120:8"


class Device:
    def __init__(self, serial):
        self.adb = [str(SDK / ("platform-tools/adb.exe" if os.name == "nt" else "platform-tools/adb")), "-s", serial]

    def run(self, *command):
        return subprocess.run([*self.adb, *command], capture_output=True, text=True)

    def shell(self, command):
        return self.run("shell", f"cd {THERE} && export TMPDIR={THERE}/out && {command}")


def plain(text):
    """Without the lines that say how long something took."""
    return [line for line in text.replace("\r", "").splitlines() if not line.startswith(("COST", "MS_PER_PERIOD"))]


def digest(path):
    return hashlib.md5(path.read_bytes()).hexdigest() if path.is_file() else "nothing"


def compare(device, name, command, files):
    """`command` with {rom} and {out}; both print the same and write the same `files`."""
    tool, *rest = command
    here = subprocess.Popen([str(ROOT / "build/Release" / (tool + (".exe" if os.name == "nt" else ""))),
                           *(part.format(rom=ROOT / "ROM/extracted", out=OUTPUT) for part in rest)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    there = device.shell(f"./{tool} " + " ".join(f"'{part.format(rom='rom', out='out')}'" for part in rest))
    here_out, here_err = here.communicate()
    sums = device.shell("md5sum " + " ".join(f"out/{file}" for file in files)).stdout.split()[::2]
    wrong = [file for file, there_sum in zip(files, sums) if digest(OUTPUT / file) != there_sum]
    good = here.returncode == there.returncode == 0 and len(sums) == len(files) and not wrong and plain(here_out) == plain(there.stdout)
    text = f"{'ok  ' if good else 'FAIL'} {name}"
    if not good:
        text += f"\n    exit {here.returncode} and {there.returncode}, other files: {', '.join(wrong) or 'none'}\n    here:  " + \
            "\n           ".join(plain(here_out + here_err)[-6:]) + "\n    there: " + "\n           ".join(plain(there.stdout + there.stderr)[-6:])
    speed = [line for line in there.stdout.splitlines() if line.startswith("COST")]
    return good, text + (f"\n     there: {speed[0].strip()}" if speed else "")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--serial", required=True, help="which device, as `adb devices` names it")
    parser.add_argument("--abi", default="x86_64", choices=("arm64-v8a", "x86_64"))
    parser.add_argument("--frames", type=int, default=1500, help="logic frames per mission, 30 per second")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    programs = ROOT / "build/android" / args.abi / "Release"
    strip = next((SDK / "ndk").glob("*/toolchains/llvm/prebuilt/*/bin/llvm-strip*"))
    device = Device(args.serial)
    if device.run("get-state").stdout.strip() != "device":
        sys.exit(f"{args.serial} is not there")
    shutil.rmtree(OUTPUT, ignore_errors=True)
    (OUTPUT / "programs").mkdir(parents=True)
    for name in (*TESTS, *TOOLS):
        subprocess.run([str(strip), "-o", str(OUTPUT / "programs" / name), str(programs / name)], check=True)
    device.run("shell", f"rm -rf {THERE}; mkdir -p {THERE}/out")
    good = True
    try:
        for source, target in ((OUTPUT / "programs", THERE), (ROOT / "ROM/extracted", f"{THERE}/rom")):
            if device.run("push", f"{source}/.", f"{target}/").returncode != 0:
                sys.exit("the files could not be copied")
        device.shell("chmod 755 " + " ".join((*TESTS, *TOOLS)))
        with ThreadPoolExecutor(args.jobs) as pool:
            for name, result in zip(TESTS, pool.map(lambda name: device.shell(f"./{name}"), TESTS)):
                good = good and result.returncode == 0
                print(f"{'ok  ' if result.returncode == 0 else 'FAIL'} {name}" + ("" if result.returncode == 0 else "\n" + result.stdout[-1500:] + result.stderr[-1500:]), flush=True)
            seed, work = str(args.seed), []
            for mission in range(1, 7):
                work.append((f"mission {mission}", ("play_scripts", "wide", "{rom}", str(mission), "1", str(args.frames), seed, f"{{out}}/{mission}.txt"), (f"{mission}.txt",)))
            for mission in (2, 5):      # the picture without the video chip, beside the one with it
                work.append((f"mission {mission}, direct picture", ("play_scripts", "direct", "{rom}", str(mission), "1", str(args.frames), seed, f"{{out}}/direct_{mission}.txt"),
                             (f"direct_{mission}.txt",)))
            work.append(("two players online", ("play_scripts", "online", "{rom}", "2", "2", str(args.frames), seed, "{out}/online.txt", "45", "25", "0.03", "0.0002"), ("online.txt",)))
            work.append(("sound", ("sound_probe", "session", "{rom}", "boot", "4000", BUTTONS, "{out}/sound.pcm"), ("sound.pcm",)))
            work.append(("picture and memory", ("display_probe", "play", "{rom}", "boot", "4000", BUTTONS, "{out}/picture", "{out}/ram", "{out}/vram"), ("picture", "ram", "vram")))
            for ok, text in pool.map(lambda one: compare(device, *one), work):
                print(text, flush=True)
                good = good and ok
    finally:
        device.run("shell", f"rm -rf {THERE}")
        shutil.rmtree(OUTPUT, ignore_errors=True)
    print("PASS" if good else "FAIL")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
