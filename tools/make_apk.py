#!/usr/bin/env python3
"""Builds the Android app: build/release/MS2EX-<version>-android.apk, and prints its SHA-256.

    python tools/make_apk.py --sdk FOLDER
    python tools/make_apk.py --debug            for tests: takes options from `adb shell am start`
    python tools/make_apk.py --key FILE.jks     signed for passing on; the password is asked for

It needs Android's SDK (platform 35, build tools 35 and NDK r28 or newer) in FOLDER, ANDROID_HOME or build/android-sdk, a JDK of version
17 or newer, CMake and Ninja. No Gradle: the SDK's own programs do the work, and nothing is downloaded. SDL3's sources are those that a
build of the game has fetched, build/_deps/sdl3-src.

The app holds the program for ARM and x86 processors of 64 bits, SDL3, the licenses and the example mods. Nothing of the game: every
file goes through the checks of make_release.py. Without --key it is signed with a key for tests, which is made if there is none.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from make_release import ROOT, check

SOURCES = ROOT / "src/platform/sdl3/android"
WORK = ROOT / "build/android"
SDL = ROOT / "build/_deps/sdl3-src"
ABIS = ("arm64-v8a", "x86_64")
OLDEST, TARGET = 26, 35     # Android 8.0; Android 15
WINDOWS = os.name == "nt"


def run(*command: object, **options: object) -> str:
    done = subprocess.run([str(part) for part in command], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **options)
    if done.returncode != 0:
        sys.exit(f"{Path(str(command[0])).name} failed:\n{done.stdout[-6000:]}")
    return done.stdout


def newest(folder: Path, what: str) -> Path:
    """The folder of the newest version in `folder`."""
    found = [one for one in folder.glob("*") if one.is_dir()]
    if not found:
        sys.exit(f"no {what} in {folder}")
    return max(found, key=lambda one: [int(number) for number in re.findall(r"\d+", one.name)])


def find_java() -> Path:
    """The programs of a JDK, 17 or newer."""
    homes = [Path(os.environ[name]) for name in ("JAVA_HOME", "JDK_HOME") if os.environ.get(name)]
    compiler = shutil.which("javac")
    if compiler:
        homes.append(Path(compiler).resolve().parent.parent)
    if WINDOWS:
        homes += sorted(Path("C:/Program Files/Java").glob("jdk-*"), reverse=True)
    for home in homes:
        release = home / "release"
        version = re.search(r'JAVA_VERSION="(\d+)', release.read_text(encoding="utf-8")) if release.is_file() else None
        if version and int(version.group(1)) >= 17 and list((home / "bin").glob("javac*")):
            return home / "bin"
    sys.exit("no JDK 17 or newer; set JAVA_HOME")


def find_ninja() -> Path:
    found = shutil.which("ninja")
    if found:
        return Path(found)
    for one in Path("C:/Program Files/Microsoft Visual Studio").glob("*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe"):
        return one
    sys.exit("Ninja was not found")


def build(ndk: Path, abi: str, jobs: int) -> None:
    folder = WORK / abi
    if not (folder / "build.ninja").is_file():
        run("cmake", "-S", ROOT, "-B", folder, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={find_ninja().as_posix()}",
            f"-DCMAKE_TOOLCHAIN_FILE={(ndk / 'build/cmake/android.toolchain.cmake').as_posix()}", f"-DANDROID_ABI={abi}",
            f"-DANDROID_PLATFORM=android-{OLDEST}", "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release",
            f"-DFETCHCONTENT_SOURCE_DIR_SDL3={SDL.as_posix()}")
    run("cmake", "--build", folder, "--target", "MSlug2", "-j", jobs)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sdk", type=Path, metavar="FOLDER", help="Android's SDK")
    parser.add_argument("--key", type=Path, metavar="FILE", help="the key store to sign with")
    parser.add_argument("--debug", action="store_true", help="an app for tests, which other programs may look into")
    parser.add_argument("--jobs", type=int, default=6)
    options = parser.parse_args()
    if options.debug and options.key:
        parser.error("an app for tests is not passed on")
    sdk = (options.sdk or Path(os.environ.get("ANDROID_HOME", ROOT / "build/android-sdk"))).resolve()
    tools, java = newest(sdk / "build-tools", "build tools"), find_java()
    platform = sdk / f"platforms/android-{TARGET}/android.jar"
    ndk = newest(sdk / "ndk", "NDK")
    if not platform.is_file() or not SDL.is_dir():
        sys.exit(f"{platform if not platform.is_file() else SDL} is missing")
    found = re.search(r"^\s*VERSION\s+(\d+)\.(\d+)\.(\d+)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"), re.MULTILINE)
    if not found:
        sys.exit("no version in CMakeLists.txt")
    version = ".".join(found.groups())
    number = int(found.group(1)) * 10000 + int(found.group(2)) * 100 + int(found.group(3))

    with ThreadPoolExecutor(len(ABIS)) as pool:
        list(pool.map(lambda abi: build(ndk, abi, options.jobs), ABIS))

    # What the app is made of, afresh each time.
    stage = WORK / "stage"
    shutil.rmtree(stage, ignore_errors=True)
    assets, classes = stage / "assets", stage / "classes"
    classes.mkdir(parents=True)
    files: dict[str, bytes] = {}
    strip = next((ndk / "toolchains/llvm/prebuilt").glob("*/bin/llvm-strip*"))
    for abi in ABIS:
        for name in ("libmain.so", "libSDL3.so"):
            library = next(one for one in (WORK / abi).rglob(name))
            small = stage / f"{abi}-{name}"
            run(strip, "--strip-unneeded", "-o", small, library)
            files[f"lib/{abi}/{name}"] = small.read_bytes()
    mods = {one.relative_to(ROOT / "mods").as_posix(): one for one in sorted((ROOT / "mods").glob("*/mod.txt"))}
    extra = {f"mods/{name}": one.read_text(encoding="utf-8") for name, one in mods.items()}
    extra["mods.txt"] = "".join(f"{name}\n" for name in mods)
    extra["LICENSE.txt"] = (ROOT / "LICENSE").read_text(encoding="utf-8")
    extra["SDL3-LICENSE.txt"] = (SDL / "LICENSE.txt").read_text(encoding="utf-8")
    for name, text in extra.items():
        (assets / name).parent.mkdir(parents=True, exist_ok=True)
        (assets / name).write_text(text, encoding="utf-8", newline="\n")

    # Pictures and the manifest.
    ending = ".exe" if WINDOWS else ""
    run(tools / f"aapt2{ending}", "compile", "--dir", SOURCES / "res", "-o", stage / "res.zip")
    run(tools / f"aapt2{ending}", "link", "-I", platform, "--manifest", SOURCES / "AndroidManifest.xml", "-A", assets, "-o", stage / "base.apk",
        "--min-sdk-version", OLDEST, "--target-sdk-version", TARGET, "--version-code", number, "--version-name", version,
        *(("--debug-mode",) if options.debug else ()), stage / "res.zip")

    # The Java part: SDL's and ours.
    programs = [*(SDL / "android-project/app/src/main/java").rglob("*.java"), *(SOURCES / "java").rglob("*.java")]
    run(java / "javac", "--release", 11, "-nowarn", "-Xlint:-options", "-cp", platform, "-d", classes, *programs)
    run(java / "java", "-cp", tools / "lib/d8.jar", "com.android.tools.r8.D8", "--release", "--lib", platform, "--min-api", OLDEST,
        "--output", stage, *classes.rglob("*.class"))
    files["classes.dex"] = (stage / "classes.dex").read_bytes()

    # Libraries are not packed, so that Android can use them where they are.
    with zipfile.ZipFile(stage / "base.apk", "a") as archive:
        for name, data in files.items():
            info = zipfile.ZipInfo(name, (1998, 2, 23, 0, 0, 0))
            info.compress_type = zipfile.ZIP_STORED if name.endswith(".so") else zipfile.ZIP_DEFLATED
            archive.writestr(info, data)
        for name in archive.namelist():
            data = archive.read(name)
            check(name, data)
            if not name.startswith(("res/", "resources", "AndroidManifest")):
                print(f"{len(data):>10,} {name}")
    run(tools / f"zipalign{ending}", "-f", "-P", 16, 4, stage / "base.apk", stage / "aligned.apk")

    key, secret = options.key, ()
    if key is None:
        key = WORK / "test-key.jks"
        secret = ("--ks-pass", "pass:android")      # Android's usual one for tests, which protects nothing
        if not key.is_file():
            run(java / "keytool", "-genkeypair", "-keystore", key, "-storepass", "android", "-alias", "test", "-keyalg", "RSA", "-keysize", 2048,
                "-validity", 10000, "-dname", "CN=Test")
    target = ROOT / "build/release" / f"MS2EX-{version}-android{'-debug' if options.debug else ''}.apk"
    target.parent.mkdir(parents=True, exist_ok=True)
    sign = [java / "java", "-jar", tools / "lib/apksigner.jar"]
    # With a key of one's own, apksigner asks for the password itself.
    signed = subprocess.run([str(part) for part in (*sign, "sign", "--ks", key, *secret, "--out", target, stage / "aligned.apk")])
    if signed.returncode != 0:
        sys.exit("the app could not be signed")
    run(*sign, "verify", target)
    target.with_name(target.name + ".idsig").unlink(missing_ok=True)
    data = target.read_bytes()
    print(f"{target}\n{len(data):,} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}{'' if options.key else ', signed for tests only'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
