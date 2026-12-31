#!/usr/bin/env python3
"""Lists the functions of S4Editor.exe and the functions of S4_Main.exe with the same instructions.

usage: match_functions.py <S4Editor.exe> <S4_Main.exe> <output>

Addresses inside the image are masked before the comparison. Output, one function a line: address, bytes, instructions,
then the game addresses (at most four). A function start is a call or jump target or an address held in the image, 16-byte
aligned and behind padding, a return or a jump. A match says the code is equal, not that globals or callees are.
"""
import collections
import hashlib
import re
import struct
import sys

import capstone
import pefile


def load(path):
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    image = pe.get_memory_mapped_image()
    text = pe.sections[0]
    start, end = base + text.VirtualAddress, base + text.VirtualAddress + text.Misc_VirtualSize

    def cannot_be_fallen_into(address):
        at = address - base
        return image[at - 1] in (0x90, 0xCC, 0xC3) or image[at - 3] == 0xC2 or image[at - 5] == 0xE9 or image[at - 2] == 0xEB

    found = set()
    for offset in range(start - base, end - base - 4):
        if image[offset] in (0xE8, 0xE9):
            target = (base + offset + 5 + struct.unpack_from("<i", image, offset + 1)[0]) & 0xFFFFFFFF
            if start <= target < end and target % 16 == 0:
                found.add(target)
    for offset in range(start - base, len(image) - 3):
        value = struct.unpack_from("<I", image, offset)[0]
        if start < value < end and value % 16 == 0:
            found.add(value)
    starts = sorted(a for a in found | {start} if a == start or cannot_be_fallen_into(a))

    disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def mask(match):
        return "A" if base <= int(match.group(0), 16) < base + len(image) else match.group(0)

    functions = {}
    for index, address in enumerate(starts):
        stop = starts[index + 1] if index + 1 < len(starts) else end
        body = image[address - base : stop - base].rstrip(b"\x90\xcc")
        lines = [re.sub(r"0x[0-9a-f]+", mask, i.mnemonic + " " + i.op_str) for i in disassembler.disasm(body, address)]
        functions[address] = (len(body), len(lines), hashlib.md5("\n".join(lines).encode()).hexdigest())
    return functions


editor, game = load(sys.argv[1]), load(sys.argv[2])
by_hash = collections.defaultdict(list)
for address, (_, _, digest) in game.items():
    by_hash[digest].append(address)

with open(sys.argv[3], "w", newline="\n") as out:
    for address, (size, count, digest) in sorted(editor.items()):
        out.write("%06x %5d %4d %s\n" % (address, size, count, " ".join("%06x" % a for a in by_hash.get(digest, [])[:4])))
matched = [a for a, v in editor.items() if v[2] in by_hash]
print("%d functions, %d bytes; %d identical in the game, %d bytes"
      % (len(editor), sum(v[0] for v in editor.values()), len(matched), sum(editor[a][0] for a in matched)))
