#!/usr/bin/env python3
"""Finds the addresses of one S4_Main.exe build in another build.

usage: mapaddresses.py <known exe> <other exe> <source directory> [--extra list.txt] [--out map.txt] [--header table.inc]

--extra names further addresses, one hex number per line (tools/checkmapped.py --unknown writes them).

The addresses are the 0x00...... literals of the sources (hook entries, globals, tables, vtables). Functions of the
known build are searched in the other one with every address operand and relative branch masked out; the operands of
a matched pair then give the addresses of data and of callees. Prints how many addresses were found.
"""
import argparse
import bisect
import collections
import os
import re
import struct

import capstone
import capstone.x86 as x86
import pefile


class Image:
    def __init__(self, path):
        pe = pefile.PE(path)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.data = pe.get_memory_mapped_image()
        self.end = self.base + len(self.data)
        self.sections = {s.Name.rstrip(b"\0").decode(): (self.base + s.VirtualAddress,
                                                         self.base + s.VirtualAddress + s.Misc_VirtualSize)
                         for s in pe.sections}
        self.text = self.sections[".text"]

    def section(self, address):
        for name, (start, end) in self.sections.items():
            if start <= address < end:
                return name
        return None

    def bytes(self, address, length):
        return self.data[address - self.base:address - self.base + length]


def source_addresses(directory):
    found = set()
    for root, _, files in os.walk(directory):
        if os.path.basename(root) == "versions":  # the generated tables hold both builds' addresses
            continue
        for name in files:
            if name.endswith((".cpp", ".hpp", ".h", ".inc")):
                with open(os.path.join(root, name), encoding="utf-8", errors="replace") as source:
                    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", source.read(), flags=re.S)
                # literals with and without leading zeros, and the offsets into the address array of inline assembly
                found.update(int(m, 16) for m in re.findall(r"\b0x0{0,2}([456789Aa][0-9A-Fa-f]{5})(?=[uUlL]*(?![0-9A-Za-z_]))", text))
                found.update(0x400000 + int(m, 16) for m in re.findall(r"_S4R_ExeImage\+0x([0-9A-Fa-f]+)", text))
    return found - {0x700000, 0x800000}  # bit masks of the sources, not addresses


class Matcher:
    def __init__(self, known, other):
        self.known = known
        self.other = other
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True

    def fields(self, image, start, end):
        """Yields (instruction, [(offset in instruction, value, relative)]) from start to end."""
        for i in self.md.disasm(image.bytes(start, end - start), start):
            fields = []
            branch = i.mnemonic == "call" or i.mnemonic.startswith("j")
            if branch and i.operands and i.operands[0].type == x86.X86_OP_IMM:
                if i.imm_size == 4:
                    fields.append((i.imm_offset, i.operands[0].imm & 0xFFFFFFFF, True))
            else:
                for offset, size in ((i.disp_offset, i.disp_size), (i.imm_offset, i.imm_size)):
                    if size == 4 and offset:
                        value = struct.unpack_from("<I", i.bytes, offset)[0]
                        if image.base + 0x1000 <= value < image.end:
                            fields.append((offset, value, False))
            yield i, fields

    def signature(self, start, end):
        pattern = []
        covered = start
        stopped = False
        for i, fields in self.fields(self.known, start, end):
            # padding after a return or jump ends the function: what follows belongs to the next one
            if stopped and i.bytes[0] in (0x90, 0xCC):
                break
            stopped = i.mnemonic.startswith("ret") or i.mnemonic == "jmp"
            raw = [re.escape(bytes([b])) for b in i.bytes]
            for offset, _, _ in fields:
                raw[offset:offset + 4] = [b"."] * 4
            pattern.extend(raw)
            covered = i.address + i.size
            if i.mnemonic == "int3":
                break
        return b"".join(pattern), covered - start


def masked_pattern(image, start, length):
    """The bytes at start as a pattern, with what looks like an address or a call distance left open."""
    data = image.bytes(start, length)
    raw = [re.escape(bytes([b])) for b in data]
    for at in range(length - 3):
        value = struct.unpack_from("<I", data, at)[0]
        if image.base + 0x1000 <= value < image.end or (at and data[at - 1] in (0xE8, 0xE9)):
            raw[at:at + 4] = [b"."] * 4
    return b"".join(raw)


def local_match(known, other, other_blob, address):
    """The address the other build uses where the known one uses address, if the code around the references agrees."""
    text_start, text_end = known.text
    blob = known.bytes(text_start, text_end - text_start)
    found = collections.Counter()
    needle = struct.pack("<I", address)
    at = blob.find(needle)
    while at >= 0 and sum(found.values()) < 8:
        for before, after in ((24, 16), (12, 12), (32, 4), (4, 32), (8, 8)):
            if at < before:
                continue
            pattern = re.compile(masked_pattern(known, text_start + at - before, before + 4 + after), re.S)
            hits = [m.start() for _, m in zip(range(2), pattern.finditer(other_blob))]
            if len(hits) == 1:
                found[struct.unpack_from("<I", other_blob, hits[0] + before)[0]] += 1
                break
        at = blob.find(needle, at + 1)
    if not found:
        return None
    best, count = found.most_common(1)[0]
    return best if count == sum(found.values()) else None


