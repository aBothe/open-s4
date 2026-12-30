#!/usr/bin/env python3
"""Counts what S4Rebuild.dll and its sources still take from S4_Main.exe (docs/independence.md).

usage: independence.py <S4_Main.exe 2.50.1516> [--dll build/S4Rebuild.dll] [--list category] [--check] [--update]

The DLL is the measure. A fixed address of the exe is a dword inside the exe's image that has no base relocation: the
DLL's own addresses have one. Instruction immediates and displacements of the DLL's code and the aligned dwords of its
data sections are read, and what the exe's static initializers use as long as they run. Left out: the hook table (the addresses it patches), the tables of the wipe tests and of the
moved globals, and EXCLUDED. Each address is counted once, in the category the exe's own layout gives it:

  code       in .text
  unhooked   a function entry the sources name that has no hook: calling it runs the exe's code
  import     a slot of the exe's import address table
  vtable     the start of a vtable with a complete object locator
  constant   the rest of .rdata, and the initialised part of .data where the DLL never writes
  written, read, address
             other data, by what the DLL's instructions do with it; "address" = only passed around

--check fails when a figure is above tools/independence_baseline.json; --update writes the figures there, and refuses
a figure above it. --list prints the addresses of one category with the number of places that use each.
"""
import argparse
import bisect
import collections
import json
import os
import re
import struct
import sys

import capstone
import capstone.x86
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SOURCES = os.path.join(ROOT, "main", "src")
BASELINE = os.path.join(HERE, "independence_baseline.json")
CATEGORIES = ("code", "vtable", "written", "read", "address", "constant", "import")

# values inside the exe's range that are no address: {value: why}
EXCLUDED = {
    0x00400000: "image base: the exe is recognised and its header read",
    0x00800000: "bit flag",
    0x00810480: "bit mask: clang's bt test for the role ids 7, 10, 16 and 23",
    0x00808080: "grey",
    0x007F7F7F: "grey",
    0x00505050: "grey",
    0x00606060: "grey",
    0x00A00000: "size",
    0x0040E040: "green",
    0x00480000: "zoom limit",
    0x00500000: "bit flags",
    0x005C3A43: "the text \"C:\\\" as an immediate (CCDDrive::DriveType)",
    0x00600000: "bit flags (CWarShip, CWarriorBehavior, data tables)",
    0x00600018: "bit mask: clang's bt test of a switch in CGuiEventHandler::MenuMessage",
    0x00642574: "the text \"t%d\", the tail of a format string (CTextManager::Construct)",
    0x0064640B: "a number of the Lua sources (lobject.c, table sizes)",
    0x005C0737: "end of the exe's .text: only a bound (the wipe test, the stack words in the crash log); nothing there is read",
    0x00700000: "bit flags (CWarriorBehavior::Init; the ring scans of CCatapult and CWarShip pass them)",
    0x00706D61: "the text \"amp\" as an immediate (AdvXMLParser::FillMap)",
    0x007A11FF: "number: 8000000 - 1, the least video memory (HardwareProbe::Run)",
    0x007D0080: "two 16-bit node fields, 0x80 and 0x7D, of libc++abi's fallback heap",
    0x007FFE00: "bit mask of metadata types (dr_wav in miniaudio)",
    0x007FFFFF: "the largest 24-bit sample, float mantissa mask (miniaudio, runtime library)",
    0x00800011: "bit mask: clang's bt test of a switch (Lua llex.c, read_name)",
    0x00800013: "bit mask: clang's bt test of the white space characters (AdvXMLParser::NormalizeWhiteSpaces)",
    0x00801007: "bit mask: clang's bt test of a switch over tokens (Lua lparser.c)",
    0x009502F9: "number: 10000000000 >> 10 (libc++ to_chars)",
    0x0098967F: "number: 10000000 - 1 (libc++ to_chars)",
    0x00989680: "number: 10000000 (libc++ to_chars powers of ten; the key counter of gfxengine Lists::Pieces)",
}

parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument("exe")
parser.add_argument("--dll", default=os.path.join(ROOT, "build", "S4Rebuild.dll"))
parser.add_argument("--list", choices=CATEGORIES + ("unhooked",))
parser.add_argument("--runs", action="store_true", help="show the tables of the DLL's data that hold many exe addresses")
parser.add_argument("--check", action="store_true")
parser.add_argument("--update", action="store_true")
arguments = parser.parse_args()

