#!/usr/bin/env python3
"""usage: diffmapped.py <S4_Main.exe 1516> <S4_Main.exe 1508> [report.tsv]
       diffmapped.py <S4_Main.exe 1516> <S4_Main.exe 1508> --show <1516 address> <1508 address> [1508 length in hex]

For every hook whose function the address table (engine/versions/Gold1508.inc) does not list, finds the counterpart in the
other build by link order (it lies between the listed neighbours) and says how the two differ:
  same        identical once addresses are masked (the matcher missed it; a twin or a very short function)
  constants   same instructions, other numbers (text or dialog IDs, sizes, the save version)
  changed     instructions differ (ratio of equal ones)
  none        no candidate
Columns: 1516 address, class, 1508 candidate, ratio, differing numbers (1516>1508), hook name.
"""
import bisect
import difflib
import os
import re
import sys

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
known, other = (pefile.PE(p) for p in sys.argv[1:3])
images = [p.get_memory_mapped_image() for p in (known, other)]
md = Cs(CS_ARCH_X86, CS_MODE_32)
with open(os.path.join(ROOT, "main/src/engine/versions/Gold1508.inc")) as f:
    table = {int(a, 16): int(b, 16) for a, b in re.findall(r"\{0x([0-9A-F]{8}), 0x([0-9A-F]{8})\}", f.read())}
with open(os.path.join(ROOT, "main/src/dllmain.cpp"), encoding="latin-1") as f:
    hooks = {int(m.group(1), 16): m.group(2) for m in
             (re.match(r'\s*\{0x([0-9A-F]{8}), \{.*?"((?:\\.|[^"])*)"', line) for line in f) if m}


def call_targets(image):
    out = set()
    for at in range(0x1000, 0x1C0000):
        if image[at] == 0xE8:
            target = 0x400000 + at + 5 + int.from_bytes(image[at + 1:at + 5], "little", signed=True)
            if 0x401000 <= target < 0x5C1000:
                out.add(target)
    return out


def aligned_starts(image):
    """addresses behind padding or a return, 16 byte aligned"""
    return {0x400000 + at for at in range(0x1010, 0x1C0000, 16) if image[at - 1] in (0x90, 0xCC, 0xC3) or image[at - 3] == 0xC2}


starts_known = sorted(set(hooks) | call_targets(images[0]))
starts_other = sorted(call_targets(images[1]) | aligned_starts(images[1]) | set(table.values()))


def instructions(image, start, end):
    """(text with addresses masked, numbers) of each instruction, trailing padding removed"""
    out = []
    for ins in md.disasm(image[start - 0x400000:end - 0x400000], start):
        if ins.mnemonic in ("nop", "int3"):
            continue
        numbers = []

        def mask(m):
            value = int(m.group(0), 16)
            if 0x400000 <= value < 0xA80000:
                return "ADDRESS"
            numbers.append(value)
            return "N"

        text = ins.mnemonic + " " + re.sub(r"0x[0-9a-f]+|(?<![\w])\d+(?![\w])", lambda m: mask(m) if m.group(0).startswith("0x") else m.group(0), ins.op_str)
        out.append((text, tuple(numbers)))
    return out


def compare(a, size_a, b, limit):
    left = instructions(images[0], a, a + size_a)
    # the candidate ends at the first start behind it that gives about the same length
    best = None
    k = bisect.bisect_right(starts_other, b)
    for end in [e for e in starts_other[k:k + 40] if e <= max(limit, b + size_a * 2 + 64)][:12] or [b + size_a]:
        right = instructions(images[1], b, end)
        ratio = difflib.SequenceMatcher(None, [t for t, _ in left], [t for t, _ in right], autojunk=False).ratio()
        if best is None or ratio > best[0]:
            best = (ratio, right)
    ratio, right = best
    numbers = []
    if [t for t, _ in left] == [t for t, _ in right]:
        for (_, x), (_, y) in zip(left, right):
            numbers += ["%X>%X" % (p, q) for p, q in zip(x, y) if p != q]
        return ("constants" if numbers else "same"), 1.0, numbers
    return "changed", ratio, numbers


listed = sorted(a for a in table if 0x401000 <= a < 0x5C1000)

if len(sys.argv) > 4 and sys.argv[3] == "--show":
    # show <1516 address> <1508 candidate>: the two listings side by side, "!" where they differ
    a, b = (int(x, 16) for x in sys.argv[4:6])
    sizes = []
    for start, starts in ((a, starts_known), (b, starts_other)):
        k = bisect.bisect_right(starts, start)
        sizes.append(min((starts[k] if k < len(starts) else start + 0x400) - start, 0x3000))
    if len(sys.argv) > 6:
        sizes[1] = int(sys.argv[6], 16)
    listings = [["%06X %s" % (i.address, (i.mnemonic + " " + i.op_str)[:48]) for i in
                 md.disasm(images[n][start - 0x400000:start - 0x400000 + sizes[n]], start) if i.mnemonic not in ("nop", "int3")]
                for n, start in enumerate((a, b))]
    masked = [[t for t, _ in instructions(images[n], start, start + sizes[n])] for n, start in enumerate((a, b))]
    print("%-58s   %s" % ("2.50.1516", "2.50.1508"))
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, masked[0], masked[1], autojunk=False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            left = listings[0][i1 + k] if i1 + k < i2 else ""
            right = listings[1][j1 + k] if j1 + k < j2 else ""
            print("%-58s %s %s" % (left, " " if tag == "equal" else "!", right))
    sys.exit(0)

