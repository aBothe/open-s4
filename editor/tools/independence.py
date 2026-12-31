#!/usr/bin/env python3
"""Counts what the editor's DLL and its sources still take from Editor\\S4Editor.exe (docs/editor-independence.md).

usage: independence.py [--exe <Editor\\S4Editor.exe>] [--dll build/editor/S4EditorRebuild.dll] [--list CATEGORY]

The DLL is read, never written. Its instructions are decoded and every operand that is an address of the exe is taken
as a use of the exe: an immediate or a displacement inside the exe's .text, .rdata or .data, and an aligned dword of the
DLL's .rdata and .data that holds such an address. The sources (editor\\src and common\\, comments and strings left out)
are scanned for the calls OriginalGlobal, OriginalPointer, OriginalAddress and Original.

Rules that keep the figures honest:
  - a hook-table row of the DLL (key, five expected bytes, function pointer, name) is not a use: it names the function
  - an immediate is counted in .rdata or .data only when the sources name that number, in .text only when it is a function
    start or named by the sources; a bare number that is arithmetic is left out
  - a displacement is always a use: a memory operand with a fixed address of the exe is an access to that global
  - .rdata addresses are split into import slots (the exe's IAT), vtables (complete RTTI object locator) and constants
  - .data addresses are split by what the DLL does with them: written, read, address (only passed around), word (stored)

--list prints the places of one category: the exe address, where the DLL or the source uses it, and what it is.
Categories: text, rdata, import, vtable, constant, data (all of .data), data-unnamed (the .data addresses that no
OriginalGlobal/OriginalPointer/OriginalAddress call names, with the sources' literal or the block they are an offset of),
original-global, original-pointer, original-address, original (calls of exe code), original-unresolved (calls whose
address is no literal and no constant of the sources).
"""
import argparse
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
ROOT = os.path.dirname(os.path.dirname(HERE))  # the rebuild folder
GAME_EXE = os.path.normpath(os.path.join(ROOT, "..", "..", "..", "Editor", "S4Editor.exe"))
SOURCE_FOLDERS = (os.path.join(ROOT, "editor", "src"), os.path.join(ROOT, "common"))
LISTING = os.path.join(ROOT, "build", "editor", "listing", "functions.txt")
HOOK_FOLDER = os.path.join(ROOT, "editor", "hooks")
SOURCE_SUFFIXES = (".cpp", ".hpp", ".h", ".inc", ".c")

# values inside the exe's range that are no address: {value: why}
EXCLUDED = {
    0x00400000: "image base: the exe is recognised and its header read",
}

CATEGORIES = ("text", "rdata", "import", "vtable", "constant", "data", "data-unnamed",
              "original-global", "original-pointer", "original-address", "original", "original-unresolved")
# the header of the calls: its own bodies pass addresses on and are no use of an exe address
DEFINITION_FILES = (os.path.join("editor", "src", "Original.hpp"), os.path.join("editor", "src", "data", "MovedData.hpp"))

parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument("--exe", default=GAME_EXE)
parser.add_argument("--dll", default=os.path.join(ROOT, "build", "editor", "S4EditorRebuild.dll"))
parser.add_argument("--list", choices=CATEGORIES)
arguments = parser.parse_args()

# ---------------------------------------------------------------- the exe
exe = pefile.PE(arguments.exe)
exe_base = exe.OPTIONAL_HEADER.ImageBase
exe_image = exe.get_memory_mapped_image()
assert exe.sections[0].Misc_VirtualSize == 0x43FE5, "not the Editor\\S4Editor.exe the sources are of"


def section_range(pe, name):
    section = next(s for s in pe.sections if s.Name.rstrip(b"\0") == name)
    start = pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
    return start, start + section.Misc_VirtualSize


text_start, text_end = section_range(exe, b".text")
rdata_start, rdata_end = section_range(exe, b".rdata")
data_start, data_end = section_range(exe, b".data")
exe_end = exe_base + exe.OPTIONAL_HEADER.SizeOfImage
import_directory = exe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IAT"]]
iat_start = exe_base + import_directory.VirtualAddress
iat_end = iat_start + import_directory.Size
import_slots = {imported.address for entry in exe.DIRECTORY_ENTRY_IMPORT for imported in entry.imports}


def exe_dword(address):
    offset = address - exe_base
    return struct.unpack_from("<I", exe_image, offset)[0] if 0 <= offset <= len(exe_image) - 4 else 0


def exe_section(value):
    """'text', 'rdata', 'data' or None for a value that is no address of the exe's sections"""
    if value in EXCLUDED:
        return None
    if text_start <= value < text_end:
        return "text"
    if rdata_start <= value < rdata_end:
        return "rdata"
    if data_start <= value < data_end:
        return "data"
    return None


