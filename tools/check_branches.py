#!/usr/bin/env python3
"""Compare the native code with MAME branch by branch, without playing: every routine on work RAM made for the purpose.

tools/rom_graph.py says which instructions and branches the game has. This runs routines of the original in silent MAME
(tools/reference_branches.lua) and their translations (branch_run) on the same work RAM, compares everything they changed, and
notes which instructions MAME executed. A branch counts as checked in one direction when MAME took it in a case whose result
was the same on both sides, or in a whole game that matched frame by frame (tools/check_full_play.py --edges writes those to
build/branches/plays; the drawing code and the frame loop belong to no routine that a case could run). The cases are lines of  ID PC A6 A0 IMAGE [OFFSET=BYTE]...  (see tools/branch_search.cpp).

  python tools/check_branches.py                        the cases under build/branches/cases/*.txt
  python tools/check_branches.py FILE...                other files of cases
  python tools/check_branches.py --sprites 1            draw every sprite of the ROM, mirrored, shrunk and cut at random
  python tools/check_branches.py --platforms 1          put moving platforms at random under everything that uses the terrain
  python tools/check_branches.py --platforms 1 --shared 1
                                                        the same images for the shared routines alone, with their 68000 cycles
  python tools/check_branches.py --items 1              let the players pick up every item of the ROM, with chains, weapons and so on at random
  python tools/check_branches.py --random 20 FILE...    20 made-up states for every routine in the cases, whichever branches they take
  python tools/check_branches.py --search 200 --next NEXT FILE...
                                                        first look for more cases, for 200 seconds, and write to NEXT those
                                                        with which another such round should start

A folder in place of a file stands for its work RAM images, named PC[_A0]_NAME_ACTOR.ram: every one is a case by itself. They
come from native play, `display_probe playstates` and `playboth`. Images and cases stay under build/.
"""
import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import random
import re
import struct
import subprocess
import sys
import time

import prove_branches
import rom_graph
from audit_recomp import ROOT
from check_actor_states_reference import IGNORED, queued_garbage
from mission1_capture import DEFAULT_MAME, DEFAULT_ROMS, check_roms
from reference_environment import clean_reference_environment

OUTPUT = ROOT / "build/branches"
P1, P2 = rom_graph.P1, rom_graph.P2
# Routines whose result depends on what the actor before them in the list left in the registers; whole sessions compare them.
FROM_ELSEWHERE = {0x0AA6AC, 0x077978}
NO_END = 3          # native code's status for an endless loop; the original's is 255
SYSTEM_OWN = range(0xFC80, 0xFD40)      # the system ROM's own variables and saved registers; the game reads none of them
MAME_CRASHED = 98
ACCESS_VIOLATION = 0xC0000005
STACK_FULL = 0xC00000FD         # states that start each other for ever: an endless loop too, but native code calls where the original jumps
ERROR_STOP = 47     # TRAP #15: the original stops with its error screen. Native play stops there too, and that is the same result.


def image_cases(folders):
    """A case for every image: `<PC>_<name>_<actor>.ram`, or `<PC>_<A0>_<name>_<actor>.ram` for callbacks and hooks."""
    cases = []
    for folder in folders:
        for path in sorted(Path(folder).glob("*.ram")):
            parts = path.stem.split("_")
            pc, actor = int(parts[0], 16), int(parts[-1], 16)
            with path.open("rb") as image:
                image.seek(actor & 0xFFFF)
                state = int.from_bytes(image.read(4), "big") == pc      # otherwise a callback or a hook, with its A0 in the name
            cases.append(f"i{len(cases)} {pc:x} {actor:x} {'-' if state else parts[1].lstrip('0') or '0'} {path.resolve().relative_to(ROOT).as_posix()}")
    return cases


def draw_commands():
    """The draw commands (04) of the ROM's animations: one for every sprite, if what it names has the form of one."""
    p1, p2 = P1.read_bytes(), P2.read_bytes()
    named = {}
    for rom, base in ((p1, 0), (p2[0x100000:], 0x200000)):
        for at in range(0, len(rom) - 10, 2):
            if rom[at] == 4 and rom[at + 8] == 0:
                named.setdefault(struct.unpack_from(">I", rom, at + 4)[0] - 0x100000, base + at)
    commands = []
    for start in sorted(address for address in named if 0 <= address < 0x9D0DE):
        at, good = start + 2, 0 < p2[start] < 64
        for _ in range(p2[start] if good else 0):
            x, y, width, height = struct.unpack_from(">hhBB", p2, at)
            good = good and 0 < width <= 32 and 0 < height <= 32 and abs(x) < 600 and abs(y) < 600
            at += 6 + 2 * width * height
        if good:
            commands.append(named[start])
    return commands


def sprite_cases(image, seed):
    """Every sprite in the ROM once, drawn by the state 0x04D4CC: mirrored, shrunk, cut by the edges and with full lists at random.

    The drawing code 0x07A87E has eight variants, each unrolled for up to 32 columns; no search finds its way through those."""
    rng, actor = random.Random(seed), int(Path(image).stem.split("_")[-1], 16) & 0xFFFF
    cases = []
    for number, command in enumerate(draw_commands()):
        values = {actor: 0x0004D4CC.to_bytes(4, "big"), actor + 0x12: bytes((rng.randrange(256), rng.randrange(4))), actor + 0x14: b"\0",
                  actor + 0x1C: rng.choice((b"\xff\xff", rng.randbytes(2), bytes((rng.randrange(256), 255)), bytes((255, rng.randrange(256))))),
                  actor + 0x20: command.to_bytes(4, "big") + b"\0\0\1\0",
                  actor + 0x28: struct.pack(">hHhH", rng.randrange(-80, 400), 0, rng.randrange(0xC0, 0x240), 0), actor + 0x30: bytes(12),
                  actor + 0x4D: bytes((rng.randrange(4),)), actor + 0x5A: b"\0", 0x5B06: b"\0"}
        fill = (0x11D0 - 4 * rng.randrange(1, 60) if rng.random() < 0.15 else 4 * rng.randrange(8)).to_bytes(2, "big")
        values.update({0x7828: fill, 0x8DFE: fill})
        changes = " ".join(f"{at + i:x}={byte:x}" for at, data in values.items() for i, byte in enumerate(data))
        cases.append(f"d{number} 4d4cc {0x100000 + actor:x} - {image} {changes}")
    return cases


