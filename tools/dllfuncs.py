#!/usr/bin/env python3
"""Function inventory of a game DLL, for porting.

usage: dllfuncs.py <dll> [--hooks Hooks.cpp] [--out directory]

Function starts are the entry point, the exports, the direct call targets, the relocated pointers into .text
(vtables and callbacks) and what follows padding in the gaps. Each function is walked from its start; jump tables
are followed. Prints the counts; with --out writes <directory>/funcs.txt (one line per function) and
<directory>/<ADDRESS>.asm (the listing of each unhooked one).
"""
import argparse
import bisect
import os
import re
import struct

import capstone
import capstone.x86 as x86
import pefile


class Dll:
    def __init__(self, path):
        self.pe = pefile.PE(path)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.image = self.pe.get_memory_mapped_image()
        text = next(s for s in self.pe.sections if s.Name.startswith(b".text"))
        self.start = self.base + text.VirtualAddress
        self.end = self.start + text.Misc_VirtualSize
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        # relocated dword -> value
        self.relocs = {}
        for block in getattr(self.pe, "DIRECTORY_ENTRY_BASERELOC", []):
            for entry in block.entries:
                if entry.type == 3:
                    self.relocs[self.base + entry.rva] = self.dword(self.base + entry.rva)
        self.exports = {}
        for symbol in getattr(getattr(self.pe, "DIRECTORY_ENTRY_EXPORT", None), "symbols", []):
            name = symbol.name.decode() if symbol.name else "ordinal%d" % symbol.ordinal
            self.exports[self.base + symbol.address] = name
        self.imports = {}
        for library in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            for imported in library.imports:
                name = imported.name.decode() if imported.name else "ordinal%d" % imported.ordinal
                self.imports[imported.address] = library.dll.decode() + "!" + name

    def dword(self, address):
        return struct.unpack_from("<I", self.image, address - self.base)[0]

    def in_text(self, address):
        return self.start <= address < self.end

    def decode(self, address):
        code = self.image[address - self.base:address - self.base + 16]
        return next(self.md.disasm(code, address, 1), None)

    def string_at(self, address):
        offset = address - self.base
        if not 0 <= offset < len(self.image):
            return None
        raw = self.image[offset:offset + 80].split(b"\0")[0]
        if len(raw) >= 3 and all(32 <= c < 127 or c in (9, 10, 13) for c in raw):
            return raw.decode()
        return None


class Function:
    def __init__(self, start):
        self.start = start
        self.instructions = {}
        self.calls = set()
        self.tables = set()
        self.rets = set()
        self.seh = False

    @property
    def end(self):
        return max((a + i.size for a, i in self.instructions.items()), default=self.start)

    @property
    def size(self):
        return sum(i.size for i in self.instructions.values())


def walk(dll, start, starts):
    function = Function(start)
    todo = [start]
    table_cells = set()
    while todo:
        address = todo.pop()
        while dll.in_text(address) and address not in function.instructions:
            instruction = dll.decode(address)
            if instruction is None:
                break
            function.instructions[address] = instruction
            mnemonic = instruction.mnemonic
            operands = instruction.operands
            if instruction.prefix[1] == 0x64 and any(o.type == x86.X86_OP_MEM and o.mem.disp == 0 for o in operands):
                function.seh = True
            if mnemonic == "call" and operands[0].type == x86.X86_OP_IMM:
                function.calls.add(operands[0].imm)
            if mnemonic.startswith("ret"):
                function.rets.add(operands[0].imm if operands else 0)
                break
            if mnemonic in ("int3",):
                break
            if mnemonic.startswith("j"):
                operand = operands[0]
                if operand.type == x86.X86_OP_IMM:
                    target = operand.imm
                    if mnemonic == "jmp":
                        if target in starts and target != start:
                            function.calls.add(target)  # tail jump
                            break
                        address = target
                        continue
                    todo.append(target)
                else:
                    if mnemonic == "jmp" and operand.mem.index != 0 and operand.mem.disp in dll.relocs:
                        cell = operand.mem.disp & 0xFFFFFFFF
                        function.tables.add(cell)
                        while cell in dll.relocs and dll.in_text(dll.relocs[cell]):
                            table_cells.add(cell)
                            todo.append(dll.relocs[cell])
                            cell += 4
                    break
            address += instruction.size
    function.table_cells = table_cells
    return function