def vtable_starts():
    """the vtables with a complete object locator, as tools/rtti.py finds them (MSVC6 layout)"""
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

# ---------------------------------------------------------------- function starts and hook keys (the exe's)
function_starts = set()
if os.path.exists(LISTING):
    with open(LISTING, encoding="latin-1") as listing:
        function_starts = {int(line.split()[0], 16) for line in listing if line.strip()}
hook_keys = set()
for name in os.listdir(HOOK_FOLDER):
    if name.endswith(".txt"):
        with open(os.path.join(HOOK_FOLDER, name), encoding="latin-1") as hooks:
            for line in hooks:
                match = re.match(r"^([0-9A-Fa-f]{6,8})\s*\|", line)
                if match:
                    hook_keys.add(int(match.group(1), 16))
function_starts |= hook_keys

# ---------------------------------------------------------------- the sources
COMMENT_OR_STRING = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"", re.S)


def strip_code(text):
    """comments and string literals become blanks; line breaks stay, so line numbers match"""
    return COMMENT_OR_STRING.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), text)


source_texts = {}
for folder in SOURCE_FOLDERS:
    for folder_path, _, files in os.walk(folder):
        for name in files:
            if name.endswith(SOURCE_SUFFIXES):
                path = os.path.join(folder_path, name)
                with open(path, encoding="latin-1") as source:
                    source_texts[path] = strip_code(source.read())
    # the header of the calls is read for the constants, not for uses (its own bodies are no use)

# named constants with one literal value: constexpr uintptr_t kFoo = 0x44F000;
constant_values = collections.defaultdict(set)
for text in source_texts.values():
    for match in re.finditer(r"\b([A-Za-z_]\w*)\s*(?:=|\{)\s*(0x[0-9A-Fa-f]+)[uUlL]*\s*[;,}]", text):
        constant_values[match.group(1)].add(int(match.group(2), 16))


def literal_value(argument):
    """the number of a literal or of a named constant with one value, else None; casts around it are skipped"""
    argument = argument.strip()
    cast = re.fullmatch(r"(?:static_cast|reinterpret_cast)\s*<[^>]*>\s*\((.*)\)", argument, re.S) or \
        re.fullmatch(r"(?:uintptr_t|uint32_t|DWORD|unsigned)\s*\((.*)\)", argument, re.S)
    if cast:
        return literal_value(cast.group(1))
    match = re.fullmatch(r"0x([0-9A-Fa-f]+)[uUlL]*", argument)
    if match:
        return int(match.group(1), 16)
    if re.fullmatch(r"[A-Za-z_]\w*", argument) and len(constant_values.get(argument, ())) == 1:
        return next(iter(constant_values[argument]))
    return None


def line_of(text, position):
    return text.count("\n", 0, position) + 1


def split_arguments(text, start):
    """the text between the parenthesis at start and its match, split at top-level commas; returns (arguments, end)"""
    depth, pieces, current = 0, [], start + 1
    position = start
    while position < len(text):
        character = text[position]
        if character in "([{":
            depth += 1
        elif character in ")]}":
            depth -= 1
            if depth == 0:
                pieces.append(text[current:position])
                return [piece.strip() for piece in pieces if piece.strip()], position
        elif character == "," and depth == 1:
            pieces.append(text[current:position])
            current = position + 1
        position += 1
    return [], position


def skip_space(text, position):
    while position < len(text) and text[position] in " \t\r\n":
        position += 1
    return position


def skip_template(text, position):
    """position at '<': the position after the matching '>' (nested angle brackets counted)"""
    depth = 0
    while position < len(text):
        if text[position] == "<":
            depth += 1
        elif text[position] == ">":
            depth -= 1
            if depth == 0:
                return position + 1
        position += 1
    return position


# source sites: {kind: [(exe address or None, where, text)]}
sites = collections.defaultdict(list)
for path, text in source_texts.items():
    if os.path.relpath(path, ROOT) in DEFINITION_FILES:
        continue
    for match in re.finditer(r"\b(OriginalGlobal|OriginalPointer|OriginalAddress|Original)\b", text):
        kind = match.group(1)
        position = skip_space(text, match.end())
        if position < len(text) and text[position] == "<":
            position = skip_space(text, skip_template(text, position))
        if position >= len(text) or text[position] != "(":
            continue
        arguments_list, end = split_arguments(text, position)
        if not arguments_list:
            continue
        # a definition ("uintptr_t address" or a body after the parenthesis) is no use
        after = skip_space(text, end + 1)
        if after < len(text) and text[after] == "{":
            continue
        if re.fullmatch(r"[\w:]+[\s*&]+\w+", arguments_list[0]):
            continue
        where = "%s:%d" % (os.path.relpath(path, ROOT), line_of(text, match.start()))
        argument = arguments_list[0]
        value = literal_value(argument)
        key = {"OriginalGlobal": "original-global", "OriginalPointer": "original-pointer",
               "OriginalAddress": "original-address", "Original": "original"}[kind]
        if value is None:
            sites["original-unresolved"].append((None, where, "%s(%s)" % (kind, argument)))
        else:
            sites[key].append((value, where, "%s(%s)" % (kind, argument)))

