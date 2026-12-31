#!/usr/bin/env python3
"""Packs a download: build/release/MS2EX-<version>-windows-x64.zip or -linux-x64.tar.gz, and prints its SHA-256.

    python tools/dev.py build
    python tools/make_release.py
    python tools/make_release.py --linux build/linux/Release

The second one takes the folder with a Linux build's programs. It holds the program, SDL3, the licenses, the example mods and an empty ROM folder with a note. Nothing of the game: every file is
compared with the chips of the ROM set before it goes in.
"""

from __future__ import annotations

import argparse
import gzip
import hashlib
import io
import re
import sys
import tarfile
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = "https://github.com/Andreas711/MS2EX"
ROM_CRCS = {0x2A53C5DA, 0x38883F44, 0xF3D32F0F, 0x394B5E0D, 0xE5806221, 0x9F6BFA6F, 0x7D3E306F, 0x94520EBD, 0x99EC20E8, 0xECB16799, 0xC2EA0CFD}
LARGEST = 16 << 20      # bytes; the ROM set is larger
NEWEST_GLIBC = 38       # 2.38 of August 2023: Ubuntu 24.04, Debian 13, Fedora 39 and newer

WINDOWS = {
    "archive": "ZIP file", "program": "MSlug2.exe",
    "note": "The program is not signed, so Windows may ask before it starts it for the\nfirst time. You can also build it yourself: see the page above.",
}
LINUX = {
    "archive": "archive", "program": "./MSlug2",
    "note": "You can also build it yourself: see the page above.",
}

README = f"""MS2EX {{version}}
Metal Slug 2, rebuilt in C++ from the arcade game's own program.
{PAGE}


START
-----
1. Unpack this whole {{archive}} into a folder of its own.
2. Put your mslug2.zip (NGM-2410) into the folder ROM. Do not unpack it.
   The game itself is not part of this download.
3. Start {{program}}.

{{note}}


KEYS
----
Arrows  move and aim            5      insert a coin
Z       shoot                   Enter  start
X       jump                    F2     choose a mission
C       throw a grenade         Escape the menu, with all options

F3  slowdown off and on         F8   play online
F4  mods, four players          F9   wide picture
F5  start again                 F11  full screen
F7  smooth movement             M    sound off and on

Every key can be changed: Escape, Options. Light, a picture tube and
separate volumes for music and effects are there, too.

Gamepads work, too: Back inserts a coin, Start starts, the left shoulder
button opens the menu.
High scores and your choices are kept in the folder save.

All options, mods and online play: {PAGE}#readme


LICENSES
--------
MS2EX: MIT, see LICENSE.txt. SDL3: zlib, see SDL3-LICENSE.txt.
MS2EX is a fan project. It is not made, supported or approved by SNK.
Metal Slug and Neo Geo are trademarks of SNK CORPORATION.
"""

ROM_NOTE = """Put your mslug2.zip (Metal Slug 2, NGM-2410) into this folder. Do not unpack it.

If you have a neogeo.zip, it can go here as well. Only the hardware test at
the start uses it, for the text that the arcade board leaves on the screen.
"""


def windows_text(text: str) -> bytes:
    return text.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8")


def check(name: str, data: bytes) -> None:
    if zlib.crc32(data) in ROM_CRCS or len(data) > LARGEST or name.endswith(".zip"):
        sys.exit(f"{name} must not be passed on")
    if name.endswith((".exe", ".dll")) and re.search(rb"(?i)(vcruntime|msvcp|ucrtbase|api-ms-win-crt)[\w.-]*\.dll", data):
        sys.exit(f"{name} needs a Visual C++ runtime that a player may not have")
    if data.startswith(b"\x7fELF"):
        if b"libstdc++.so" in data:
            sys.exit(f"{name} needs a libstdc++ that a player may not have")
        newest = max((int(minor) for minor in re.findall(rb"GLIBC_2\.(\d+)", data)), default=0)
        if newest > NEWEST_GLIBC:
            sys.exit(f"{name} needs glibc 2.{newest}; systems with 2.{NEWEST_GLIBC} should be able to start it")
    if re.search(rb"(?i)[a-z]:[\\/]+users[\\/]|/home/\w|/mnt/[a-z]/", data) or str(ROOT).encode() in data:
        sys.exit(f"{name} names folders of this computer")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--linux", type=Path, metavar="FOLDER", help="pack the Linux programs in this folder")
    linux = parser.parse_args().linux
    found = re.search(r"^\s*VERSION\s+(\d+\.\d+\.\d+)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"), re.MULTILINE)
    if not found:
        sys.exit("no version in CMakeLists.txt")
    version = found.group(1)
    programs = linux or ROOT / "build" / "Release"
    names = ("MSlug2", "libSDL3.so.0") if linux else ("MSlug2.exe", "SDL3.dll")
    text = (lambda content: content.replace("\r\n", "\n").encode("utf-8")) if linux else windows_text
    files = {name: (programs / name).read_bytes() for name in names}
    files |= {
        "README.txt": text(README.format(version=version, **(LINUX if linux else WINDOWS))),
        "LICENSE.txt": text((ROOT / "LICENSE").read_text(encoding="utf-8")),
        "SDL3-LICENSE.txt": text((ROOT / "build/_deps/sdl3-src/LICENSE.txt").read_text(encoding="utf-8")),
        "ROM/put mslug2.zip here.txt": text(ROM_NOTE),
    }
    for mod in sorted((ROOT / "mods").glob("*/mod.txt")):
        files[mod.relative_to(ROOT).as_posix()] = text(mod.read_text(encoding="utf-8"))
    for name, data in files.items():
        check(name, data)
        print(f"{len(data):>10,} {name}")
    target = ROOT / "build" / "release" / f"MS2EX-{version}-{'linux-x64.tar.gz' if linux else 'windows-x64.zip'}"
    target.parent.mkdir(parents=True, exist_ok=True)
    packed = io.BytesIO()
    if linux:
        with gzip.GzipFile("", "wb", 9, packed, mtime=0) as stream, tarfile.open(fileobj=stream, mode="w", format=tarfile.PAX_FORMAT) as archive:
            for name, data in files.items():
                entry = tarfile.TarInfo(f"MS2EX/{name}")
                entry.size, entry.mtime, entry.mode = len(data), 888192000, 0o755 if name in names else 0o644
                archive.addfile(entry, io.BytesIO(data))
    else:
        with zipfile.ZipFile(packed, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for name, data in files.items():
                info = zipfile.ZipInfo(f"MS2EX/{name}", (1998, 2, 23, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(info, data)
    target.write_bytes(packed.getvalue())
    print(f"{target}\n{target.stat().st_size:,} bytes, SHA-256 {hashlib.sha256(packed.getvalue()).hexdigest()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