def inventory(dll):
    starts = {a for a in dll.exports if dll.in_text(a)}
    starts.add(dll.base + dll.pe.OPTIONAL_HEADER.AddressOfEntryPoint)
    # direct call targets by a linear sweep, then pointers to code
    offset = dll.start
    while offset < dll.end:
        code = dll.image[offset - dll.base:dll.end - dll.base]
        last = offset
        for address, size, mnemonic, operands in dll.md.disasm_lite(code, offset):
            last = address + size
            if mnemonic == "call" and operands.startswith("0x") and dll.in_text(int(operands, 16)):
                starts.add(int(operands, 16))
        offset = last + 1
    functions = {}
    while True:
        for start in sorted(starts - set(functions)):
            functions[start] = walk(dll, start, starts)
            starts.update(c for c in functions[start].calls if dll.in_text(c))
        if starts - set(functions):
            continue
        covered = set()
        tables = set()
        for function in functions.values():
            for address, instruction in function.instructions.items():
                covered.update(range(address, address + instruction.size))
            for cell in function.table_cells:
                tables.update(range(cell, cell + 4))
        pointers = {v for k, v in dll.relocs.items() if dll.in_text(v) and v not in covered and k not in tables and v not in tables}
        new = pointers - starts
        if not new:
            # gaps: the first byte after padding that no function covers
            address = dll.start
            while address < dll.end:
                byte = dll.image[address - dll.base]
                if address in covered or address in tables or byte in (0x90, 0xCC):
                    address += 1
                    continue
                if address % 16 == 0:
                    new = {address}
                    break
                address += 1
            new = new - starts
            # a gap start that decodes into nothing is data: remember it as covered
        if not new:
            return functions
        starts.update(new)


def hooked_addresses(path):
    if not path or not os.path.exists(path):
        return set()
    with open(path, encoding="utf-8", errors="replace") as source:
        return {int(m, 16) for m in re.findall(r"\{\s*(0x[0-9A-Fa-f]{8})u?\s*,", source.read())}


def kind(dll, function):
    if not function.instructions:
        return "data"
    first = function.instructions[function.start]
    if first.mnemonic == "jmp" and len(function.instructions) == 1:
        return "thunk"
    if function.size <= 8:
        return "stub"
    return "seh" if function.seh else "code"


def listing(dll, function):
    lines = []
    for address in sorted(function.instructions):
        i = function.instructions[address]
        note = ""
        for operand in i.operands:
            value = None
            if operand.type == x86.X86_OP_IMM:
                value = operand.imm & 0xFFFFFFFF
            elif operand.type == x86.X86_OP_MEM and operand.mem.disp:
                value = operand.mem.disp & 0xFFFFFFFF
            if value is None:
                continue
            if value in dll.imports:
                note = "; " + dll.imports[value]
            elif value in dll.exports:
                note = "; export " + dll.exports[value]
            elif operand.type == x86.X86_OP_IMM and dll.string_at(value) and not dll.in_text(value):
                note = "; %r" % dll.string_at(value)
        lines.append("%08X  %-24s %s %s %s" % (address, i.bytes.hex(), i.mnemonic, i.op_str, note))
    for table in sorted(function.tables):
        cells = []
        cell = table
        while cell in function.table_cells:
            cells.append("%08X" % dll.relocs[cell])
            cell += 4
        lines.append("; jump table %08X: %s" % (table, " ".join(cells)))
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("dll")
    parser.add_argument("--hooks")
    parser.add_argument("--out")
    arguments = parser.parse_args()
    dll = Dll(arguments.dll)
    functions = inventory(dll)
    hooked = hooked_addresses(arguments.hooks)
    callers = {}
    for start, function in functions.items():
        for callee in function.calls:
            callers.setdefault(callee, set()).add(start)
    pointed = {}
    for cell, value in dll.relocs.items():
        pointed.setdefault(value, []).append(cell)
    totals = {}
    rows = []
    for start in sorted(functions):
        function = functions[start]
        k = kind(dll, function)
        state = "hooked" if start in hooked else "open"
        total = totals.setdefault((state, k), [0, 0])
        total[0] += 1
        total[1] += function.size
        rows.append("%08X %s %s size=%d end=%08X ret=%s callers=%s callees=%s pointers=%s %s" % (
            start, state, k, function.size, function.end, ",".join(map(str, sorted(function.rets))) or "-",
            ",".join("%08X" % c for c in sorted(callers.get(start, ()))) or "-",
            ",".join("%08X" % c if dll.in_text(c) else "%X" % c for c in sorted(function.calls)) or "-",
            ",".join("%08X" % c for c in sorted(pointed.get(start, ()))[:4]) or "-",
            dll.exports.get(start, "")))
    print(os.path.basename(arguments.dll), "functions", len(functions))
    for key in sorted(totals):
        print("  %-7s %-5s %5d %7d B" % (key + tuple(totals[key])))
    if arguments.out:
        os.makedirs(arguments.out, exist_ok=True)
        with open(os.path.join(arguments.out, "funcs.txt"), "w") as out:
            out.write("\n".join(rows) + "\n")
        for start, function in functions.items():
            if start not in hooked and function.instructions:
                with open(os.path.join(arguments.out, "%08X.asm" % start), "w") as out:
                    out.write(listing(dll, function))


if __name__ == "__main__":
    main()
