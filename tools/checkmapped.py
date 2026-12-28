#!/usr/bin/env python3
"""Finds the hooks that must stay out on a mapped build: their rebuilt code reaches an exe address the table lacks.

usage: checkmapped.py <build/objs.rsp> <versions/Gold1508.inc> [output .inc] [--unknown list.txt]

Reads the COFF objects of the DLL. A function or table is unsafe if it names an address of S4R_ExeImage that
ExeImage.cpp's Translate() cannot resolve, or names an unsafe function or table (a call, or its address). The hook table
itself does not pass this on. Calls through vtables and pointers set at run time are not seen. With an output file the
exe addresses of the unsafe hooks are written there.
"""
import bisect
import collections
import re
import struct
import sys

EXE_BASE = 0x400000
DIR32, REL32 = 6, 20
HOOK_ENTRY, REPLACEMENT_AT = 24, 12  # struct hooks::Hook of dllmain.cpp
# Functions the other build does not have, which the rebuild reaches only behind a test of the running build. Their
# unsafety is not passed on to what names them. Add one only after checking every reference to it.
# Rebuilt functions that differ on the other build and are not ported yet: their hooks stay out there and the rebuild
# passes the address of the exe's own function instead (behind a test of the running build).
KEPT_ORIGINAL = {
    0x00548070: "random map parameters dialog procedure: several hundred instructions differ on 2.50.1508",
    0x00566BA0: "sound dialog procedure: relocated blocks on 2.50.1508",
}
GUARDED = {
    0x004DF860: "Mission CD 3 campaigns state: CStateMainMenu::HandleEvent tests the build, its constructor limits the "
                "kSubMenu index, and CStateXMD3Briefing is only reached from the Mission CD 3 states",
}


def parse(path):
    """(symbols by index, sections) of a COFF object; a section is (name, data, relocations)."""
    data = open(path, "rb").read()
    _, section_count, _, symbol_table, symbol_count, optional, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strings = symbol_table + 18 * symbol_count

    def name_of(raw):
        if raw[:4] != b"\0\0\0\0":
            return raw.rstrip(b"\0").decode("latin-1")
        at = strings + struct.unpack_from("<I", raw, 4)[0]
        return data[at : data.index(b"\0", at)].decode("latin-1")

    symbols, index = {}, 0
    while index < symbol_count:
        raw, value, section, _, storage, extra = struct.unpack_from("<8sIhHBB", data, symbol_table + 18 * index)
        symbols[index] = (name_of(raw), value, section, storage)
        index += 1 + extra
    sections = []
    for number in range(section_count):
        header = struct.unpack_from("<8sIIIIIIHHI", data, 20 + optional + 40 * number)
        count, offset = header[7], header[5]
        if header[9] & 0x01000000:  # more relocations than the header can count
            count, offset = struct.unpack_from("<I", data, offset)[0] - 1, offset + 10
        relocations = [struct.unpack_from("<IIH", data, offset + 10 * i) for i in range(count)]
        body = data[header[4] : header[4] + header[3]] if header[4] else b""
        sections.append((header[0].rstrip(b"\0").decode("latin-1"), body, relocations))
    return symbols, sections


listing = None
if "--unknown" in sys.argv:
    at = sys.argv.index("--unknown")
    listing = sys.argv[at + 1]
    del sys.argv[at : at + 2]
unknown = set()

with open(sys.argv[2]) as table:
    pairs = sorted((int(a, 16), int(b, 16)) for a, b in re.findall(r"\{0x([0-9A-F]{8}), 0x([0-9A-F]{8})\}", table.read()))
references = [a for a, _ in pairs]


def translate(address):
    """Whether Translate() of ExeImage.cpp knows the address."""
    if address < 0x401000:  # PE headers
        return True
    at = bisect.bisect_right(references, address) - 1
    if at < 0:
        return False
    if address - references[at] < 0x400:
        return True
    return (address >= 0x5C1000 and at + 1 < len(pairs)
            and pairs[at + 1][1] - pairs[at + 1][0] == pairs[at][1] - pairs[at][0])


with open(sys.argv[1]) as response:
    paths = [line.strip().strip('"').replace("\\\\", "/").replace("\\", "/") for line in response if ".o" in line]

# a node is (object, section, start): sections may hold several functions or variables, so they are split at their symbols
definitions = {}  # external symbol -> node
edges = []  # (node, object number, symbol index)
unsafe = {}  # node -> why
hooks = []  # (original address, object number, symbol index, name of the replacement)
objects = []
bounds = []  # per object: section number -> the offsets its symbols start at
bodies = []  # per object: section number -> (name, data)


