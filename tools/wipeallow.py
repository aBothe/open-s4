#!/usr/bin/env python3
"""Writes the allow list of the wipe test (main/src/engine/versions/Allow1516.inc): the functions of S4_Main.exe that
are not rebuilt and must stay, each with the reason.

usage: wipeallow.py <S4_Main.exe 2.50.1516> [log of a run with S4REBUILD_WIPE=learn] ...

Without a log the entries the earlier logs led to are kept and only the static initializers are classified again.

Static initializers, import thunks and the C runtime are found from the exe itself; the engine DLLs share the list. What else the logs show as reached
is listed by the region of the code it lies in; a function no rule covers is printed, to be ported or given a reason.
"""
import bisect
import os
import re
import struct
import sys

import capstone
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(HERE, "..", "main", "src")

# functions not rebuilt that the tests reach, read one by one; an entry is only written while a log shows it reached
REASONS = {
    "MSVC6 std::map/_Tree instance, called by address": "405190 405500 405C90 406320 4063A0 406610 406650 4067D0 406B10 406B70 409380",
    "MSVCP60 strstreambuf constructor emitted into the exe": "455060",
    "MSVC6 std::list copy instance": "4580D0 458270",
    "MSVC6 std::vector::insert instance (its port was not verified)": "471430",
    "CNameValueMap destructor: only frees its STL tree, not rebuilt": "48FBC0",
    "MSVC6 std::map<std::string> instance of the configuration manager": "4583F0 496080 4962D0 496450 496AF0 496B40 496BE0 496F10 497040 4970F0 497380",
    "MSVC6 std::map<std::string> instance of the key and section maps": "599F90 59A150 59A840 59A8F0 59AB60 59ACB0 59AD10",
}

pe = pefile.PE(sys.argv[1])
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
assert pe.sections[0].Misc_VirtualSize == 0x1BF737, "not the exe of 2.50.1516"
INITIALIZER_TABLE, RUNTIME = range(0x624560, 0x626510, 4), 0x5AF000  # and where the C runtime begins
with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as inc:
    starts = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", inc.read())]
end_of_text = base + pe.sections[0].VirtualAddress + pe.sections[0].Misc_VirtualSize
starts = [s for s in starts if s < end_of_text]
known = set(starts)
with open(os.path.join(SOURCES, "dllmain.cpp"), encoding="latin-1") as source:
    hooks = {int(line[5:15], 16) for line in source if line.startswith("    {0x00")}
disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def body(address):
    index = bisect.bisect_right(starts, address)
    end = starts[index] if index < len(starts) else end_of_text
    return disassembler.disasm(image[address - base : end - base], address)


# helpers of the initializers that are library code (MSVC6 STL tree and list instances), read one by one
LIBRARY_HELPERS = {
    int(x, 16)
    for x in """408650 408F10 408F20 409320 409680 40BFA0 40C610 40C620 40CA60 40CAA0 48D850 5942D0 5944D0 5948E0
    594D10 595180""".split()
}
ATEXIT = "0x5b0204"


def references(address):
    """(mnemonic, target, for a push the call that follows it) of the direct targets in a function"""
    instructions = []
    for instruction in body(address):
        if instruction.mnemonic in ("nop", "int3"):
            break
        instructions.append(instruction)
    for index, instruction in enumerate(instructions):
        if instruction.mnemonic in ("call", "jmp", "push") and re.fullmatch("0x[0-9a-f]+", instruction.op_str):
            following = None
            if instruction.mnemonic == "push":
                following = next((i.op_str for i in instructions[index + 1 : index + 3] if i.mnemonic == "call"), None)
            yield instruction.mnemonic, int(instruction.op_str, 16), following


def initializers():
    """{function: reason} of the initializer table and what it reaches outside the C runtime.

    A VC6 initializer is an entry that calls a constructor stub and jumps to a registrar; the registrar passes the
    destructor to atexit. What these call beyond that is a helper."""
    table = [t for t in (struct.unpack_from("<I", image, at - base)[0] for at in INITIALIZER_TABLE) if t]
    glue, destructors = set(), set()
    for entry in table:
        stubs = [entry] + [t for m, t, _ in references(entry) if m != "push" and t in known]
        glue.update(stubs)
        for stub in stubs:
            destructors.update(t for m, t, following in references(stub) if m == "push" and following == ATEXIT)
    work, helpers = list(glue | destructors), set()
    while work:
        address = work.pop()
        for _, target, _ in references(address) if address in known else ():
            if target in known and target < RUNTIME and target not in glue | destructors | helpers:
                helpers.add(target)
                work.append(target)
    reasons = {}
    for address in helpers:
        kind = "library code" if address in LIBRARY_HELPERS else "helper never rebuilt"
        reasons[address] = "static initializer: " + kind
    reasons.update({address: "static initializer: atexit destructor" for address in destructors})
    reasons.update({address: "static initializer of the original, run by its C runtime" for address in glue})
    return {a: reason for a, reason in reasons.items() if a in known and a < RUNTIME}