literal_places = collections.defaultdict(list)
for path, text in source_texts.items():
    for match in re.finditer(r"\b0x([0-9A-Fa-f]{6,8})[uUlL]*\b", text):
        value = int(match.group(1), 16)
        if exe_section(value) == "data":
            literal_places[value].append("%s:%d" % (os.path.relpath(path, ROOT), line_of(text, match.start())))

# ---------------------------------------------------------------- the DLL
dll = pefile.PE(arguments.dll)
dll_base = dll.OPTIONAL_HEADER.ImageBase
dll_image = dll.get_memory_mapped_image()
relocated = {entry.rva for block in dll.DIRECTORY_ENTRY_BASERELOC for entry in block.entries if entry.type == 3}


def dll_dword(rva):
    return struct.unpack_from("<I", dll_image, rva)[0]


source_numbers = set()
for text in source_texts.values():
    for match in re.finditer(r"\b0x([0-9A-Fa-f]{6,8})[uUlL]*\b", text):
        source_numbers.add(int(match.group(1), 16))
for name, values in constant_values.items():
    source_numbers |= values
for kind_sites in sites.values():
    for value, _, _ in kind_sites:
        if value is not None:
            source_numbers.add(value)

# hook-table rows: {key, expected[5], pad[3], function pointer, name}, 20 bytes, each named by its key
hook_rows = set()
dll_data_sections = [s for s in dll.sections if s.Name.rstrip(b"\0") in (b".rdata", b".data")]
for section in dll_data_sections:
    start = section.VirtualAddress
    for rva in range(start, start + min(section.SizeOfRawData, section.Misc_VirtualSize) - 19, 4):
        value = dll_dword(rva)
        if value not in hook_keys or rva in relocated:
            continue
        offset = value - exe_base
        expected = exe_image[offset : offset + 5]
        if dll_image[rva + 4 : rva + 9] == expected and rva + 12 in relocated and rva + 16 in relocated:
            hook_rows.update(range(rva, rva + 20))

# the DLL's uses: {exe address: {"places": [(dll address, kind, text)], "access": set()}}
dll_uses = collections.defaultdict(lambda: {"places": [], "access": set()})
dll_text = dll.sections[0]
decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
decoder.detail = True
decoder.skipdata = True
code = bytes(dll_image[dll_text.VirtualAddress : dll_text.VirtualAddress + dll_text.Misc_VirtualSize])


def decode(code, address):
    """the instructions of code, a window at a time (capstone would allocate all of them at once)"""
    offset, count = 0, 4096
    while offset < len(code):
        for instruction in decoder.disasm(code[offset : offset + 16 * count], address + offset, count):
            yield instruction
            offset = instruction.address - address + instruction.size


def use(value, dll_address, kind, access, text):
    entry = dll_uses[value]
    entry["places"].append((dll_address, kind, text))
    entry["access"].add(access)


for instruction in decode(code, dll_base + dll_text.VirtualAddress):
    if instruction.id == 0:
        continue
    rva = instruction.address - dll_base
    text = "%s %s" % (instruction.mnemonic, instruction.op_str)
    for operand in instruction.operands:
        if operand.type == capstone.x86.X86_OP_MEM:
            value = operand.mem.disp & 0xFFFFFFFF
            if exe_section(value) is None or rva + instruction.disp_offset in relocated:
                continue
            if instruction.mnemonic == "lea":
                access = "address"
            elif operand.access & capstone.CS_AC_WRITE:
                access = "written"
            else:
                access = "read"
            use(value, instruction.address, "displacement", access, text)
        elif operand.type == capstone.x86.X86_OP_IMM:
            value = operand.imm & 0xFFFFFFFF
            if exe_section(value) is None or rva + instruction.imm_offset in relocated:
                continue
            # a code operand in .text is a use when it is a function start or named by the sources (other numbers are
            # arithmetic); in .rdata and .data every immediate that points there is a use (a vptr store, an object)
            if exe_section(value) == "text" and value not in function_starts and value not in source_numbers:
                continue
            use(value, instruction.address, "immediate", "address", text)

for section in dll_data_sections:
    start = section.VirtualAddress
    for rva in range(start, start + min(section.SizeOfRawData, section.Misc_VirtualSize) - 3, 4):
        value = dll_dword(rva)
        if exe_section(value) is None or rva in relocated:
            continue
        if any(rva + offset in hook_rows for offset in range(4)):
            continue
        if value not in source_numbers:
            continue
        use(value, dll_base + rva, "word", "word", "dword in the DLL's %s" % section.Name.rstrip(b"\0").decode())

