"""Count the functions of S4_Main.exe that have no hook, and the bytes they take.

usage: python tools/unhooked.py S4_Main.exe build/S4Rebuild-checks.exe funcs.txt [list.txt]
  funcs.txt: tools\\ghidra.ps1 Funcs.java <log> <funcs.txt> 0x401000 0x5C0000
  list.txt:  optional output, one line per unhooked function: address, bytes, kind

Function starts are the union of the Ghidra functions, the hooked addresses (kHooks of the built DLL), the slots of
the RTTI vtables, the targets of direct calls found in the code of all these, and the aligned code found in the gaps
between them (VC6 starts functions on 16 bytes; this finds the callbacks reached only through a pointer). A function
ends at the next start at the latest, so no byte counts twice. The addresses in tools/excluded.txt (replaced library
code, not to be rebuilt) are left out of the unhooked figures and of list.txt.
"""
import bisect, collections, os, re, struct, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

if len(sys.argv) < 4:
    sys.exit(__doc__)
exe = pefile.PE(sys.argv[1], fast_load=True)
dll = pefile.PE(sys.argv[2], fast_load=True)
eimg, ebase = exe.get_memory_mapped_image(), exe.OPTIONAL_HEADER.ImageBase
dimg, dbase = dll.get_memory_mapped_image(), dll.OPTIONAL_HEADER.ImageBase
md = Cs(CS_ARCH_X86, CS_MODE_32)
text = next(s for s in exe.sections if s.Name.startswith(b'.text'))
lo, hi = ebase + text.VirtualAddress, ebase + text.VirtualAddress + text.Misc_VirtualSize
MAIN_END = 0x5A0000  # the range of the earlier coverage figure; above: XML, Lua core, CRT glue, funclets


def u32(va):
    return struct.unpack_from('<I', eimg, va - ebase)[0]


def hooked_addresses():
    """the kHooks table of the DLL, walked as checkrets.py does"""
    pos = dimg.find(struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]))
    assert pos >= 0, 'hook table not found'
    dtext = next(s for s in dll.sections if s.Name.startswith(b'.text'))
    out = []
    while True:
        orig, = struct.unpack_from('<I', dimg, pos)
        rebuilt, = struct.unpack_from('<I', dimg, pos + 12)
        if not (0x401000 <= orig < 0x5C0000 and
                dbase + dtext.VirtualAddress <= rebuilt < dbase + dtext.VirtualAddress + dtext.Misc_VirtualSize):
            return out
        out.append(orig)
        pos += 24


def vtable_slots():
    """the slots of every vtable with a complete object locator (as rtti.py finds them)"""
    n = len(eimg)
    slots = set()
    for o in range(0, n - 8, 4):
        col = struct.unpack_from('<I', eimg, o)[0]
        if not ebase <= col < ebase + n - 20 or u32(col) != 0:
            continue
        td = u32(col + 12)
        if not ebase <= td < ebase + n - 12 or eimg[td - ebase + 8:td - ebase + 12] != b'.?AV':
            continue
        va = ebase + o + 4
        while lo <= u32(va) < hi:
            slots.add(u32(va))
            va += 4
    return slots


def walk(start, end):
    """(addresses of the code bytes reachable from start below end, direct call targets)"""
    body, calls, seen, todo = set(), set(), set(), [start]
    while todo:
        a = todo.pop()
        while start <= a < end and a not in seen:
            seen.add(a)
            ins = next(md.disasm(eimg[a - ebase:a - ebase + 16], a), None)
            if ins is None:
                break
            body.update(range(a, min(a + ins.size, end)))
            a += ins.size
            m, op = ins.mnemonic, ins.op_str
            if m == 'call' and op.startswith('0x'):
                calls.add(int(op, 16))
                if int(op, 16) == 0x5B0280:  # _CxxThrowException does not return
                    break
            elif m in ('ret', 'int3'):
                break
            elif m.startswith('j'):
                if op.startswith('0x'):
                    todo.append(int(op, 16))
                elif m == 'jmp':
                    t = re.search(r'\*4 \+ (0x[0-9a-f]+)', op)
                    if t:
                        p = int(t.group(1), 16)
                        while lo <= u32(p) < hi:
                            todo.append(u32(p))
                            p += 4
                if m == 'jmp':
                    break
    return body, calls


ghidra = {}
for line in open(sys.argv[3]):
    m = re.match(r'([0-9a-f]{8}) size=(\d+) purge=\S+ (\S+)', line)
    if m and lo <= int(m.group(1), 16) < hi:
        ghidra[int(m.group(1), 16)] = (int(m.group(2)), m.group(3))
hook_list = hooked_addresses()
hooks = set(hook_list)
slots = vtable_slots()

starts = set(ghidra) | hooks | slots
scanned = set()
while True:
    order = sorted(starts)
    found = set()
    bodies = {}
    for i, a in enumerate(order):
        end = order[i + 1] if i + 1 < len(order) else hi
        body, calls = walk(a, end)
        if a in ghidra:
            body.update(range(a, min(a + ghidra[a][0], end)))
        bodies[a] = body
        found |= {c for c in calls if lo <= c < hi}
    if not found <= starts:
        starts |= found
        continue
    covered = set().union(*bodies.values())
    gap = set()
    # in address order: what an accepted candidate reaches by its own branches is not a further start
    for a in range(lo + (-lo % 16), hi - 4, 16):
        o = a - ebase
        # nop padding or a ret before it (0xCC is no padding here: the asserts have an inline int3), code at it, and
        # not a jump table (a dword that points into .text)
        if (a not in covered and (eimg[o - 1] in (0x90, 0xC3) or eimg[o - 3] == 0xC2)
                and eimg[o] not in (0x90, 0xCC, 0x00) and not lo <= u32(a) < hi):
            i = bisect.bisect_right(order, a)
            covered |= walk(a, order[i] if i < len(order) else hi)[0]
            gap.add(a)
    if gap <= starts:
        break
    starts |= gap
    scanned |= gap


