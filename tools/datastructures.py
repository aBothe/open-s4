#!/usr/bin/env python3
"""usage: datastructures.py <S4_Main.exe 2.50.1516> <data wipe log> ...

Groups the to-do dwords of the data wipe test by the structure they likely belong to: the nearest address at or below a
dword that the sources name with EXE_ADDRESS. Prints the groups by the number of accessed dwords. A guess: a member named
on its own splits its structure, and a gap without a named start joins two.
"""
import bisect
import collections
import glob
import os
import re
import sys

import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
pe = pefile.PE(sys.argv[1], fast_load=True)
data = next(s for s in pe.sections if s.Name.startswith(b".data"))
first = pe.OPTIONAL_HEADER.ImageBase + data.VirtualAddress
end = first + data.Misc_VirtualSize

named = {}
for path in glob.glob(os.path.join(HERE, "..", "main", "src", "**", "*.*"), recursive=True):
    if "versions" in path or not path.endswith((".cpp", ".hpp", ".h")):
        continue
    with open(path, encoding="latin-1") as source:
        for address in re.findall(r"EXE_ADDRESS\(\s*0x([0-9A-Fa-f]+)", source.read()):
            address = int(address, 16)
            if first <= address < end:
                named.setdefault(address, os.path.relpath(path, os.path.join(HERE, "..", "main", "src")).replace("\\", "/"))
starts = sorted(named)

groups = collections.defaultdict(set)
for path in sys.argv[2:]:
    with open(path, encoding="latin-1") as log:
        for address in re.findall(r"DATA [RW] ([0-9A-F]{8}) from", log.read()):
            address = int(address, 16) & ~3
            index = bisect.bisect_right(starts, address + 3) - 1
            if index >= 0:
                groups[starts[index]].add(address)
print("%d structures for %d dwords; the largest:" % (len(groups), sum(map(len, groups.values()))))
for start, dwords in sorted(groups.items(), key=lambda item: -len(item[1]))[:20]:
    print("  %08X  %4d dwords, span %6X  %s" % (start, len(dwords), max(dwords) + 4 - start, named[start]))