def node_at(number, section, offset):
    starts = bounds[number].get(section)
    if not starts:
        return (number, section, 0)
    return (number, section, starts[max(bisect.bisect_right(starts, offset) - 1, 0)])


for number, path in enumerate(paths):
    symbols, sections = parse(path)
    objects.append(symbols)
    split = collections.defaultdict(set)
    for name, value, section, storage in symbols.values():
        if section > 0 and storage in (2, 3) and name[0] not in ".$" and not name.startswith("L"):
            split[section].add(value)
    bounds.append({section: sorted(values | {0}) for section, values in split.items()})
    bodies.append({n: body for n, (_, body, _) in enumerate(sections, 1)})
    for name, value, section, storage in symbols.values():
        if section > 0 and storage == 2:
            definitions.setdefault(name, node_at(number, section, value))
    for section_number, (_, body, relocations) in enumerate(sections, 1):
        # the hook table shares its section: its range runs up to the next symbol of the section
        here = sorted((value, name) for name, value, at, _ in symbols.values() if at == section_number)
        table = next(((value, min([v for v, _ in here if v > value] + [len(body)])) for value, name in here
                      if name == "_kHooks"), (0, 0))
        for offset, symbol, kind in relocations:
            if kind not in (DIR32, REL32):
                continue
            is_hook_table = table[0] <= offset < table[1]
            node = node_at(number, section_number, offset)
            if symbols[symbol][0] == "_S4R_ExeImage":
                address = (EXE_BASE + struct.unpack_from("<i", body, offset)[0]) & 0xFFFFFFFF
                if not is_hook_table and not translate(address):
                    unknown.add(address)
                    unsafe.setdefault(node, "names %08X" % address)
            elif is_hook_table:
                if (offset - table[0]) % HOOK_ENTRY == REPLACEMENT_AT:
                    original = struct.unpack_from("<I", body, offset - REPLACEMENT_AT)[0]
                    hooks.append((original, number, symbol, symbols[symbol][0]))
            else:
                addend = struct.unpack_from("<i", body, offset)[0] if kind == DIR32 else 0
                edges.append((node, number, symbol, addend))


def node_of(number, symbol, addend=0):
    name, value, section, storage = objects[number][symbol]
    if section > 0 and storage != 2:
        # a call distance holds no addend that says where in the section; a section symbol plus addend does
        return node_at(number, section, value + addend)
    return definitions.get(name)


referrers = collections.defaultdict(list)
for node, number, symbol, addend in edges:
    target = node_of(number, symbol, addend)
    if target is not None and target != node:
        referrers[target].append(node)
# a rebuilt function whose original differs in the other build (no entry for its hook) must not be called by the rest of
# the rebuild either: it would run the behaviour of 2.50.1516
differing = 0
for original, number, symbol, _ in hooks:
    target = node_of(number, symbol)
    if target is not None and original not in references:
        differing += target not in unsafe
        unsafe.setdefault(target, "differs %08X" % original)
direct = len(unsafe) - differing
guarded = {node_of(number, symbol) for original, number, symbol, _ in hooks if original in GUARDED or original in KEPT_ORIGINAL}
work = list(unsafe)
while work:
    target = work.pop()
    if target in guarded:
        continue
    for node in referrers[target]:
        if node not in unsafe:
            unsafe[node] = "through " + str(target)
            work.append(node)

listed = set(references)
left = sorted({original for original, number, symbol, _ in hooks
               if original in listed and (node_of(number, symbol) in unsafe or original in KEPT_ORIGINAL)})
print("objects %d, hooks read %d" % (len(paths), len(hooks)))
print("unsafe functions and tables: %d name an unknown address, %d are rebuilds of differing functions, %d with referrers"
      % (direct, differing, len(unsafe)))
print("hooks with a table entry to leave out: %d" % len(left))
if listing:
    with open(listing, "w") as out:
        out.write("".join("%08X\n" % a for a in sorted(unknown)))
if len(sys.argv) > 3:
    with open(sys.argv[3], "w", newline="\r\n") as out:
        out.write("/* generated by tools/checkmapped.py: hooks left out on a mapped build, their code reaches an address\n")
        out.write("   the table lacks. Addresses of 2.50.1516. Do not edit. */\n")
        out.write("inline constexpr uintptr_t kUnsafeOnMapped[] = {\n")
        for address in left:
            out.write("    0x%08X,\n" % address)
        out.write("    0,\n};\n")
