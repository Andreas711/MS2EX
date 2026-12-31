#!/usr/bin/env python3
"""Compile the graphics card's programs (src/platform/sdl3/shaders/card.shader) into src/platform/sdl3/card_shaders.inc.

    python tools/build_shaders.py             after a change of the source
    python tools/build_shaders.py --check     whether card_shaders.inc belongs to the source; needs no compiler

The result is in the repository, so that nobody needs the compilers to build the game. They are dxc.exe of the Windows SDK, for
Direct3D 12, and glslc of the Android NDK or the Vulkan SDK, for Vulkan. Both are looked for in their usual places and in PATH.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/platform/sdl3/shaders/card.shader"
RESULT = ROOT / "src/platform/sdl3/card_shaders.inc"
PROGRAMS = ("VERTEX_STRIP", "FRAGMENT_STRIP", "VERTEX_WHOLE", "FRAGMENT_FRONT", "FRAGMENT_LIGHT", "FRAGMENT_PLAIN", "FRAGMENT_LOOK")


def newest(name, *patterns):
    if found := shutil.which(name):
        return found
    for base, pattern in patterns:
        if base and (found := sorted(Path(base).glob(pattern))):
            return str(found[-1])
    sys.exit(f"{name} was not found")


def digest():
    return hashlib.sha256(SOURCE.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def compiled(command, out):
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(result.stdout + result.stderr)
    return out.read_bytes()


def words(data):
    data += bytes(-len(data) % 4)
    numbers = [f"0x{int.from_bytes(data[i:i + 4], 'little'):X}" for i in range(0, len(data), 4)]
    lines, line = [], "   "
    for number in numbers:
        if len(line) + len(number) + 2 > 140:
            lines.append(line)
            line = "   "
        line += f" {number},"
    return "\n".join([*lines, line])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true")
    if parser.parse_args().check:
        known = re.search(r"source: ([0-9a-f]{64})", RESULT.read_text(encoding="utf-8"))
        good = known is not None and known[1] == digest()
        print("card_shaders.inc belongs to its source" if good else "card_shaders.inc is older than its source: python tools/build_shaders.py")
        return 0 if good else 1
    kits = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / "Windows Kits/10/bin"
    dxc = newest("dxc", (kits, "*/x64/dxc.exe"))
    ndk = "ndk/*/shader-tools/*/glslc*"
    glslc = newest("glslc", (os.environ.get("ANDROID_HOME"), ndk), (ROOT / "build/android-sdk", ndk))
    parts = [f"// Made by tools/build_shaders.py from shaders/card.shader. Not to be changed by hand.\n// source: {digest()}\n"]
    with tempfile.TemporaryDirectory() as directory:
        for program in PROGRAMS:
            stage = "vert" if program.startswith("VERTEX") else "frag"
            out = Path(directory) / program
            one = compiled([dxc, "-nologo", "-O3", "-WX", "-Qstrip_debug", "-Qstrip_reflect", "-T", "vs_6_0" if stage == "vert" else "ps_6_0", "-E", "main", "-D", "HLSL", "-D", program,
                            "-Fo", str(out), str(SOURCE)], out)
            # GLSL wants its version first.
            text = SOURCE.read_text(encoding="utf-8").replace("#version 450\n", "")
            glsl = Path(directory) / f"{program}.{stage}"
            glsl.write_text(f"#version 450\n#define {program}\n{text}", encoding="utf-8")
            other = compiled([glslc, "-O", "-Werror", f"-fshader-stage={stage}", "--target-env=vulkan1.0", "-o", str(out), str(glsl)], out)
            name = "".join(word.capitalize() for word in program.split("_"))
            for kind, data in (("Dxil", one), ("Spirv", other)):
                parts.append(f"constexpr std::uint32_t k{name}{kind}[]{{\n{words(data)}\n}};\n")
                print(f"{program} {kind}: {len(data)} bytes")
    RESULT.write_text("\n".join(parts), encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