exe = pefile.PE(arguments.exe)
assert exe.sections[0].Misc_VirtualSize == 0x1BF737, "not the exe of 2.50.1516"
exe_base = exe.OPTIONAL_HEADER.ImageBase
exe_image = exe.get_memory_mapped_image()
exe_end = exe_base + exe.OPTIONAL_HEADER.SizeOfImage


def section_range(pe, name):
    section = next(s for s in pe.sections if s.Name.rstrip(b"\0") == name)
    start = pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
    return start, start + section.Misc_VirtualSize, start + min(section.SizeOfRawData, section.Misc_VirtualSize)


text_start, text_end, _ = section_range(exe, b".text")
rdata_start, rdata_end, _ = section_range(exe, b".rdata")
data_start, data_end, data_initialised_end = section_range(exe, b".data")
import_table = exe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IAT"]]
iat_start = exe_base + import_table.VirtualAddress
iat_end = iat_start + import_table.Size


def exe_dword(address):
    offset = address - exe_base
    return struct.unpack_from("<I", exe_image, offset)[0] if 0 <= offset <= len(exe_image) - 4 else 0


def vtable_starts():
    """the vtables with a complete object locator, as tools/rtti.py finds them"""
    found = set()
    for address in range(rdata_start, rdata_end - 8, 4):
        locator = exe_dword(address)
        if not rdata_start <= locator < rdata_end - 20 or exe_dword(locator) != 0:
            continue
        descriptor = exe_dword(locator + 12)
        if not data_start <= descriptor < data_end - 12:
            continue
        if exe_image[descriptor - exe_base + 8 : descriptor - exe_base + 12] == b".?AV":
            if text_start <= exe_dword(address + 4) < text_end:
                found.add(address + 4)
    return found


vtables = vtable_starts()


def in_exe(value):
    return text_start <= value < exe_end and value not in EXCLUDED


dll = pefile.PE(arguments.dll)
dll_base = dll.OPTIONAL_HEADER.ImageBase
dll_image = dll.get_memory_mapped_image()
relocated = {entry.rva for block in dll.DIRECTORY_ENTRY_BASERELOC for entry in block.entries if entry.type == 3}


def dll_dword(rva):
    return struct.unpack_from("<I", dll_image, rva)[0]


def table_ranges():
    """the tables of the DLL whose addresses are test or patch metadata, as (first rva, end rva)"""
    ranges = []

    def find(pattern, why):
        rva = dll_image.find(pattern)
        assert rva >= 0, "table not found in the DLL: " + why
        return rva

    # kHooks: {original, expected[5], rebuilt, name, assumedUnused}, 24 bytes, WinMain first
    first = rva = find(struct.pack("<I", 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]), "kHooks")
    while rva + 12 in relocated and rva + 16 in relocated and in_exe(dll_dword(rva)):
        rva += 24
    ranges.append((first, rva))
    # the function starts of the wipe test: a plain dword array
    with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as include:
        starts = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", include.read())]
    first = find(struct.pack("<8I", *starts[:8]), "Starts1516")
    ranges.append((first, first + 4 * len(starts)))
    # the allow lists: {start, reason *} and {first, end, reason *}
    for name, pattern, stride in (
        ("Allow1516", r"\{0x([0-9A-F]{8}), \"", 8),
        ("DataAllow1516", r"\{0x([0-9A-F]{8}), 0x([0-9A-F]{8}), \"", 12),
    ):
        with open(os.path.join(SOURCES, "engine", "versions", name + ".inc")) as include:
            match = re.search(pattern, include.read())
        values = [int(x, 16) for x in match.groups()]
        # the same numbers stand in other tables: the one followed by the reason's pointer
        pattern_bytes = struct.pack("<%dI" % len(values), *values)
        rva = dll_image.find(pattern_bytes)
        while rva >= 0 and not (rva + stride - 4 in relocated and rva + 2 * stride - 4 in relocated):
            rva = dll_image.find(pattern_bytes, rva + 1)
        assert rva >= 0, "table not found in the DLL: " + name
        first = rva
        while rva + stride - 4 in relocated:
            rva += stride
        ranges.append((first, rva))
    # the old places of the moved globals: {place, size, name *}
    with open(os.path.join(SOURCES, "engine", "MovedGlobals.cpp")) as source:
        places = re.findall(r"reinterpret_cast<const void \*>\(0x([0-9A-F]{8})u\), (\d+)", source.read())
    # (the compiler may have folded this table into the code; its places then count as used there)
    if places:
        first = dll_image.find(struct.pack("<2I", int(places[0][0], 16), int(places[0][1])))
        if first >= 0:
            ranges.append((first, first + 12 * len(places)))
    return ranges


excluded_ranges = table_ranges()


