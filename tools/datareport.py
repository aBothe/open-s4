#!/usr/bin/env python3
"""usage: datareport.py <S4Rebuild.log> [...]

Summarises the "DATA" lines of the data wipe test (S4REBUILD_DATAWIPE, main/src/engine/DataWipe.cpp): the addresses of
the exe's writable data that were accessed, by the accessing module, in runs of neighbouring addresses.
"""
import collections
import re
import sys

found = collections.defaultdict(set)  # module -> addresses
for path in sys.argv[1:]:
    with open(path, errors="replace") as f:
        for match in re.finditer(r"DATA [RW] ([0-9A-F]{8}) from (.+?)\+[0-9A-F]+", f.read()):
            found[match.group(2)].add(int(match.group(1), 16) & ~3)
everything = set().union(*found.values()) if found else set()
print(len(everything), "dwords accessed")
for module, addresses in sorted(found.items(), key=lambda item: -len(item[1])):
    runs = []
    for address in sorted(addresses):
        if runs and address - runs[-1][1] <= 32:
            runs[-1][1] = address
            runs[-1][2] += 1
        else:
            runs.append([address, address, 1])
    print("\n%s: %d dwords in %d runs; the largest:" % (module, len(addresses), len(runs)))
    for first, last, count in sorted(runs, key=lambda run: -run[2])[:25]:
        print("  %08X-%08X %d" % (first, last + 3, count))