def platform_cases(cases, reference, seed, count):
    """The cases that ran the terrain driver 0x0982E2, each routine equally often, with platforms at random beside the actor.

    Which object the driver ends at, and so in whose frame the actor moves up or down, depends on all of them together: no single
    branch shows it. The records at 0x10C3B6 hold where a platform stands (+0x14), stood (+0x1C) and its shape (+0x26)."""
    p1 = P1.read_bytes()
    by_routine, shapes = collections.defaultdict(list), set()
    for name in {case.split()[4] for case in cases}:
        with (ROOT / name).open("rb") as image:
            image.seek(0xC3B6)
            records = image.read(8 * 0x2C)
        shapes |= {struct.unpack_from(">I", records, slot * 0x2C + 0x26)[0] for slot in range(8)}
    for case, line in zip(cases, reference):
        if any(0xC382 <= at < 0xC3B6 for at in parse(line)[3]):         # the driver's own memory: where it began and what it found
            by_routine[case.split()[1]].append(case.split())
    shapes = sorted(at for at in shapes if 0x1000 < at < len(p1) - 1000 and p1[at + 2] and p1[at + 3])
    print(f"{len(by_routine)} routines use the terrain; {len(shapes)} shapes of platforms")
    rng, made = random.Random(seed), []
    corners = []            # shape, an open cell beside it, and on which side of the cell it has a wall
    for shape in shapes:
        width, height = p1[shape + 2], p1[shape + 3]

        def solid(column, row):         # the rows are stored from the top
            return 0 <= column < width and 0 <= row < height and p1[shape + 10 + (height - 1 - row) * width + column] != 0
        corners += [(shape, column, row, side) for column in range(-1, width + 1) for row in range(height + 1) for side in (-1, 1)
                    if not solid(column, row) and solid(column + side, row)
                    and (solid(column, row - 1) or rng.random() < 0.1)]      # most of them with a floor as well

    def pixels(reach):
        return rng.choice((0, rng.randint(-reach, reach) << 16, rng.randint(-reach << 16, reach << 16)))
    for number in range(count if by_routine else 0):
        fields = rng.choice(by_routine[sorted(by_routine)[number % len(by_routine)]])
        ram, actor = image_of(" ".join(fields)), int(fields[2], 16) & 0xFFFF
        at_x, at_y = struct.unpack_from(">II", ram, actor + 0x3C)
        values = {actor + 0x30: struct.pack(">ii", pixels(8), pixels(12))} if rng.random() < 0.7 else {}
        for grid in (0xC538, 0xD5BE):                       # the layers scroll
            if rng.random() < 0.3:
                x, y = struct.unpack_from(">II", ram, grid + 0x14)
                values[grid + 0x1C] = struct.pack(">II", (x + pixels(4)) & 0xFFFFFFFF, (y + pixels(4)) & 0xFFFFFFFF)
        for slot in rng.sample(range(8), rng.choice((1, 1, 2, 3))):
            corner = rng.random() < 0.5 and bool(corners)
            if corner:          # up to 3 pixels from the wall, moving toward it, and up to 12 above the floor
                shape, column, row, side = rng.choice(corners)
                x = (column * 8 << 16) + (rng.randrange(3 << 16) if side < 0 else (8 << 16) - 1 - rng.randrange(3 << 16))
                y = (row * 8 << 16) + rng.randrange(12 << 16)
                values[actor + 0x30] = struct.pack(">ii", side * rng.randrange(6 << 16), rng.randrange(-6 << 16, 6 << 16))
            else:
                shape = rng.choice(shapes)
                column, row = rng.choice((0, p1[shape + 2], rng.randrange(p1[shape + 2]))), rng.choice((0, p1[shape + 3], rng.randrange(p1[shape + 3])))
                x, y = (column * 8 << 16) + pixels(9), (row * 8 << 16) + pixels(9)
            left, bottom = struct.unpack_from(">bb", p1, shape)
            x = (at_x - x - (left * 8 << 16)) & 0xFFFFFFFF
            y = (at_y - y - (bottom * 8 << 16)) & 0xFFFFFFFF
            values[0xC3B6 + slot * 0x2C + 0x10] = bytes(4) + struct.pack(">IIIIHI", x, y, (x + pixels(16)) & 0xFFFFFFFF, (y + pixels(16)) & 0xFFFFFFFF, 0, shape)
            if rng.random() < 0.15:                         # the actor stands on it
                values[actor + 0x28] = struct.pack(">II", (at_x - x) & 0xFFFFFFFF, (at_y - y) & 0xFFFFFFFF)
                values[actor + 0x38] = struct.pack(">I", 0x10C3B6 + slot * 0x2C)
        changes = {at + i: byte for at, data in values.items() for i, byte in enumerate(data)}
        made.append(f"p{number} {' '.join(fields[1:])} " + " ".join(f"{at:x}={byte:x}" for at, byte in changes.items()))
    return made


def words(*limits):
    """What the caller passes in D0..D3: words up to these, either way"""
    return lambda rng: [rng.randint(-limit, limit) & 0xFFFF for limit in limits]