def in_table(rva):
    return any(first <= rva < end for first, end in excluded_ranges)


def source_literals():
    """{address: files} of the hex literals of main/src, comments, hook lines and generated tables left out"""
    found = collections.defaultdict(set)
    for folder, _, files in os.walk(SOURCES):
        if os.path.basename(folder) == "versions":
            continue
        for name in files:
            # MovedGlobals.cpp names the old places of what has moved, only to watch them
            if name == "MovedGlobals.cpp" or not name.endswith((".cpp", ".hpp", ".h", ".inc", ".c")):
                continue
            with open(os.path.join(folder, name), encoding="latin-1") as source:
                code = source.read()
            code = re.sub(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"", " ", code, flags=re.S)
            code = re.sub(r"^\s*\{0x00[0-9A-Fa-f]{6}, \{.*$", "", code, flags=re.M)
            for literal in re.findall(r"\b0x([0-9A-Fa-f]{6,8})[uUlL]*\b", code):
                if in_exe(int(literal, 16)):
                    found[int(literal, 16)].add(name)
    return found


literals = source_literals()

uses = collections.Counter()
written, read = set(), set()


def use(value, how=None):
    uses[value] += 1
    if how is not None:
        how.add(value)


dll_text = dll.sections[0]
decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
decoder.detail = True
decoder.skipdata = True
code = bytes(dll_image[dll_text.VirtualAddress : dll_text.VirtualAddress + dll_text.Misc_VirtualSize])
def decode(code, address):
    """the instructions of code, a few at a time: capstone would allocate all of them at once, about 2 GB here"""
    offset, count = 0, 4096
    while offset < len(code):
        # the window holds more than count instructions of the longest kind (15 bytes), so none is cut off
        for instruction in decoder.disasm(code[offset : offset + 16 * count], address + offset, count):
            yield instruction
            offset = instruction.address - address + instruction.size


for instruction in decode(code, dll_base + dll_text.VirtualAddress):
    if instruction.id == 0:
        continue
    rva = instruction.address - dll_base
    for operand in instruction.operands:
        if operand.type == capstone.x86.X86_OP_MEM:
            value = operand.mem.disp & 0xFFFFFFFF
            if not in_exe(value) or rva + instruction.disp_offset in relocated:
                continue
            if instruction.mnemonic == "lea":
                use(value)
                continue
            if operand.access & capstone.CS_AC_WRITE:
                use(value, written)
            else:
                use(value, read)
        elif operand.type == capstone.x86.X86_OP_IMM:
            value = operand.imm & 0xFFFFFFFF
            if in_exe(value) and rva + instruction.imm_offset not in relocated:
                use(value)

# the import and export directories hold RVAs of the DLL itself, which look like addresses of the exe
directories = [(d.VirtualAddress, d.VirtualAddress + d.Size) for d in dll.OPTIONAL_HEADER.DATA_DIRECTORY if d.Size]
for imported in dll.DIRECTORY_ENTRY_IMPORT:
    lookup = imported.struct.OriginalFirstThunk
    directories.append((lookup, lookup + 4 * len(imported.imports) + 4))
excluded_ranges += directories
data_runs = []
unnamed_words = 0

for section in dll.sections:
    if section.Name.rstrip(b"\0") not in (b".rdata", b".data"):
        continue
    start = section.VirtualAddress
    for rva in range(start, start + min(section.SizeOfRawData, section.Misc_VirtualSize) - 3, 4):
        value = dll_dword(rva)
        if not in_exe(value) or rva in relocated or in_table(rva):
            continue
        # a data word counts only when the sources write that number: strings and the tables of the libraries in the
        # DLL hold many words that merely look like addresses
        if value not in literals:
            unnamed_words += 1
            continue
        data_runs.append(rva)
        use(value)


def category(value):
    if value < text_end:
        return "code"
    if iat_start <= value < iat_end:
        return "import"
    if value in vtables:
        return "vtable"
    if rdata_start <= value < rdata_end:
        return "constant"
    if data_start <= value < data_initialised_end and value not in written:
        return "constant"
    if value in written:
        return "written"
    return "read" if value in read else "address"