def kind(a):
    name = ghidra.get(a, (0, ''))[1]
    head = eimg[a - ebase:a - ebase + 24]
    if name.startswith(('Unwind@', 'Catch@')):
        return 'unwind/catch funclet'
    if name.startswith('thunk_') or (len(bodies[a]) <= 16 and (head[0] in (0xE9, 0xEB) or head[:2] == b'\xff\x25')):
        return 'jump thunk'
    if name and not name.startswith(('FUN_', 'caseD_')):
        return 'library (named by Ghidra)'
    # compiler glue of static objects: "push dtor; call atexit; pop ecx; ret", "mov ecx, object; jmp ctor/dtor"
    if (head[0] == 0x68 and head[5] == 0xE8 and head[10] == 0x59) or (head[0] == 0xB9 and head[5] in (0xE9, 0xFF)):
        return 'static object glue'
    if len(bodies[a]) <= 16:
        return 'stub (16 bytes or less)'
    # VC6 frame: push -1; push handler; mov eax, fs:[0] in either order, or mov eax, handler; call __EH_prolog
    if b'\x64\xa1\x00\x00\x00\x00' in head or (head[0] == 0xB8 and head[5] == 0xE8 and u32(a + 1) >= MAIN_END):
        return 'exception-framed'
    return 'other'


with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'excluded.txt'), encoding='utf-8') as f:
    excluded = {int(line.split('#')[0], 16) for line in f if line.split('#')[0].strip()} - hooks
rest = sorted(starts - hooks - excluded)
kinds = {a: kind(a) for a in rest}
print('hook entries %d, distinct addresses %d (%d without a Ghidra function)'
      % (len(hook_list), len(hooks), len(hooks - set(ghidra))))
print('function starts %d: Ghidra %d, added by hooks %d, by vtables %d, by calls and gap scan %d (%d of them by the scan)'
      % (len(starts), len(ghidra), len(hooks - set(ghidra)), len(slots - set(ghidra) - hooks),
         len(starts - set(ghidra) - hooks - slots), len(scanned)))
print('left out as replaced library code (tools/excluded.txt): %d functions, %d bytes'
      % (len(excluded & starts), sum(len(bodies[a]) for a in excluded & starts)))
print('vtable slot functions without a hook: %d: %s' % (len(slots - hooks - excluded), ', '.join(
    '0x%06X %d %s' % (a, len(bodies[a]), kinds[a]) for a in sorted(slots - hooks - excluded))))
g = [a for a in ghidra if a < MAIN_END]
print('Ghidra functions and sizes only, 0x401000-0x%06X: %d of %d bytes hooked'
      % (MAIN_END, sum(ghidra[a][0] for a in g if a in hooks), sum(ghidra[a][0] for a in g)))
for title, a0, a1 in (('0x401000-0x%06X' % MAIN_END, lo, MAIN_END), ('0x%06X-end' % MAIN_END, MAIN_END, hi)):
    inside = [a for a in starts if a0 <= a < a1 and a not in excluded]
    total = sum(len(bodies[a]) for a in inside)
    done = [a for a in inside if a in hooks]
    hb = sum(len(bodies[a]) for a in done)
    print('\n%s: hooked %d of %d functions (%.1f %%), %d of %d bytes (%.1f %%); unhooked %d functions, %d bytes'
          % (title, len(done), len(inside), 100 * len(done) / len(inside), hb, total, 100 * hb / total,
             len(inside) - len(done), total - hb))
    count, size = collections.Counter(), collections.Counter()
    for a in inside:
        if a not in hooks:
            count[kinds[a]] += 1
            size[kinds[a]] += len(bodies[a])
    for k, s in size.most_common():
        print('  %-28s %5d functions %8d bytes' % (k, count[k], s))
big = [a for a in rest if a < MAIN_END and kinds[a] in ('other', 'exception-framed')]
print('\nsize of the unhooked game functions (other + exception-framed):')
for a0, a1 in ((0, 64), (64, 256), (256, 1024), (1024, 1 << 30)):
    g = [a for a in big if a0 < len(bodies[a]) <= a1]
    print('  %s bytes: %d functions, %d bytes' % ('over %d' % a0 if a1 > 1 << 20 else '%d-%d' % (a0 + 1, a1),
                                                   len(g), sum(len(bodies[a]) for a in g)))
print('\nby 64 KiB block: functions, bytes')
for blk in sorted({a >> 16 for a in big}):
    g = [a for a in big if a >> 16 == blk]
    print('  0x%06X %4d %7d' % (blk << 16, len(g), sum(len(bodies[a]) for a in g)))
print('\nlargest: ' + ', '.join('0x%06X %d%s' % (a, len(bodies[a]), ' (EH)' if kinds[a] == 'exception-framed' else '')
                              for a in sorted(big, key=lambda a: -len(bodies[a]))[:30]))
if len(sys.argv) > 4:
    with open(sys.argv[4], 'w') as f:
        f.writelines('%06X %d %s\n' % (a, len(bodies[a]), kinds[a]) for a in rest)