# Routines that many states share and that count their cycles, each with the registers it takes; "part": A0 is another object, "track":
# the player's second animation, "box": an attack box of the ROM, "layer": one of the four background layers,
# "palette": one that an actor has, or any other, "node": the actor's position, "display": what goes to the video chip, "player": A0 is one
# of the two players, "path": the actor follows a path script, "reach": the actor is near them and A0 is a box around an actor, as
# 0x0030B2, 0x003170 and 0x003462 take.
SHARED = {
    0x099D0E: words(), 0x099D50: words(), 0x099D6A: words(), 0x099D74: words(), 0x099EE2: words(), 0x099EEC: words(),
    0x09A01C: words(), 0x09A062: words(), 0x09A06A: words(64), 0x09A11C: words(40), 0x09A18E: words(40, 40, 60, 60),
    0x09A1D2: words(24, 24), 0x09A21E: words(80), 0x09A28C: words(40, 40, 60, 60), 0x09A2C4: words(1, 0, 40, 40),
    0x002A4E: words(), 0x002A52: "track", 0x077F98: "box", 0x078186: words(),
    0x096F36: "layer", 0x086098: "palette", 0x08617C: words(),
    0x077BA8: words(), 0x0906A4: words(), 0x05D974: words(),
    0x07EC2C: "display", 0x07F9C4: "display", 0x0845AE: "display", 0x09AC50: "display",
    0x0022E4: lambda rng: [rng.choice((0, 0x2C, 0x70))], 0x00234E: words(), 0x0023BA: words(), 0x002EDA: "node",
    0x0022D4: "player", 0x092882: "player", 0x0030B2: "reach", 0x003170: "reach", 0x003462: "reach", 0x003400: "reach", 0x08C6B6: "reach",
    0x08FC02: "reach", 0x0032A8: words(1), 0x078678: words(0x240, 0x240), 0x09F1BC: words(1), 0x08C848: words(0x60, 0, 0x140, 0x200),
    0x010DEC: "path", 0x0A12BA: lambda rng: [rng.randrange(26)],
    0x09A446: "part", 0x09A45A: "part", 0x09A474: "part", 0x09A488: "part",
}

# The time starts with the first fetch in the routine. These read memory, 8 cycles, or compute an address, 2, before that.
READS_FIRST = {0x002A52: 8, 0x003400: 2}


def attack_boxes():
    """Where the ROM's code loads A0 right before it attacks (0x077F98)"""
    rom, graph = rom_graph.whole()
    boxes, before = set(), ""
    for address in sorted(graph.code):
        text = rom.at(address)[1]
        box = re.match(r"lea +\$([0-9a-f]+)\.l, A0", before)
        if box and re.match(r"jsr +\$77f98\.l", text):
            boxes.add(int(box[1], 16))
        before = text
    return sorted(boxes)


def actor_boxes():
    """Where the ROM's code loads A0 right before 0x0030B2, 0x003170 or 0x003462"""
    rom, graph = rom_graph.whole()
    boxes, before = set(), ""
    for address in sorted(graph.code):
        text = rom.at(address)[1]
        box = re.match(r"lea +(?:\$([0-9a-f]+)\.l|\(-?\$[0-9a-f]+,PC\) ; \(\$([0-9a-f]+)\)), A0", before)
        if box and re.match(r"jsr +\$(30b2|3170|3462)\.l", text):
            boxes.add(int(box[1] or box[2], 16))
        before = text
    return sorted(boxes)


def path_scripts():
    """The commands of the ROM's path scripts (0x010DEC): address -> what the command is"""
    p1 = P1.read_bytes()
    size, commands = {0: 2, 1: 4, 2: 6, 3: 4, 5: 8, 6: 6, 7: 4, 8: 6, 9: 4}, {}
    starts = [struct.unpack_from(">I", p1, at + 2)[0] for at in range(0, len(p1) - 8, 2) if p1[at:at + 2] == b"\x2D\x7C" and p1[at + 6:at + 8] == b"\0\x98"]
    starts += struct.unpack_from(">6I", p1, 0x0AE518)
    for at in starts:                       # move.l #script, ($98,A6), and the table of 0x0ACA6C
        while 0x400 <= at < len(p1) - 8 and at not in commands and p1[at] <= 10:
            commands[at] = p1[at]
            if p1[at] == 10:
                break
            at = struct.unpack_from(">I", p1, at + 2)[0] if p1[at] == 4 else at + size[p1[at]]
    return commands


def on_a_path(fields, rng, commands):
    """The actor somewhere on one of the paths, mostly on a line or a bend, at any speed up to 16 pixels"""
    actor = int(fields[2], 16) & 0xFFFF
    at = rng.choice([at for at, command in commands.items() if command in (1, 2, 3) or rng.random() < 0.3])
    speed, gone = rng.choice((0, 0x80, 0x400, 0x500, rng.randrange(0x1000))), rng.choice((0, 0, rng.randrange(0x100000), rng.randrange(1 << 24)))
    values = {0x98: struct.pack(">I", at), 0x9C: struct.pack(">I", gone << 8), 0xA0: struct.pack(">H", speed), 0xA2: struct.pack(">H", rng.randrange(256) << 8)}
    return [f"{actor + start + i:x}={byte:x}" for start, data in values.items() for i, byte in enumerate(data)]


def near_the_players(fields, rng):
    """The actor moved to a player or to an edge of the screen, with its own values for the routines that aim (0x08C6B6)"""
    ram, actor = image_of(" ".join(fields)), int(fields[2], 16) & 0xFFFF
    x, y = struct.unpack_from(">HxxH", ram, rng.choice((0x1494, 0x153C)) + 0x3C) if rng.random() < 0.6 else (rng.choice((0, 0x140)), rng.randrange(0x100, 0x200))
    x, y = x + rng.randrange(-90, 90), y + rng.randrange(-60, 60)
    changes = {0x3C: x >> 8, 0x3D: x, 0x40: y >> 8, 0x41: y, 0x13: ram[actor + 0x13] & 0xFC | rng.randrange(4)}
    for at, value in ((0x44, x + rng.randrange(-3, 4)), (0x48, y + rng.randrange(-3, 4)), (0x82, rng.randrange(0x140)), (0x86, rng.randrange(-4, 4)),
                      (0x8C, rng.randrange(0x140)), (0x8E, rng.randrange(0x100, 0x200)), (0x90, rng.choice((0, rng.randrange(0x80))))):
        changes[at], changes[at + 1] = value >> 8, value
    changes[0x7E] = rng.choice((0, 1, 0xFF))
    return [f"{actor + at:x}={value & 0xFF:x}" for at, value in changes.items()]


