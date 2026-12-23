# Compares the compiled code of two builds function by function: python -I tools\objdiff.py <old build\main\obj> <new build\main\obj>
# A refactor that only renames things (accessors for addresses, members for offsets) should leave every function's code as it
# was. Relocated dwords are compared by the name of their target symbol plus the addend, so a moved target is no difference.
# Prints the functions that differ, appeared or disappeared; a difference is not an error, it needs a reason.
import os
import re
import struct
import sys


def functions(path):
    """name -> (code with relocated dwords zeroed, ((offset, target, addend), ...)) for every function of a COFF object"""
    d = open(path, 'rb').read()
    _, nsec, _, symoff, nsym, optsize, _ = struct.unpack_from('<HHIIIHH', d, 0)
    strtab = symoff + 18 * nsym

    def name_at(raw):
        if raw[:4] == b'\0\0\0\0':
            at = strtab + struct.unpack_from('<I', raw, 4)[0]
            raw = d[at:d.index(b'\0', at)]
        # an anonymous namespace is named by a hash of the source file's path, which differs between two checkouts
        return re.sub(r'\?A0x[0-9A-F]+', '?A0x', raw.rstrip(b'\0').decode('latin-1'))

    sections = []
    for i in range(nsec):
        h = 20 + optsize + 40 * i
        _, _, _, size, data, reloc, _, nreloc, _, flags = struct.unpack_from('<8sIIIIIIHHI', d, h)
        sections.append((size, data, reloc, nreloc, flags))

    symbols, i = {}, 0
    while i < nsym:
        at = symoff + 18 * i
        value, section, kind, storage, naux = struct.unpack_from('<IhHBB', d, at + 8)
        symbols[i] = (name_at(d[at:at + 8]), value, section, kind, storage)
        i += 1 + naux

    def target(index, addend):
        name, value, section, _, _ = symbols[index]
        # a section or local data symbol has no stable name: name the target by the bytes it points at (string literals)
        if section > 0 and name.startswith(('.', 'L', '$')):
            size, data, _, _, flags = sections[section - 1]
            if not flags & 0x20 and data:
                return 'data:' + d[data + value + addend:data + value + addend + 16].hex(), 0
        return name, addend

    out = {}
    for number, (size, data, reloc, nreloc, flags) in enumerate(sections, 1):
        if not flags & 0x20:        # IMAGE_SCN_CNT_CODE
            continue
        relocs = [struct.unpack_from('<IIH', d, reloc + 10 * k) for k in range(nreloc)]
        starts = sorted((v, n) for n, v, s, kind, storage in symbols.values() if s == number and kind == 0x20)
        for k, (start, name) in enumerate(starts):
            end = starts[k + 1][0] if k + 1 < len(starts) else size
            code = bytearray(d[data + start:data + end])
            refs = []
            for where, index, _ in relocs:
                if start <= where < end:
                    off = where - start
                    addend = struct.unpack_from('<I', code, off)[0]
                    code[off:off + 4] = b'\0\0\0\0'
                    refs.append((off,) + target(index, addend))
            out[name] = (bytes(code).rstrip(b'\x90\xcc'), tuple(sorted(refs)))
    return out


def main(old, new):
    same = 0
    changed = []
    def objects(root):
        return {os.path.relpath(os.path.join(top, f), root) for top, _, files in os.walk(root) for f in files if f.endswith('.o')}
    # a file on one side only (a source added or removed, or a stale object of an old build) is named, not compared
    for f in sorted(objects(old) ^ objects(new)):
        print('only in %s: %s' % ('old' if f in objects(old) else 'new', f))
    for f in sorted(objects(old) & objects(new)):
        a = functions(os.path.join(old, f))
        b = functions(os.path.join(new, f))
        for n in sorted(set(a) | set(b)):
            if a.get(n) == b.get(n):
                same += 1
            else:
                what = 'added' if n not in a else 'removed' if n not in b else \
                    'code' if a[n][0] != b[n][0] else 'targets'
                changed.append((f, what, n))
    for f, what, n in changed:
        print('%-8s %-40s %s' % (what, f, n))
    print('%d functions identical, %d differ' % (same, len(changed)))
    return 1 if changed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2]))
