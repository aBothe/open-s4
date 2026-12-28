#!/usr/bin/env python3
"""Lists the globals of the exe that can become variables of the rebuild (docs/independence.md, point 5).

usage: movable.py <S4_Main.exe 2.50.1516>

A candidate is zero when the game starts, is used by the sources only as GAME_VAR(<scalar type>, EXE_ADDRESS(a)) with one
type and no & or [ ] on it, has no other source address within 4 bytes, is referenced by no function of the exe that is
not hooked, and by no pointer in the data. Accesses through a lower base plus an index or a bulk copy cannot be seen
here, so a candidate is only proven by running with S4REBUILD_WATCHMOVED=1 (engine/MovedGlobals.cpp).
"""
import bisect
import collections
import os
import re
import struct
import sys

import capstone
import capstone.x86
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(HERE, "..", "main", "src")
SCALARS = {"uint32_t": 4, "int32_t": 4, "int": 4, "uint16_t": 2, "int16_t": 2, "uint8_t": 1, "int8_t": 1, "bool": 1,
           "char": 1, "float": 4, "DWORD": 4}

pe = pefile.PE(sys.argv[1])
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
data = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".data")
zero_start = base + data.VirtualAddress + data.SizeOfRawData
zero_end = base + data.VirtualAddress + data.Misc_VirtualSize
text_start = base + pe.sections[0].VirtualAddress
text_end = text_start + pe.sections[0].Misc_VirtualSize

uses = collections.defaultdict(list)  # address -> [(type or None, file, addressed)]
literals = set()
for folder, _, files in os.walk(SOURCES):
    if os.path.basename(folder) == "versions":
        continue
    for name in files:
        if not name.endswith((".cpp", ".hpp", ".h", ".inc")):
            continue
        with open(os.path.join(folder, name), encoding="latin-1") as source:
            text = re.sub(r"/\*.*?\*/|//[^\n]*", "", source.read(), flags=re.S)
        for match in re.finditer(r"(&\s*)?GAME_VAR\(\s*(?:::)?([A-Za-z_][\w:]*)\s*,\s*EXE_ADDRESS\(0x([0-9A-Fa-f]+)[uU]?\)\s*\)(\s*\[)?", text):
            address = int(match.group(3), 16)
            uses[address].append((match.group(2), name, bool(match.group(1) or match.group(4))))
        rest = re.sub(r"GAME_VAR\([^()]*EXE_ADDRESS\([^()]*\)\s*\)", "", text)
        for match in re.finditer(r"\b0x0{0,2}([456789A][0-9A-Fa-f]{5})(?=[uUlL]*(?![0-9A-Za-z_]))|_S4R_ExeImage\+0x([0-9A-Fa-f]+)", rest):
            literals.add(int(match.group(1), 16) if match.group(1) else base + int(match.group(2), 16))

with open(os.path.join(SOURCES, "dllmain.cpp"), encoding="latin-1") as source:
    hooks = {int(line[5:15], 16) for line in source if line.startswith("    {0x00")}
# a hook left out on 2.50.1508 runs the original there, so its function counts as original code too
left_out = os.path.join(HERE, "..", "docs", "gold1508-left-out.txt")
with open(left_out, encoding="latin-1") as source:
    hooks -= {int(m.group(1), 16) for m in re.finditer(r"^([0-9A-F]{8}) ", source.read(), re.M)}
with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as source:
    starts = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", source.read())]
starts = [s for s in starts if s < text_end]

# data addresses named by original code that can still run (any function without a hook), and by the data
disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
disassembler.skipdata = True
original = set()
for start, end in zip(starts, starts[1:] + [text_end]):
    if start in hooks:
        continue
    code = image[start - base : end - base]
    for offset in range(len(code) - 3):
        value = struct.unpack_from("<I", code, offset)[0]
        if zero_start <= value < zero_end:
            original.add(value)
for section in pe.sections[1:]:
    start, end = section.VirtualAddress, section.VirtualAddress + section.SizeOfRawData
    for offset in range(start, end - 3, 4):
        value = struct.unpack_from("<I", image, offset)[0]
        if zero_start <= value < zero_end:
            original.add(value)


def touched(address, size, others):
    return any(a in others for a in range(address - 3, address + size) if a != address) or (address in others)


everything = set(uses) | literals

# how the original as a whole reaches the area: directly, or from a base with a register
disassembler.detail = True
direct, bases = set(), []
for start, end in zip(starts, starts[1:] + [text_end]):
    for instruction in disassembler.disasm(image[start - base : end - base], start):
        if instruction.id == 0:
            continue
        for operand in instruction.operands:
            if operand.type == capstone.x86.X86_OP_MEM:
                value = operand.mem.disp & 0xFFFFFFFF
                if zero_start <= value < zero_end:
                    if operand.mem.base or operand.mem.index:
                        bases.append(value)
                    else:
                        direct.add(value)
            elif operand.type == capstone.x86.X86_OP_IMM:
                value = operand.imm & 0xFFFFFFFF
                if zero_start <= value < zero_end:
                    bases.append(value)  # an address taken: what follows it may be reached through it
bases.sort()
REACH = 0x1000


def behind_a_base(address):
    at = bisect.bisect_right(bases, address)
    return at > 0 and address - bases[at - 1] < REACH

# found written through another address by a watchpoint
WRITTEN = {0x006E7E4C}
candidates, reasons = [], collections.Counter()
for address, found in sorted(uses.items()):
    if not zero_start <= address < zero_end:
        continue
    types = {t for t, _, _ in found}
    if address in WRITTEN:
        reasons["written when watched"] += 1
    elif len(types) != 1 or next(iter(types)) not in SCALARS:
        reasons["not one scalar type"] += 1
    elif any(a for _, _, a in found):
        reasons["address taken or indexed"] += 1
    elif address in literals:
        reasons["also used as a plain address"] += 1
    elif any(a in everything for a in range(address - 3, address + SCALARS[next(iter(types))]) if a != address):
        reasons["overlaps another address"] += 1
    elif touched(address, SCALARS[next(iter(types))], original):
        reasons["original code or data names it"] += 1
    elif address not in direct:
        reasons["never accessed directly"] += 1
    elif behind_a_base(address):
        reasons["within 4 KB behind a base address"] += 1
    else:
        candidates.append((address, next(iter(types)), sorted({f for _, f, _ in found})))

zero_uses = sum(1 for a in everything if zero_start <= a < zero_end)
print("zero-filled area %08X-%08X; addresses of it in the sources: %d" % (zero_start, zero_end, zero_uses))
print("scalar GAME_VAR addresses refused:", dict(reasons))
print("movable:", len(candidates))
for address, kind, files in candidates:
    print("%08X %-8s %s" % (address, kind, " ".join(files[:4])))
