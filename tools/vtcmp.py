# usage: vtcmp.py S4_Main.exe <class> [<class> ...]
# Compares the vtables of a class and of every class derived from it (found by the exe's MSVC RTTI), slot by slot.
# A slot with one body in all of them may be called directly (the class's member instead of VFUNC); a slot with several
# bodies has to stay a virtual call unless the receiver's concrete class is known.
# Names come from the kHooks labels in main\src\GameStart.cpp ("-" = not rebuilt), wrapper names from the lines with
# VFUNC(this, n) in <class>.hpp / <class>*.cpp. Only classes of the given exe are seen: a subclass in a DLL is not.
import re, sys, struct, pathlib, pefile

PURECALL = 0x5B037A

pe = pefile.PE(sys.argv[1], fast_load=True)
img = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase
text = next(s for s in pe.sections if s.Name.startswith(b'.text'))
lo, hi = base + text.VirtualAddress, base + text.VirtualAddress + text.Misc_VirtualSize
src = pathlib.Path(__file__).resolve().parent.parent / 'main' / 'src'


def u32(va):
    return struct.unpack_from('<I', img, va - base)[0]


def inside(va, room=4):
    return base <= va < base + len(img) - room


def type_name(td):
    """".?AVCWalking@@" -> "CWalking"; nested names come out as Outer::Inner"""
    raw = img[td - base + 8: td - base + 200].split(b'\0')[0].decode('latin-1')
    if not raw.startswith(('.?AV', '.?AU')):
        return None
    return '::'.join(reversed(raw[4:].rstrip('@').split('@')))


def find_vtables():
    """name -> list of (vtable address, offset in the object, base class names)"""
    found = {}
    for off in range(0, len(img) - 8, 4):
        col = struct.unpack_from('<I', img, off)[0]
        if not inside(col, 20) or u32(col) != 0:
            continue
        td, chd = u32(col + 12), u32(col + 16)
        if not inside(td, 12) or not inside(chd, 16):
            continue
        name = type_name(td)
        if name is None:
            continue
        count, array = u32(chd + 8), u32(chd + 12)
        bases = [type_name(u32(u32(array + 4 * i))) for i in range(count)]
        found.setdefault(name, []).append((base + off + 4, u32(col + 4), bases))
    return found


def slots(vtable):
    result, va = [], vtable
    while inside(va) and lo <= u32(va) < hi:
        result.append(u32(va))
        va += 4
    return result


def hook_names():
    text_ = (src / 'GameStart.cpp').read_text(encoding='latin-1')
    names = {}
    for m in re.finditer(r'\{0x([0-9A-Fa-f]{8}), \{[^}]*\}, \(void \*\)[\w:]+, "([^"]*)"', text_):
        names[int(m.group(1), 16)] = re.sub(r'\s*\(.*', '', m.group(2))
    return names


def wrapper_names(cls):
    """slot -> member of cls whose body calls VFUNC(this, slot)"""
    result = {}
    stem = cls.split('::')[-1]
    for path in list(src.rglob(stem + '.hpp')) + list(src.rglob(stem + '*.cpp')):
        current = None
        for line in path.read_text(encoding='latin-1').splitlines():
            m = re.match(r'\s*[\w:<>&*]+[\s*&]+(?:\w+::)?(\w+)\([^;]*\)\s*(\{|$|/\*)', line)
            if m:
                current = m.group(1)
            m = re.search(r'VFUNC\(\s*this\s*,\s*(\d+)\s*\)', line)
            if m and current:
                result[int(m.group(1))] = current
    return result


def report(cls, tables, names):
    if cls not in tables:
        print('%s: no vtable in the RTTI' % cls)
        return 1
    family = sorted((n for n, v in tables.items() if any(cls in t[2] for t in v)), key=lambda n: (n != cls, n))
    main = {}
    for n in family:
        primary = [t for t in tables[n] if t[1] == 0]
        secondary = [t for t in tables[n] if t[1] != 0]
        if secondary:
            print('note: %s has further vtables at offsets %s (not compared)' % (n, ', '.join(str(t[1]) for t in secondary)))
        if primary:
            main[n] = slots(primary[0][0])
    # a base with another primary base first (multiple inheritance) would shift the slots: say so
    for n in family:
        if n != cls and main.get(n) is not None and len(main[n]) < len(main[cls]):
            print('note: %s has fewer slots than %s; %s is probably not its primary base' % (n, cls, cls))
    print('%s family: %d classes' % (cls, len(main)))
    for i, n in enumerate(main):
        print('  [%d] %-32s vtable %06X  %d slots' % (i, n, [t for t in tables[n] if t[1] == 0][0][0], len(main[n])))
    wrappers = wrapper_names(cls)
    print('\nslot  verdict   %s wrapper      bodies (address name: classes by number)' % cls)
    for slot in range(max(len(v) for v in main.values())):
        bodies = {}
        for i, n in enumerate(main):
            if slot < len(main[n]):
                bodies.setdefault(main[n][slot], []).append(i)
        real = {a: c for a, c in bodies.items() if a != PURECALL}
        if slot >= len(main[cls]):
            verdict = 'added'      # not a slot of cls itself
        elif not real:
            verdict = 'pure'
        else:
            verdict = 'DIRECT' if len(real) == 1 else 'virtual'
        parts = []
        for a, c in sorted(bodies.items(), key=lambda kv: kv[1]):
            label = '(pure)' if a == PURECALL else names.get(a, '-')
            parts.append('%06X %s: %s' % (a, label, ','.join(map(str, c))))
        print('%4d  %-8s  %-22s %s' % (slot, verdict, wrappers.get(slot, ''), ' | '.join(parts)))
    return 0


all_tables = find_vtables()
all_names = hook_names()
status = 0
for wanted in sys.argv[2:]:
    status |= report(wanted, all_tables, all_names)
    print()
sys.exit(status)