reached = set()
for log in sys.argv[2:]:
    with open(log, encoding="latin-1") as text:
        reached.update(int(x, 16) for x in re.findall(r"WIPE reached \w+ in (\w+)", text.read()))

ALLOW = os.path.join(SOURCES, "engine", "versions", "Allow1516.inc")
entries = {}
if len(sys.argv) == 2:
    # no log: keep what earlier logs showed as reached, and classify the rest again
    with open(ALLOW) as previous:
        for address, reason in re.findall(r'\{0x([0-9A-F]{8}), "(.*)"\},', previous.read()):
            if not reason.startswith("static initializer"):
                entries[int(address, 16)] = reason
entries.update(initializers())
for address in starts:
    if image[address - base : address - base + 2] == b"\xff\x25":
        entries[address] = "import thunk"
    elif address >= RUNTIME:
        entries[address] = "MSVC6 C runtime and unwind code"
for address in hooks:
    entries.pop(address, None)


def dll_entries():
    """Reasons for what the logs show as reached in the engine DLLs, read from each function itself."""
    with open(os.path.join(SOURCES, "engine", "versions", "StartsDll.inc")) as inc:
        text = inc.read()
    for short, name in re.findall(r'\{"(\w+)\.dll", kStarts(\w+),', text):
        dll = pefile.PE(os.path.join(HERE, "..", "..", "..", short + ".dll"))
        dll_base = dll.OPTIONAL_HEADER.ImageBase
        code = dll.get_memory_mapped_image()
        imports = {i.address: (i.name or b"").decode() for d in dll.DIRECTORY_ENTRY_IMPORT for i in d.imports}
        entry_point = dll_base + dll.OPTIONAL_HEADER.AddressOfEntryPoint
        array = re.search(r"kStarts%s\[\] = \{(.*?)\};" % name, text, re.S).group(1)
        dll_starts = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8})", array)]
        last = dll_base + dll.sections[0].VirtualAddress + dll.sections[0].Misc_VirtualSize
        for index, address in enumerate(dll_starts):
            if address not in reached:
                continue
            end = dll_starts[index + 1] if index + 1 < len(dll_starts) else last
            body_of = list(disassembler.disasm(code[address - dll_base : end - dll_base], address))
            called = []
            for instruction in body_of:
                slot = re.search(r"\[0x([0-9a-f]+)\]", instruction.op_str)
                if slot and int(slot.group(1), 16) in imports:
                    called.append(imports[int(slot.group(1), 16)])
            if code[address - dll_base : address - dll_base + 2] == b"\xff\x25":
                kind = "import thunk"
            elif address >= entry_point - 0x200:
                kind = "C runtime"
            elif any("@std@@" in symbol for symbol in called):
                kind = "STL code"
            elif end - address <= 16:
                kind = "thunk or stub"
            else:
                kind = "game code not rebuilt yet"
            yield address, "%s.dll: %s" % (short, kind)


if len(sys.argv) > 2:
    entries.update(dll_entries())
for reason, addresses in REASONS.items():
    for address in (int(x, 16) for x in addresses.split()):
        if address in reached and address not in hooks:
            entries[address] = reason
other = sorted(reached - set(entries) - hooks)
with open(ALLOW, "w", newline="\r\n") as out:
    out.write("/* generated by tools/wipeallow.py: functions of 2.50.1516 the wipe test leaves in place: {start, reason} */\n")
    for address in sorted(entries):
        out.write('{0x%08X, "%s"},\n' % (address, entries[address]))
counts = {}
for reason in entries.values():
    counts[reason] = counts.get(reason, 0) + 1
print(counts)
print("reached and without a reason:", len(other))
print("reached although hooked:", ["%X" % a for a in sorted(reached & hooks)])
print(" ".join("%X" % a for a in other))