# ---------------------------------------------------------------- classify
def classify(value):
    section = exe_section(value)
    if section == "text":
        return "text"
    if section == "rdata":
        if iat_start <= value < iat_end or value in import_slots:
            return "import"
        if value in vtables:
            return "vtable"
        # no RTTI (GfxManager's vptr 0x4454E8 has a 0 before it): a table whose first slot is code
        if text_start <= exe_dword(value) < text_end and exe_dword(value - 4) == 0:
            return "vtable"
        return "constant"
    if section == "data":
        return "data"
    return None


by_category = collections.defaultdict(list)  # category: [(exe address, entry)]
for value in sorted(dll_uses):
    section = exe_section(value)
    if section is None:
        continue
    entry = dll_uses[value]
    if section == "data":
        by_category["data"].append((value, entry))
    else:
        category_name = classify(value)
        by_category[category_name].append((value, entry))
        if category_name in ("import", "vtable", "constant"):
            by_category["rdata"].append((value, entry))
        if section == "text":
            by_category["text"].append((value, entry))

named_data = {value for key in ("original-global", "original-pointer", "original-address")
              for value, _, _ in sites[key] if value is not None}
# bases: the addresses the sources name, sorted, for the offsets of the addresses they do not name
named_bases = sorted(named_data | set(literal_places))


def base_of(value):
    index = bisect.bisect_right(named_bases, value) - 1
    if index >= 0 and value - named_bases[index] < 0x1000:
        return named_bases[index]
    return None


if arguments.list == "data-unnamed":
    for value, entry in by_category["data"]:
        if value not in named_data:
            if value in literal_places:
                where = ",".join(sorted(set(literal_places[value]))[:3])
            else:
                base = base_of(value)
                where = "no literal: %08X + %d" % (base, value - base) if base is not None else "no literal"
            print("%08X  %3d places  %s" % (value, len(entry["places"]), where))
    sys.exit()
if arguments.list:
    if arguments.list in ("text", "rdata", "import", "vtable", "constant", "data"):
        for value, entry in by_category[arguments.list]:
            for dll_address, kind, text in entry["places"]:
                print("%08X  DLL %08X  %-12s %s" % (value, dll_address, kind, text))
    else:
        for value, where, text in sites[arguments.list]:
            print("%s  %s  %s" % ("%08X" % value if value is not None else "--------", where, text))
    sys.exit()

# ---------------------------------------------------------------- figures
def places(entries):
    return sum(len(entry["places"]) for _, entry in entries)


def line(label, entries, detail=""):
    text = "%-46s %5d distinct, %6d places" % (label, len(entries), places(entries))
    print(text + ("  " + detail if detail else ""))


print("DLL: %s" % os.path.relpath(arguments.dll, ROOT))
print("exe: %s" % os.path.relpath(arguments.exe, ROOT))
print("hook-table rows of the DLL, left out: %d" % (len(hook_rows) // 20))
print()
line("DLL -> exe .text (calls, jumps, operands)", by_category["text"])
line("DLL -> exe .rdata", by_category["rdata"])
line("   .rdata import slots", by_category["import"])
line("   .rdata vtables", by_category["vtable"])
line("   .rdata constants", by_category["constant"])
line("DLL -> exe .data (addresses loaded into registers)", by_category["data"])
data_values = [value for value, _ in by_category["data"]]
named_count = sum(1 for v in data_values if v in named_data)
literal_count = sum(1 for v in data_values if v not in named_data and v in literal_places)
print("   .data named by an Original call: %d; by a literal of the sources only (helpers, logs): %d; "
      "no literal (offsets from a named block): %d" % (named_count, literal_count,
                                                      len(data_values) - named_count - literal_count))
print()
for key, label in (("original-global", "OriginalGlobal<>"), ("original-pointer", "OriginalPointer<>"),
                   ("original-address", "OriginalAddress"), ("original", "Original<> (calls of exe code)")):
    calls = sites[key]
    distinct = {value for value, _, _ in calls if value is not None}
    print("sources: %-30s %4d calls, %4d distinct addresses" % (label, len(calls), len(distinct)))
print("sources: calls whose address is no literal or constant: %d" % len(sites["original-unresolved"]))
moved_start = 0x463780  # editor\src\data\MovedData.hpp kFirstAddress
moved_end = 0x4AA18C    # kEndAddress
data_distinct = {value for key in ("original-global", "original-pointer", "original-address")
                 for value, _, _ in sites[key] if value is not None}
print("sources: data addresses of all data calls: %d distinct, %d of them in the moved range 0x%X..0x%X"
      % (len(data_distinct), sum(1 for v in data_distinct if moved_start <= v < moved_end), moved_start, moved_end))
