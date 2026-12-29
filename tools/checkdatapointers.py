"""Exe data that still points at a global the rebuild has moved.

A move changes where the code finds a global, but a pointer to it in the exe's own data keeps the old address, and
whatever reads that pointer then reads memory nothing fills. This lists every aligned dword of the exe's data sections
that equals the first address of a moved object (the rows of kMovedRanges, the moved configuration variables and the keys
of MOVED in gen_initialisers.py). A hit is harmless only when nothing reads that pointer; a few are text or other numbers
that happen to have the value.

    python -I tools/checkdatapointers.py <S4_Main.exe>
"""
import pathlib
import re
import struct
import sys

import pefile

ROOT = pathlib.Path(__file__).resolve().parent.parent
moved = (ROOT / "main/src/engine/MovedGlobals.cpp").read_text(encoding="latin-1")
starts = {}
for address, name in re.findall(r'\{0x([0-9A-Fa-f]{8})u, 0x[0-9A-Fa-f]+u, "([^"]+)"\}', moved):
    starts[int(address, 16)] = name
block = moved[moved.index("kMovedConfigVariables[]"):]
for address in re.findall(r"0x([0-9A-Fa-f]{8})u", block[:block.index("};")]):
    starts[int(address, 16)] = "configuration variable"
for address in re.findall(r"MOVED\[0x([0-9A-Fa-f]+)\]", (ROOT / "tools/gen_initialisers.py").read_text(encoding="latin-1")):
    starts.setdefault(int(address, 16), "moved object")

image = pefile.PE(sys.argv[1], fast_load=True)
for section in image.sections:
    if section.Characteristics & 0x20000000:
        continue
    data = section.get_data()
    base = image.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
    for offset in range(0, len(data) - 3, 4):
        value = struct.unpack_from("<I", data, offset)[0]
        if value in starts:
            print("%08X -> %08X %s" % (base + offset, value, starts[value]))
