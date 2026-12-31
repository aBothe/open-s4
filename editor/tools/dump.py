#!/usr/bin/env python3
"""Writes one annotated listing per function of S4Editor.exe.

usage: dump.py <S4Editor.exe> <S4_Main.exe> <output folder>

<folder>/functions.txt is the output of match_functions.py; <folder>/<address>.asm the listing of each function, with
import names, strings and the game functions that have the same instructions.
"""
import os
import re
import subprocess
import sys

import capstone
import pefile

exe, game, folder = sys.argv[1:4]
os.makedirs(folder, exist_ok=True)
index = os.path.join(folder, "functions.txt")
subprocess.run([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "match_functions.py"),
                exe, game, index], check=True)

pe = pefile.PE(exe)
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
imports = {i.address: e.dll.decode() + "!" + (i.name.decode() if i.name else "#%d" % i.ordinal)
           for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports}


def text_at(value):
    offset = value - base
    if 0 <= offset < len(image):
        end = image.find(b"\0", offset)
        text = image[offset:end]
        if 2 < len(text) < 120 and all(32 <= c < 127 or c in (9, 10) for c in text):
            return repr(text.decode())


disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for line in open(index):
    fields = line.split()
    address, size = int(fields[0], 16), int(fields[1])
    with open(os.path.join(folder, "%08x.asm" % address), "w", newline="\n") as out:
        out.write("; %08x, %d bytes; same instructions in S4_Main.exe: %s\n" % (address, size, " ".join(fields[3:]) or "none"))
        for i in disassembler.disasm(image[address - base : address - base + size], address):
            notes = []
            for match in re.findall(r"0x[0-9a-f]+", i.op_str):
                value = int(match, 16)
                note = imports.get(value) or text_at(value)
                if note:
                    notes.append(note)
            out.write("%08x  %-7s %s%s\n" % (i.address, i.mnemonic, i.op_str, "   ; " + " ".join(notes) if notes else ""))