with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as include:
    function_starts = {int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", include.read())}
def exe_references():
    """what the exe's own static initializers use, as long as the program runs them (the allow list names them):
    porting one moves its addresses into the DLL, which must not look like a rise"""
    with open(os.path.join(SOURCES, "engine", "versions", "Allow1516.inc")) as include:
        running = [int(a, 16) for a in re.findall(r'\{0x([0-9A-F]{8}), "static initializer', include.read())]
    starts = sorted(function_starts)
    plain = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    plain.detail = True
    for address in running:
        end = starts[bisect.bisect_right(starts, address)]
        for instruction in plain.disasm(exe_image[address - exe_base : end - exe_base], address):
            if instruction.mnemonic in ("nop", "int3"):
                break
            for operand in instruction.operands:
                if operand.type == capstone.x86.X86_OP_MEM:
                    value = operand.mem.disp & 0xFFFFFFFF
                    how = None if instruction.mnemonic == "lea" else written if operand.access & capstone.CS_AC_WRITE else read
                elif operand.type == capstone.x86.X86_OP_IMM:
                    value, how = operand.imm & 0xFFFFFFFF, None
                else:
                    continue
                if in_exe(value):
                    use(value, how)


with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as include:
    function_starts = {int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", include.read())}
exe_references()

# a number in the range of .text that is no function start and that the sources do not write is arithmetic
numbers = {value for value in uses if value < text_end and value not in function_starts and value not in literals}

by_category = collections.defaultdict(list)
for value in sorted(set(uses) - numbers):
    by_category[category(value)].append(value)

if arguments.runs:
    run = []
    for rva in data_runs + [1 << 40]:
        if run and rva - run[-1] > 16:
            if len(run) >= 8:
                print("%08X..%08X %5d words: %s" % (dll_base + run[0], dll_base + run[-1] + 4, len(run),
                      " ".join("%X" % dll_dword(r) for r in run[:6])))
            run = []
        run.append(rva)
    sys.exit()

with open(os.path.join(SOURCES, "dllmain.cpp"), encoding="latin-1") as source:
    hooked = {int(x, 16) for x in re.findall(r"^\s*\{0x([0-9A-Fa-f]+),\s*\{", source.read(), re.M)}
# not by the DLL: a call on a path no test runs may be folded or left out, the sources name it all the same
# (configvars.inc only records which initialiser a variable came from; dllmain.cpp names the start of .text)
unhooked = sorted(value for value, files in literals.items()
                  if value in function_starts and value not in hooked and files - {"configvars.inc", "dllmain.cpp"})
by_category["unhooked"] = unhooked

if arguments.list:
    for value in by_category[arguments.list]:
        print("%08X %4d %s" % (value, uses[value], ",".join(sorted(literals.get(value, ())))))
    sys.exit()

figures = {"dll " + name: len(by_category[name]) for name in CATEGORIES}
figures["source literals"] = len(literals)
# step 7: what still comes from the old C and C++ runtimes, through our own import tables (DLL and launcher) or
# through a slot of the exe's import address table
runtime_slots = {imported.address: entry.dll.lower() for entry in exe.DIRECTORY_ENTRY_IMPORT for imported in entry.imports}
launcher = pefile.PE(os.path.splitext(arguments.dll)[0] + ".exe")
own_imports = collections.Counter()
for image in (dll, launcher):
    for entry in image.DIRECTORY_ENTRY_IMPORT:
        own_imports[entry.dll.lower()] += len(entry.imports)
for runtime in ("msvcrt", "msvcp60"):
    name = (runtime + ".dll").encode()
    figures[runtime + " imports"] = own_imports[name] + sum(
        1 for slot in by_category["import"] if runtime_slots.get(slot) == name)
figures["unhooked calls"] = len(unhooked)
with open(os.path.join(SOURCES, "engine", "versions", "Allow1516.inc")) as include:
    reasons = collections.Counter(re.findall(r'\{0x[0-9A-F]{8}, "(.*)"\},', include.read()))
for reason, count in reasons.items():
    figures["allow " + reason] = count
figures["allow list total"] = sum(reasons.values())

width = max(map(len, figures))
baseline = {}
if os.path.exists(BASELINE):
    with open(BASELINE) as previous:
        baseline = json.load(previous)
risen = []
for name, count in figures.items():
    before = baseline.get(name)
    change = "" if before in (None, count) else "  (%+d)" % (count - before)
    print("%-*s %7d%s" % (width, name, count, change))
    # a split of an allow row brings new names: the total covers them
    if before is not None and count > before:
        risen.append(name)
print("places in the DLL that use an exe address: %d; data words left out as no literal of the sources: %d"
      % (sum(uses.values()), unnamed_words))
if (arguments.check or arguments.update) and risen:
    sys.exit("risen above the baseline: " + ", ".join(risen))
if arguments.update:
    with open(BASELINE, "w", newline="\r\n") as out:
        json.dump(figures, out, indent=1)
        out.write("\n")