def beside_a_target(fields, rng):
    """The attacker moved to somebody who can be hit"""
    ram, actor = image_of(" ".join(fields)), int(fields[2], 16) & 0xFFFF
    targets = [at for at in range(0x10A4, 0x7000, 0xA8) if at != actor and struct.unpack_from(">I", ram, at + 0x50)[0] and struct.unpack_from(">I", ram, at)[0] != 0x214A]
    if not targets:
        return []
    x, y = struct.unpack_from(">HxxH", ram, rng.choice(targets) + 0x3C)
    place = struct.pack(">HxxH", (x + rng.randrange(-40, 40)) & 0xFFFF, (y + rng.randrange(-40, 40)) & 0xFFFF)
    return [f"{actor + 0x3C + i:x}={place[i]:x}" for i in (0, 1, 4, 5)]


def moved_layer(fields, rng):
    """A background layer that has a map, and what makes it scroll by a few cells either way"""
    ram = image_of(" ".join(fields))
    layers = [at for at in (0xC538, 0xD5BE, 0xE644, 0xE6CA) if struct.unpack_from(">I", ram, at + 0x2C)[0]]
    if not layers:
        return 0xC538, []
    layer, changes = rng.choice(layers), {}
    for at, start in ((0x34, -0x400000), (0x36, 0x800000)):
        position = struct.unpack_from(">i", ram, layer + (0x14 if at == 0x34 else 0x18))[0]
        cell = (start - position) >> 20
        before = cell + rng.choice((0, 0, 1, -1, 1, -1, 2, -3, rng.randrange(-32, 32)))
        changes.update(enumerate(struct.pack(">h", max(-0x8000, min(0x7FFF, before))), layer + at))
    return layer, [f"{at:x}={byte:x}" for at, byte in changes.items()]


def something_to_show(routine, fields, rng):
    """Sprite lists, new palettes or layers as the root and the VBlank interrupt may find them"""
    ram = image_of(" ".join(fields))
    second = ram[0x6656] >= 0x80            # the actors draw into the second list, the first one is staged
    lists, changes = ((0x7C2E, 0x6658) if second else (0x6658, 0x7C2E)), []
    if routine == 0x07EC2C:
        changes += [(lists[1] + 0x15D4, 0)]
    elif routine == 0x07F9C4:
        changes += [(lists[1] + 0x15D4, rng.choice((0xFF, 0xFF, 0xFF, 0)))]
        for column in range(0, min(struct.unpack_from(">H", ram, lists[1] + 0x11D0)[0], 0x11D0), 12):
            if rng.random() < 0.3:          # it was past the last frame's sprites, so the root has not sent its tiles
                changes += [(lists[1] + column + 2, ram[lists[1] + column + 2] & 0xBF)]
    elif routine == 0x0845AE:
        changes += [(0xC247, rng.choice((0xFF, 0xFF, 0))), (0xC246, rng.choice((0, 0xFF))), (0xC244, rng.choice((0, 0, 0, 0x20))), (0xC245, 0)]
        changes += [(0xA21A + 32 * rng.randrange(256), rng.choice((0x80, 0xC5))) for _ in range(rng.randrange(40))]
    else:
        for layer in (0xC538, 0xD5BE, 0xE644, 0xE6CA):
            changes += [(layer + 0x80, rng.choice((1, 1, 0))), (layer + 0x82, rng.randrange(256)), (layer + 0x83, rng.randrange(256))]
    if routine in (0x07EC2C, 0x07F9C4):     # either direction, and as many sprites as the last frame may have left
        changes += [(0x6657, rng.choice((0, 0xFF)))]
        for layer in (0x9204, 0x920E):
            low, high = struct.unpack_from(">HH", ram, layer)
            if low < high:
                end = rng.randint(low, high)
                changes += [(layer + 8, end >> 8), (layer + 9, end & 0xFF)]
    return [f"{at:x}={value:x}" for at, value in changes]