def content_match(known, other, address):
    """A read-only table found by what it holds, pointers left open."""
    start, end = other.sections[".rdata"]
    blob = other.bytes(start, end - start)
    for length in (32, 64, 128):
        hits = [m.start() for _, m in zip(range(2), re.compile(masked_pattern(known, address, length), re.S).finditer(blob))]
        if len(hits) == 1:
            return start + hits[0]
    return None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("known")
    parser.add_argument("other")
    parser.add_argument("sources")
    parser.add_argument("--extra", help="further addresses to locate")
    parser.add_argument("--out")
    parser.add_argument("--seed", help="pairs of functions confirmed by hand: <2.50.1516 address> <other address> per line")
    parser.add_argument("--header", help="C++ table of the located addresses for engine/ExeImage.cpp")
    arguments = parser.parse_args()
    known, other = Image(arguments.known), Image(arguments.other)
    matcher = Matcher(known, other)
    addresses = {a for a in source_addresses(arguments.sources) if known.section(a)}
    extra = set()
    if arguments.extra:
        with open(arguments.extra) as listed:
            extra = {int(line, 16) for line in listed if line.strip()}
        addresses |= {a for a in extra if known.section(a)}
    code = sorted(a for a in addresses if known.section(a) == ".text")

    # function starts: the source addresses in .text and every direct call target
    starts = set(code)
    text_start, text_end = known.text
    blob = known.bytes(text_start, text_end - text_start)
    for m in re.finditer(rb"\xE8", blob):
        if m.start() + 5 <= len(blob):
            target = text_start + m.start() + 5 + struct.unpack_from("<i", blob, m.start() + 1)[0]
            if text_start <= target < text_end and target % 16 == 0:
                starts.add(target)
    starts = sorted(starts)
    ends = dict(zip(starts, starts[1:] + [text_end]))

    other_blob = other.bytes(other.text[0], other.text[1] - other.text[0])
    votes = collections.defaultdict(collections.Counter)
    matched = {}

    def learn(start, at, length, votes=votes):
        matched[start] = at
        old = list(matcher.fields(known, start, start + length))
        new = list(matcher.fields(other, at, at + length))
        for (i, fields), (j, others) in zip(old, new):
            if i.mnemonic != j.mnemonic or len(fields) != len(others):
                break
            for (_, value, _), (_, mapped, _) in zip(fields, others):
                if not start <= value < start + length:
                    votes[value][mapped] += 1

    signatures = {}
    for start in starts:
        pattern, length = matcher.signature(start, ends[start])
        if length < 6:
            continue
        signatures[start] = (re.compile(pattern, re.S), length)
        hits = []
        for m in signatures[start][0].finditer(other_blob):
            hits.append(other.text[0] + m.start())
            if len(hits) > 1:
                break
        if len(hits) == 1:
            learn(start, hits[0], length)
    unique = len(matched)

    # functions paired by hand (tools/diffmapped.py): their references are learnt like those of a matched function
    # their references only count where no matched function says anything: the listings may run apart
    if arguments.seed:
        paired = collections.defaultdict(collections.Counter)
        with open(arguments.seed) as listed:
            for line in listed:
                fields = line.split("#")[0].split()
                if not fields:
                    continue
                start, at = (int(x, 16) for x in fields[:2])
                entry = signatures.get(start)
                learn(start, at, entry[1] if entry else ends.get(start, start + 16) - start, paired)
        for value, seen in paired.items():
            if value not in votes:
                votes[value] = seen

    # ambiguous or short functions: take the address that matched callers and tables point at, if the code agrees
    # tables of functions (vtables): where a table is located, its slots correspond one to one
    walked = set()

    def walk_tables():
        for address in addresses:
            if address in walked or known.section(address) == ".text" or address not in votes:
                continue
            walked.add(address)
            at = votes[address].most_common(1)[0][0]
            if not other.section(at):
                continue
            for slot in range(0, 0x400, 4):
                old = struct.unpack("<I", known.bytes(address + slot, 4))[0]
                new = struct.unpack("<I", other.bytes(at + slot, 4))[0]
                if not (text_start <= old < text_end and other.text[0] <= new < other.text[1]):
                    break
                votes[old][new] += 1

    while True:
        walk_tables()
        new = 0
        for start, (pattern, length) in signatures.items():
            if start in matched or start not in votes:
                continue
            at = votes[start].most_common(1)[0][0]
            if other.text[0] <= at < other.text[1] and pattern.match(other_blob, at - other.text[0]):
                learn(start, at, length)
                new += 1
        if not new:
            break

    # identical functions: the linker kept the order, so take the candidate next to the matched neighbours
    def shift_around(address, table, keys):
        at = bisect.bisect_left(keys, address)
        before = table[keys[at - 1]] - keys[at - 1] if at else None
        after = table[keys[at]] - keys[at] if at < len(keys) else None
        return before, after

    while True:
        keys = sorted(matched)
        new = 0
        for start, (pattern, length) in signatures.items():
            if start in matched:
                continue
            for shift in shift_around(start, matched, keys):
                if shift is None:
                    continue
                at = start + shift
                if other.text[0] <= at < other.text[1] and pattern.match(other_blob, at - other.text[0]):
                    learn(start, at, length)
                    new += 1
                    break
        if not new:
            break

    def majority(address):
        best, count = votes[address].most_common(1)[0]
        return best if count * 10 >= sum(votes[address].values()) * 9 else None

    # a code address is only taken when the code there agrees: references and table slots alone are not enough
    def same_code(start, at):
        if not other.text[0] <= at < other.text[1]:
            return False
        pattern, length = matcher.signature(start, ends.get(start, start + 600))
        return length > 0 and re.compile(pattern, re.S).match(other_blob, at - other.text[0]) is not None

    result = {}
    conflicts = set()
    for address in addresses:
        if address in matched:
            result[address] = matched[address]
        elif address in votes:
            if majority(address) is None:
                conflicts.add(address)
            elif known.section(address) != ".text" or same_code(address, majority(address)):
                result[address] = majority(address)

    # inferred: an address between two located ones of its section that moved by the same distance
    inferred = {}
    located = dict(result)
    for value in votes:
        if majority(value) is not None:
            located.setdefault(value, majority(value))
    keys = sorted(located)
    for address in addresses:
        if address in result or address in conflicts:
            continue
        before, after = shift_around(address, located, keys)
        if before is None or before != after:
            continue
        at = address + before
        if other.section(at) != known.section(address):
            continue
        if known.section(address) == ".text":
            entry = signatures.get(address)
            if not entry or not entry[0].match(other_blob, at - other.text[0]):
                continue
        inferred[address] = at

    # data of functions that changed as a whole: match only the instructions around each reference
    by_context = {}
    for address in addresses:
        if address in result or address in inferred or known.section(address) == ".text":
            continue
        at = local_match(known, other, other_blob, address)
        if at is None and known.section(address) == ".rdata":
            at = content_match(known, other, address)
        if at is not None and other.section(at) == known.section(address):
            by_context[address] = at
    inferred.update(by_context)
    print("located by the code around a reference or by content: %d" % len(by_context))

    # two functions of the known build cannot be the same function of the other one (classes the other build lacks match
    # their twins): the one that moved like its neighbours keeps the address, the others have none
    claims = collections.defaultdict(list)
    for address, at in {**inferred, **result}.items():
        if known.section(address) == ".text":
            claims[at].append(address)
    alone = sorted(claimants[0] for claimants in claims.values() if len(claimants) == 1)
    moved = {**inferred, **result}
    dropped = 0
    for at, claimants in claims.items():
        if len(claimants) == 1:
            continue

        def off(address):
            index = bisect.bisect_left(alone, address)
            neighbour = alone[max(index - 1, 0)]
            return abs((at - address) - (moved[neighbour] - neighbour))

        for address in sorted(claimants, key=off)[1:]:
            result.pop(address, None)
            inferred.pop(address, None)
            dropped += 1
    print("code addresses claimed twice, dropped: %d" % dropped)

    print("function starts %d, matched %d (%d by a unique signature)" % (len(signatures), len(matched), unique))
    for name in known.sections:
        wanted = [a for a in addresses if known.section(a) == name]
        if not wanted:
            continue
        found = sum(a in result for a in wanted)
        guessed = sum(a in inferred for a in wanted)
        print("%-7s %5d addresses: %5d found (%.1f %%), %4d inferred from neighbours, %4d open, %d conflicting" % (
            name, len(wanted), found, 100.0 * found / len(wanted), guessed, len(wanted) - found - guessed,
            sum(a in conflicts for a in wanted)))
    if arguments.out:
        with open(arguments.out, "w") as out:
            for address in sorted(addresses):
                if address in result:
                    out.write("%08X %08X found\n" % (address, result[address]))
                elif address in inferred:
                    out.write("%08X %08X inferred\n" % (address, inferred[address]))
                else:
                    out.write("%08X - open\n" % address)

    if arguments.header:
        stamp = pefile.PE(arguments.other, fast_load=True).FILE_HEADER.TimeDateStamp
        pairs = sorted({**inferred, **result}.items())
        with open(arguments.header, "w", newline="\r\n") as out:
            out.write("/* generated by tools/mapaddresses.py: addresses of 2.50.1516 and of the build with the time stamp below.\n"
                      "   Addresses only, no contents of either exe. Do not edit. */\n")
            out.write("inline constexpr uint32_t kStamp_%08X = 0x%08X;\n" % (stamp, stamp))
            out.write("inline constexpr AddressPair kPairs_%08X[] = {\n" % stamp)
            for old, new in pairs:
                out.write("    {0x%08X, 0x%08X},\n" % (old, new))
            out.write("};\n")


if __name__ == "__main__":
    main()
