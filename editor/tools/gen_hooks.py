#!/usr/bin/env python3
"""Writes the hook table of S4EditorRebuild.dll from the lists editor/hooks/*.txt, with the first bytes read from the exe.

A line is "address | replacement | name"; "!include <header>" names the header that declares a replacement.

usage: gen_hooks.py <S4Editor.exe> <editor/hooks> <output HookTable.inc> <output HookIncludes.inc>
"""
import glob
import os
import sys

import pefile

exe, folder, output, includes_output = sys.argv[1:5]
pe = pefile.PE(exe)
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
assert pe.sections[0].Misc_VirtualSize == 0x43FE5, "not the S4Editor.exe the addresses are of"

rows, includes, taken = [], [], {}
for listing in sorted(glob.glob(os.path.join(folder, "*.txt"))):
    for line in open(listing, encoding="utf-8"):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("!include "):
            include = "#include " + line.split(None, 1)[1] + "\n"
            if include not in includes:
                includes.append(include)
            continue
        address, replacement, name = (part.strip() for part in line.split("|"))
        at = int(address, 16)
        assert at not in taken, "%08X is hooked twice: %s and %s" % (at, taken.get(at), listing)
        taken[at] = listing
        expected = ", ".join("0x%02X" % byte for byte in image[at - base : at - base + 5])
        rows.append('    {0x%08X, {%s}, reinterpret_cast<void *>(%s), "%s"},\n' % (at, expected, replacement, name))

with open(output, "w", newline="\n") as out:
    out.writelines(rows)
with open(includes_output, "w", newline="\n") as out:
    out.writelines(includes)