def shared_cases(cases, seed):
    """The same images, for the shared routines by themselves"""
    rng, made, vehicles, boxes, around, paths = random.Random(seed), [], [], attack_boxes(), actor_boxes(), path_scripts()
    for fields in map(str.split, cases):        # the record with the wheels: +0x88 of the player's vehicles, +0x78 of the enemy tank
        at = 0x88 if 0x087000 <= int(fields[1], 16) < 0x089000 else 0x78 if 0x033000 <= int(fields[1], 16) < 0x035000 else None
        if at:
            record = struct.unpack_from(">I", image_of(" ".join(fields)), (int(fields[2], 16) & 0xFFFF) + at)[0]
            if 0x100000 <= record < 0x10C000 and record % 2 == 0:
                vehicles.append((fields, record))
    for number, case in enumerate(cases):
        routine = sorted(SHARED)[number % len(SHARED)]
        fields, takes = case.split(), SHARED[routine]
        if takes == "box":
            part, registers, fields = rng.choice(boxes), [], fields + (beside_a_target(fields, rng) if rng.random() < 0.8 else [])
        elif takes == "player":
            part, registers = rng.choice((0x101494, 0x10153C)), []
        elif takes == "reach":
            part, registers, fields = rng.choice(around), [], fields + near_the_players(fields, rng)
        elif takes == "path":
            part, registers, fields = 0x1015E4, [], fields + on_a_path(fields, rng, paths)
        elif takes == "node":
            part, registers = int(fields[2], 16) + 0x28, []
        elif takes == "palette":
            ram, part = image_of(" ".join(fields)), 0x1015E4
            held = [struct.unpack_from(">I", ram, at + 2)[0] for at in range(0x921A, 0xA21A, 16) if struct.unpack_from(">H", ram, at)[0]]
            registers = [(rng.choice(held) - 0x200000) // 32 if held and rng.random() < 0.6 else rng.randrange(0x800), rng.choice((0, 0, 1))]
            fields = fields + [f"{(int(fields[2], 16) & 0xFFFF) + 0x1B:x}={rng.randrange(4):x}"]
        elif takes == "display":
            part, registers, fields = 0x1015E4, [0, 0, 0, 0, 0, rng.choice((0, 0xF8, rng.randrange(256)))], fields + something_to_show(routine, fields, rng)
        elif takes == "layer":
            part, changes = moved_layer(fields, rng)
            part, registers, fields = 0x100000 + part, [], fields + changes
        elif takes == "part":
            if not vehicles:
                continue
            (fields, part), registers = rng.choice(vehicles), []
        elif takes == "track":
            fields, registers = fields[:2] + [rng.choice(("101494", "10153c"))] + fields[3:], []
            part = int(fields[2], 16) + 0x86
        else:
            part, registers = (int(fields[2], 16) & 0xFFFF00) + 0x100, takes(rng)
        made.append(f"s{number} {routine:x} {fields[2]} {part:x} {' '.join(fields[4:])} "
                    + " ".join(f"r{index}={value:x}" for index, value in enumerate(registers)).strip())
    return made


def item_cases(cases, seed, count):
    """Every item of the ROM's table (0x05F1DA) in the hands of player 1, player 2, both or a third (+0x78), the two coins more
    often than the rest.

    An item that waits (0x05DDB4, 0x05DDDC) takes the place of the actor in one of the images, so that the players are as different as
    those are. What the pickup callbacks 0x05D182..0x05D51D look at is made up: the time since the last coin and the length of the chain,
    weapon, grenades, ammunition, a vehicle, what the player has turned into, the mission."""
    p1 = P1.read_bytes()
    states = [case.split() for case in cases if case.split()[3] == "-"]
    items = [fields for fields in states if int(fields[1], 16) in (0x5DDB4, 0x5DDDC)]
    names = []
    for name, place in sorted({(fields[4], fields[2]) for fields in states}):
        with (ROOT / name).open("rb") as image:
            image.seek(0xC360)
            if image.read(4) != bytes(4):                   # a scene with a terrain table
                names.append((name, place))
    if not items:
        raise SystemExit("FAIL: no case with an item (0x05DDB4 or 0x05DDDC)")
    descriptors = [at for at in range(0x5F1DA, 0x5F8CA, 0x18)]
    rng, made = random.Random(seed), []
    for number in range(count):
        item, (name, place) = rng.choice(items), rng.choice(names)
        with (ROOT / item[4]).open("rb") as image:
            image.seek(int(item[2], 16) & 0xFFFF)
            fields = bytearray(image.read(0xA8))
        ram, actor = (ROOT / name).read_bytes(), int(place, 16) & 0xFFFF
        fields[4:16] = ram[actor + 4:actor + 16]            # neighbours and parent stay
        kind, taker, near = rng.choice((number % len(descriptors), number % len(descriptors), 13, 14)), rng.choice((0, 0, 1, 1, 2)), rng.random() < 0.15
        x, y = struct.unpack_from(">HxxH", ram, (0x153C if taker == 1 else 0x1494) + 0x3C)

        def put(at, form, *values):
            struct.pack_into(form, fields, at, *values)
        fields[0x1C], fields[0x7E], fields[0x78] = 0xFF, 0, taker == 2
        fields[0x79] = 0x0F <= kind < 0x15 and rng.random() < 0.5
        put(0x3C, ">HHHH", (x + rng.randint(-12, 12)) & 0xFFFF, 0, (y + rng.randint(-12, 12)) & 0xFFFF, 0)
        put(0x6C, ">HH", kind, rng.choice((2, 30, 600, 0xFFFF)))
        put(0x72, ">HHH", rng.choice((1, 2, 30)), rng.randrange(4) if kind == 14 else 0, 0)        # the phases of a coin that bounces
        put(0x30, ">ii", rng.choice((0, rng.randint(-4 << 16, 4 << 16))), rng.choice((0, rng.randint(-8 << 16, 8 << 16))))
        put(0x80, ">I", descriptors[kind])
        now = rng.choice((0x20, 0x1234, 0x10007))
        values = {actor: bytes(fields), 0x5C6A: struct.pack(">I", now), 0x5C98: bytes(rng.random() < 0.2 for _ in range(2)),
                  0x5C6E: struct.pack(">III", *(now - rng.choice((0, 1, 7, 14, 15, 16, 32)) for _ in range(3))),
                  0x5C86: struct.pack(">HHH", *(rng.randrange(0, 0x2C, 4) for _ in range(3))),
                  0xC346: bytes([*(rng.randrange(6) for _ in range(2)), *(rng.choice((0, 10, 88, 89, 90, 98, 99)) for _ in range(2)),
                                 *(rng.randrange(5) for _ in range(2))]),
                  0xC34C: struct.pack(">HHHH", *(rng.choice((0, 1, 99, 799, 899, 900, 989, 990, 998, 999)) for _ in range(2)),
                                      *(rng.choice((0, 0x100, 0x600, 0x67F, 0x680, 0x700)) for _ in range(2)))}
        for player in (0, 1):
            if player == taker or taker != 2 and near:
                values[0x5CC6 + player * 8] = struct.pack(">hhhh", -8, 0, 16, 32)
                if near:
                    values[0x1494 + player * 0xA8 + 0x3C] = struct.pack(">HHHH", x, 0, y, 0)
            if rng.random() < 0.5:                          # as usual, a mummy, fat or something else, and about to change
                values[0x1494 + player * 0xA8 + 0x91] = bytes((rng.randrange(4), rng.randrange(3), rng.randrange(2)))
            if rng.random() < 0.4:                          # in a vehicle, damaged or not
                vehicle = 0xE882 + player * 0x24
                values[vehicle] = struct.pack(">H", 0x1494 + player * 0xA8)
                values[vehicle + 0x14] = struct.pack(">HHH", 0x30, rng.choice((0, 0x10)), rng.choice((0, 0x10, 0x2F, 0x30)))
                values[vehicle + 0x21] = bytes((rng.choice((0, 1, 2, 3, 4)),))
        if rng.random() < 0.4:
            values[0xC31E] = struct.pack(">H", rng.choice((1, 2, 3, 3, 4, 5, 6)))
        if rng.random() < 0.1:
            values[0x5AD0] = struct.pack(">H", min(struct.unpack_from(">H", ram, 0x5AD0)[0], rng.randrange(0x30)))
        state = rng.choice((0x5DDB4, 0x5DDDC))
        values[actor] = struct.pack(">I", state) + values[actor][4:]
        changes = {at + i: byte for at, data in values.items() for i, byte in enumerate(data) if ram[at + i] != byte}
        made.append(f"i{number} {state:x} {place} - {name} " + " ".join(f"{at:x}={byte:x}" for at, byte in changes.items()))
    return made


CASE = re.compile(r"\S+ [0-9a-f]+ [0-9a-f]+ (-|[0-9a-f]+) \S+( [0-9a-f]+=[0-9a-f]+| r[0-7]=[0-9a-f]+)*", re.IGNORECASE)


def in_parts(cases, jobs, run):
    with ThreadPoolExecutor(jobs) as pool:
        return [line for part in pool.map(run, range(jobs), [cases[index::jobs] for index in range(jobs)]) for line in part]


def random_cases(cases, count, seed, jobs, program):
    """`count` changed states for every routine, whatever they do: the search keeps only what takes a new branch, and so never
    tries again how branches go together."""
    listing = OUTPUT / "random.txt"
    listing.write_text("\n".join(cases) + "\n")

    def part(index, _):
        result = subprocess.run([program, "random", P1, P2, listing, str(count), str(index), str(jobs), str(seed)], cwd=ROOT,
                                capture_output=True, text=True, timeout=1800)
        print(result.stderr.strip().splitlines()[-1] if result.returncode == 0 else f"part {index}: ended with {result.returncode:#x}", flush=True)
        return [line for line in result.stdout.splitlines() if CASE.fullmatch(line)]
    return in_parts(cases, jobs, part)


def search(cases, seconds, jobs, program, each):
    listing = OUTPUT / "search.txt"
    listing.write_text("\n".join(cases) + "\n")

    def part(index):
        found, end = [], time.time() + seconds
        while (left := end - time.time()) > 2:      # made-up states can break the process: go on from the same start then
            result = subprocess.run([program, "search", P1, P2, listing, str(int(left)), str(index), str(jobs), *["each"] * each], cwd=ROOT,
                                    capture_output=True, text=True, timeout=seconds + 120)
            found += [line for line in result.stdout.splitlines() if CASE.fullmatch(line)]     # a crash cuts the last line
            faults.update({line.split(": ")[0]: line for line in result.stderr.splitlines() if " in routine " in line})
            print(result.stderr.strip().splitlines()[-1] if result.returncode == 0 else f"part {index}: ended with {result.returncode:#x}", flush=True)
            if result.returncode == 0:
                break
        return found
    faults = {}
    with ThreadPoolExecutor(jobs) as pool:
        found = [line for lines in pool.map(part, range(jobs)) for line in lines]
    by_routine = {line.split(" in routine ")[1].split(":")[0]: line for line in faults.values()}
    print(f"{len(by_routine)} routines used an address outside the machine's memory in a made-up state")
    for line in by_routine.values():
        print("   " + line)
    return found


def run_native(cases, jobs, program):
    def run(index, part):
        if len(part) > 400:
            return [line for at in range(0, len(part), 400) for line in run(index, part[at:at + 400])]
        listing = OUTPUT / f"native_{index}.txt"
        listing.write_text("\n".join(part) + "\n")
        try:
            result = subprocess.run([program, "run", P1, P2, listing], cwd=ROOT, capture_output=True, text=True, timeout=2 + len(part) / 50)
        except subprocess.TimeoutExpired:       # a made-up state can keep a loop from ending: find it, go on with the others
            if len(part) == 1:
                return [f"{part[0].split(' ', 1)[0]} {NO_END} 0 0 changed vram edges"]
            half = len(part) // 2
            return run(index, part[:half]) + run(index, part[half:])
        lines = result.stdout.splitlines()
        if len(lines) != len(part):
            if result.returncode & 0xFFFFFFFF != STACK_FULL:
                raise SystemExit(f"FAIL: native code crashed (exit {result.returncode & 0xFFFFFFFF:#x}) in: {part[len(lines)]}")
            stuck = f"{part[len(lines)].split(' ', 1)[0]} {NO_END} 0 0 changed vram edges"
            return lines + [stuck] + (run(index, part[len(lines) + 1:]) if len(lines) + 1 < len(part) else [])
        return lines
    return in_parts(cases, jobs, run)


def run_mame(cases, jobs, args):
    def run(index, part):
        if not part:
            return []
        folder = OUTPUT / f"mame_{index}"
        for name in ("cfg", "nvram", "snap"):
            (folder / name).mkdir(parents=True, exist_ok=True)
        listing, output = folder / "cases.txt", folder / "out.txt"
        # The runner wants numbers for names.
        listing.write_text("".join(f"{number} {line.split(' ', 1)[1]}\n" for number, line in enumerate(part)))
        output.unlink(missing_ok=True)
        env = clean_reference_environment()
        env.update(MSLUG_CASES=str(listing), MSLUG_OUT=str(output))
        ended = subprocess.run([str(args.mame), "mslug2", "-noreadconfig", "-rompath", str(args.rompath), "-cfg_directory", str(folder / "cfg"),
                        "-nvram_directory", str(folder / "nvram"), "-nonvram_save", "-snapshot_directory", str(folder / "snap"),
                        "-video", "none", "-sound", "none", "-skip_gameinfo", "-nothrottle", "-seconds_to_run", str(60 + len(part)),
                        "-autoboot_script", str(ROOT / "tools/reference_branches.lua"), "-autoboot_delay", "0"],
                       cwd=ROOT, env=env, capture_output=True, timeout=120 + len(part) // 8)
        lines = output.read_text().splitlines() if output.exists() else []
        if len(lines) < len(part) and ended.returncode & 0xFFFFFFFF == ACCESS_VIOLATION and output.exists():
            # A made-up state can aim so far beside the ROMs that MAME itself crashes: go on behind it.
            lines = [line for line in lines if " edges" in line]
            stuck = f"0 {MAME_CRASHED} 0 0 changed vram edges"
            done = [f"{case.split(' ', 1)[0]} {line.split(' ', 1)[1]}" for case, line in zip(part, lines + [stuck])]
            return done + run(index, part[len(lines) + 1:])
        if ended.returncode or len(lines) != len(part):
            raise SystemExit(f"FAIL: MAME returned {len(lines)} of {len(part)} cases (exit {ended.returncode & 0xFFFFFFFF:#x}); next: {part[len(lines)][:200]}")
        return [f"{case.split(' ', 1)[0]} {line.split(' ', 1)[1]}" for case, line in zip(part, lines)]
    return in_parts(cases, jobs, run)


def parse(line):
    """name, status, A6, changed bytes, display writes, edges, cycles"""
    head, rest = line.split(" changed", 1)
    changed, rest = rest.split(" vram", 1)
    drawn, _, edges = rest.partition(" edges")
    name, status, a6, cycles = head.split()
    return (name, int(status), int(a6, 16), dict(tuple(int(part, 16) for part in item.split("=")) for item in changed.split()), drawn.split(), edges,
            int(cycles))


def image_of(case):
    fields = case.split()
    ram = bytearray((ROOT / fields[4]).read_bytes())
    ram[0xF100:0xF300] = bytes(0x200)
    for item in fields[5:]:
        at, value = item.split("=")
        if at[0] != "r":
            ram[int(at, 16)] = int(value, 16)
    return ram


def compare(case, reference, native):
    """None when both agree, otherwise (kind, what differs)."""
    _, status, a6, changed, drawn, _, cycles = parse(reference)
    _, native_status, native_a6, native_changed, native_drawn, _, native_cycles = parse(native)
    if native_status == 2:
        return "no translation", ""
    if native_status == NO_END and status != 255:
        return "DIFF", f"native code does not end, the original does (status {status})"
    if status == ERROR_STOP and native_status:
        return None
    if status and native_status:
        return "both refuse", f"exception {status}"
    if status:
        return "only the original fails", f"exception {status}"
    if native_status:
        return "native declines", ""
    if a6 != native_a6:
        return "DIFF", f"A6 {a6:06x}/{native_a6:06x}"
    if changed != native_changed:
        wrong = sorted(at for at in changed.keys() | native_changed.keys() if changed.get(at) != native_changed.get(at)
                       and at not in IGNORED and at not in SYSTEM_OWN)
        if wrong:
            ram = image_of(case)
            for at, value in changed.items():
                ram[at] = value
            unread = queued_garbage(ram)
            before = image_of(case)
            wrong = [at for at in wrong if at not in unread]
            # A full display list: 0x07A8E4 and 0x07A8F6 return without the second bank of P2, whose number is in 0x100014, so the
            # original reads its scripts, and would run its random numbers, from the first one. No game goes on from there.
            # An image from after such a frame still has that number: native code follows it, MAME begins every case with the second bank.
            if wrong and (0x14 in changed and ram[0x15] & 7 != 1 or before[0x15] & 7 != 1):
                return "the original loses its ROM bank", f"0x100014: {ram[0x14]:02x}{ram[0x15]:02x}"
            if wrong:
                actor = int(case.split()[2], 16) & 0xFFFF
                return "DIFF", " ".join((f"+{at - actor:02x}" if actor <= at < actor + 0xA8 else f"{0x100000 + at:06x}")
                                        + f":{changed.get(at, before[at]):02x}/{native_changed.get(at, before[at]):02x}" for at in wrong[:10])
    if drawn != native_drawn:
        first = next((i for i, (x, y) in enumerate(zip(drawn, native_drawn)) if x != y), min(len(drawn), len(native_drawn)))
        return "DIFF", f"display write {first} of {len(drawn)}/{len(native_drawn)}"
    routine = int(case.split()[1], 16)
    cycles += READS_FIRST.get(routine, 0)
    if case.split()[3] != "-" and routine in SHARED and native_cycles not in (0, cycles):       # 0: not known
        return "DIFF", f"cycles {cycles}/{native_cycles}"
    return None


def branches(rom, graph):
    """Both outcomes of every conditional branch, but for a loop of one instruction, which looks like no step at all."""
    found = []
    for address, length in graph.code.items():
        text = rom.at(address)[1]
        if rom_graph.CONDITIONAL.match(text.split()[0]):
            found += [(address, target) for target in rom_graph.flow(address, length, text)[0] if target != address]
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("cases", nargs="*", type=Path)
    parser.add_argument("--search", type=float, metavar="SECONDS")
    parser.add_argument("--each", action="store_true", help="count what the search finds for every state and callback by itself, not once for "
                        "the whole program: longer, and many more cases")
    parser.add_argument("--sprites", type=int, metavar="SEED", help="instead of the cases, draw every sprite of the ROM on the first one's image")
    parser.add_argument("--platforms", type=int, metavar="SEED", help="instead of the cases, put moving platforms beside the actors of those that "
                        "use the terrain")
    parser.add_argument("--items", type=int, metavar="SEED", help="instead of the cases, let the players pick up every item in their images")
    parser.add_argument("--shared", type=int, metavar="SEED", help="instead of the cases, run the shared routines that count their cycles by "
                        "themselves on the same images, with --platforms if that is given too")
    parser.add_argument("--count", type=int, default=30000, help="cases for --platforms and --items")
    parser.add_argument("--random", type=int, metavar="COUNT", help="instead of the cases, COUNT made-up states for each of their routines")
    parser.add_argument("--seed", type=int, default=1, help="for --random")
    parser.add_argument("--keep", type=Path, help="write the cases that agree and take branches no earlier case took")
    parser.add_argument("--next", type=Path, help="write the cases for the next search: x those at a branch still missing, k the others")
    parser.add_argument("--missing", type=Path, help="write the branches nothing took")
    parser.add_argument("--why", type=Path, nargs="?", const=OUTPUT / "open.txt", metavar="FILE", help="look for the reasons why nothing took them "
                        "(tools/prove_branches.py, about two minutes) and write those without one")
    parser.add_argument("--show", type=int, default=12, metavar="N", help="routines to list for each kind of problem")
    parser.add_argument("--jobs", type=int, default=9)
    parser.add_argument("--build", type=Path, default=ROOT / "build/Release")
    parser.add_argument("--mame", type=Path, default=DEFAULT_MAME)
    parser.add_argument("--rompath", type=Path, default=DEFAULT_ROMS)
    args = parser.parse_args()
    check_roms(args.rompath)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    cases = []
    for path in args.cases or sorted((OUTPUT / "cases").glob("*.txt")):
        cases += image_cases([path]) if path.is_dir() else [line for line in path.read_text().splitlines() if line.strip()]
    if not cases:
        raise SystemExit("FAIL: no case")
    for case in cases:
        if not CASE.fullmatch(case.strip()):
            raise SystemExit(f"FAIL: no valid case: {case[:200]}")
    if args.sprites is not None:
        cases = sprite_cases(next(case for case in cases if case.split()[3] == "-").split()[4], args.sprites)
    if args.platforms is not None:
        cases = platform_cases(cases, run_mame(cases, args.jobs, args), args.platforms, args.count)
    if args.shared is not None and args.sprites is not None:
        cases = [case.replace(" 4d4cc ", " 2a4e ", 1).replace(" - ", " 0 ", 1) for case in cases]
    elif args.shared is not None:
        cases = shared_cases(cases, args.shared)
    if args.items is not None:
        cases = item_cases(cases, args.items, args.count)
    if args.random:
        cases = random_cases(cases, args.random, args.seed, args.jobs, args.build / "branch_search.exe")
    if args.search:
        cases += search(cases, args.search, args.jobs, args.build / "branch_search.exe", args.each)
    cases = [f"c{number} {case.split(' ', 1)[1]}" for number, case in enumerate(cases)]

    began = time.time()
    with ThreadPoolExecutor(2) as pool:
        reference = pool.submit(run_mame, cases, args.jobs, args)
        native = {line.split(" ", 1)[0]: line for line in run_native(cases, 2, args.build / "branch_run.exe")}
        reference = {line.split(" ", 1)[0]: line for line in reference.result()}
    problems = collections.defaultdict(lambda: collections.defaultdict(list))
    taken, news, agreed = set(), [], 0
    runs = collections.defaultdict(list)        # instruction -> cases that were the first of their MAME to go on from it
    for case in cases:
        name = case.split(" ", 1)[0]
        problem = compare(case, reference[name], native[name])
        if problem and int(case.split()[1], 16) in FROM_ELSEWHERE:
            problem = "needs the actor before it", problem[1]
        if problem:
            problems[problem[0]][case.split()[1]].append((case, problem[1]))
            continue
        agreed += 1
        edges = {tuple(int(part, 16) for part in edge.split(">")) for edge in parse(reference[name])[5].split()}
        for address in {edge[0] for edge in edges}:
            runs[address].append(case)
        if args.each or not edges <= taken:
            news.append(case)
            taken |= edges
    rom, graph = rom_graph.whole()
    wanted = branches(rom, graph)
    by_cases = sum(edge in taken for edge in wanted)
    for path in sorted((OUTPUT / "plays").glob("*.txt")):
        taken |= {tuple(int(part, 16) for part in line.split(">")) for line in path.read_text().split()}
    done = [edge for edge in wanted if edge in taken]
    ran = {address for edge in taken for address in edge if address in graph.code}
    print(f"{len(cases)} cases in {time.time() - began:.0f} s: {agreed} agree")
    print(f"instructions run in them and in whole games: {len(ran)} of {len(graph.code)} ({len(ran) / len(graph.code):.1%}); "
          f"branch outcomes: {len(done)} of {len(wanted)} ({len(done) / len(wanted):.1%}; {by_cases} of them in cases)")
    if args.keep:
        args.keep.write_text("\n".join(news) + "\n")
        print(f"{len(news)} cases kept in {args.keep}")
    missing = sorted(set(wanted) - taken)
    if args.missing:
        args.missing.write_text("".join(f"{a:x} {b:x}\n" for a, b in missing))
    if args.next:
        aims = {case for a, _ in missing for case in runs[a]}
        args.next.write_text("".join(("x " if case in aims else "k ") + case.split(" ", 1)[1] + "\n" for case in dict.fromkeys([*news, *sorted(aims)])))
        print(f"{len(aims)} cases run up to one of the {len(missing)} missing outcomes")
    for kind, found in sorted(problems.items()):
        print(f"{kind}: {sum(map(len, found.values()))} cases of {len(found)} routines")
        for pc, items in sorted(found.items(), key=lambda item: -len(item[1]))[:args.show]:
            print(f"  {pc:>6} x{len(items):<4} {items[0][1]}  [{' '.join(items[0][0].split()[1:])[:150]}]")
    if args.why and not prove_branches.report(missing, args.jobs, [edge for edge in wanted if edge in taken], args.why):
        raise SystemExit("FAIL: MAME took a way that tools/prove_branches.py says is impossible")
    if "DIFF" in problems:
        raise SystemExit("FAIL: native code and MAME differ")
    print("PASS")


if __name__ == "__main__":
    sys.exit(main())