def check(path):
    """--check <pairs file>: rejects a pair whose 1508 function another 1516 address already has, whose referenced
    addresses contradict the table, or that breaks the link order"""
    pairs = []
    with open(path) as f:
        for line in f:
            fields = line.split("#")[0].split()
            if fields:
                pairs.append((int(fields[0], 16), int(fields[1], 16), line.rstrip("\n")))
    owners = {new: old for old, new in table.items()}
    good, bad = [], []
    for old, new, line in pairs:
        why = []
        if owners.get(new, old) != old:
            why.append("%08X already is %08X" % (new, owners[new]))
        k = bisect.bisect_right(starts_known, old)
        size = min((starts_known[k] if k < len(starts_known) else old + 0x400) - old, 0x3000)
        k = bisect.bisect_right(starts_other, new)
        size_new = min((starts_other[k] if k < len(starts_other) else new + size) - new, 0x3000)
        sides = []
        for n, (start, length) in enumerate(((old, size), (new, max(size_new, size)))):
            side = []
            for i in md.disasm(images[n][start - 0x400000:start - 0x400000 + length], start):
                if i.mnemonic in ("nop", "int3"):
                    continue
                addresses = [int(x, 16) for x in re.findall(r"0x[0-9a-f]+", i.op_str) if 0x401000 <= int(x, 16) < 0xA80000]
                side.append((i.mnemonic + " " + re.sub(r"0x[0-9a-f]+", lambda m: "A" if 0x401000 <= int(m.group(0), 16) < 0xA80000 else m.group(0), i.op_str), addresses, i.mnemonic))
            sides.append(side)
        for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [x[0] for x in sides[0]], [x[0] for x in sides[1]], autojunk=False).get_opcodes():
            if tag != "equal" or i2 - i1 < 3:
                continue
            for x, y in zip(sides[0][i1:i2], sides[1][j1:j2]):
                if x[2].startswith("j"):
                    continue  # jumps inside the function move with it
                for p, q in zip(x[1], y[1]):
                    if p in table and table[p] != q and not old <= p < old + size:
                        why.append("names %08X, table says %08X not %08X" % (p, table[p], q))
        low = max((a for a in table if 0x401000 <= a < old), default=None)
        high = min((a for a in table if old < a < 0x5C1000), default=None)
        order = (low is None or table[low] < new) and (high is None or new < table[high])
        if not order:
            why.append("order")
        (bad if why else good).append((old, new, line, why))
        owners.setdefault(new, old)
    print(len(good), "pairs pass,", len(bad), "questioned")
    for old, new, line, why in bad:
        print("  %08X %08X %s | %s" % (old, new, "; ".join(why[:3]), line.split("#")[-1][:60].strip()))
    with open(path + ".ok", "w") as out:
        out.write("".join(line + "\n" for _, _, line, _ in good))


if len(sys.argv) > 4 and sys.argv[3] == "--check":
    check(sys.argv[4])
    sys.exit(0)

rows = []
claimed = set(table.values())
for address in sorted(hooks):
    if address in table:
        continue
    k = bisect.bisect_right(starts_known, address)
    size = min((starts_known[k] if k < len(starts_known) else address + 0x400) - address, 0x3000)
    i = bisect.bisect_left(listed, address)
    low = table[listed[i - 1]] if i else 0x401000
    high = table[listed[i]] if i < len(listed) else 0x5C1000
    if high <= low:
        high = low + 0x4000
    # expected place: as far behind the previous listed function as in 1516
    guess = low + (address - listed[i - 1])
    candidates = [s for s in starts_other if low < s < high and s not in claimed]
    candidates.sort(key=lambda s: abs(s - guess))
    found = None
    for candidate in candidates[:12]:
        result = compare(address, size, candidate, high)
        if found is None or result[1] > found[1][1] or (result[1] == found[1][1] and result[0] == "same"):
            found = (candidate, result)
        if result[0] == "same":
            break
    if found is None or found[1][1] < 0.3:
        rows.append((address, "none", 0, 0.0, [], hooks[address]))
    else:
        rows.append((address, found[1][0], found[0], found[1][1], found[1][2], hooks[address]))
        if found[1][0] in ("same", "constants"):
            claimed.add(found[0])

counts = {}
for row in rows:
    key = row[1] if row[1] != "changed" else "changed >= 0.9" if row[3] >= 0.9 else "changed < 0.9"
    counts[key] = counts.get(key, 0) + 1
print(len(rows), "hooks without a table entry:", ", ".join("%s %d" % c for c in sorted(counts.items())))
if len(sys.argv) > 3:
    with open(sys.argv[3], "w") as out:
        for address, kind, candidate, ratio, numbers, name in rows:
            out.write("%08X\t%s\t%08X\t%.2f\t%s\t%s\n" % (address, kind, candidate, ratio, " ".join(numbers[:12]), name.split(" (0x")[0]))
