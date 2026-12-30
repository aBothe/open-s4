# usage: checkrets.py S4_Main.exe build\S4Rebuild-checks.exe (build.cmd checks)
# Reads the hook table (kHooks) out of the built DLL and compares the stack cleanup ("ret N") of
# every rebuilt function with the original it replaces. A mismatch means a wrong calling convention
# or argument list, which corrupts the caller's stack. Exit code 1 if any hook does not match.
import re, sys, struct, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

exe = pefile.PE(sys.argv[1], fast_load=True)
dll = pefile.PE(sys.argv[2], fast_load=True)
eimg, ebase = exe.get_memory_mapped_image(), exe.OPTIONAL_HEADER.ImageBase
dimg, dbase = dll.get_memory_mapped_image(), dll.OPTIONAL_HEADER.ImageBase
md = Cs(CS_ARCH_X86, CS_MODE_32)

# originals that end in a jump through a vtable to a body with a plain ret, where the rebuild calls that body directly:
# 0x57B320 and 0x4D3170 reach CSimpleNet slot 4 (0x57ED60, plain ret; the class has no subclass)
# 0x51A410, 0x5226A0 and 0x4729F0 reach CFogging slots 4 and 5 (0x51B080, 0x51B130) and ObjectBase slot 14 (0x4729B0):
# one body per slot in the family (vtcmp.py), each with a plain ret
# 0x599780 ends in a jump into the CRT's _ftol (plain ret); the rebuild converts in C++
# 0x50F7D0 jumps into _ftol; 0x483840 jumps to 0x41FA60 and to the object's slot 4, both with plain rets
# 0x4C64B0 ends in a jump to CFogging slot 4 (0x51B080, plain ret)
# 0x4041D0 jumps to BB_Support's ~CBBException (no arguments, plain ret); the rebuild jumps to its own
PROVEN_PLAIN_JUMPS = {0x4041D0, 0x4C64B0, 0x57B320, 0x4D3170, 0x51A410, 0x5226A0, 0x4729F0, 0x599780, 0x50F7D0, 0x483840, 0x50AEC0, 0x50F710}


def original_rets(v):
    """rets of a function of the exe, linear sweep up to the last jump target (as rets.py).
    Skipped: "mov eax, imm; ret" (a VC6 catch funclet returning its continuation address).
    A function that starts with "call x; jmp y" is a CRT initializer thunk: y decides."""
    first = list(md.disasm(eimg[v - ebase:v - ebase + 16], v, 2))
    if len(first) == 2 and first[0].mnemonic == 'call' and first[1].mnemonic == 'jmp' and first[1].op_str.startswith('0x'):
        return original_rets(int(first[1].op_str, 16))
    # worklist over the code of the exe (as rebuilt_rets does for the DLL): follows conditional branches, direct
    # jumps (also backwards, into a shared epilogue) and the entries of jump tables ("jmp [table + eax*4]")
    text = next(s for s in exe.sections if s.Name.startswith(b'.text'))
    lo, hi = ebase + text.VirtualAddress, ebase + text.VirtualAddress + text.Misc_VirtualSize
    rets, seen, todo = set(), set(), [v]
    while todo:
        a = todo.pop()
        prev = None
        while lo <= a < hi and a not in seen:
            seen.add(a)
            ins = next(md.disasm(eimg[a - ebase:a - ebase + 16], a), None)
            if ins is None:
                break
            a = ins.address + ins.size
            m = ins.mnemonic
            # a catch funclet ends in "mov eax, <continuation address>; ret": that ret is not the function's own
            funclet = prev is not None and prev.mnemonic == 'mov' and prev.op_str.startswith('eax, 0x') \
                and lo <= int(prev.op_str[4:], 16) < hi
            prev = ins
            if m == 'call' and ins.op_str.startswith('0x') and int(ins.op_str, 16) == 0x5B0280:
                break  # _CxxThrowException (stdcall) never returns: the bytes after it are not this function's
            if m == 'ret':
                if not funclet:
                    rets.add(int(ins.op_str, 16) if ins.op_str else 0)
                break
            if m.startswith('j'):
                if ins.op_str.startswith('0x'):
                    todo.append(int(ins.op_str, 16))
                elif m == 'jmp' and '*' in ins.op_str:
                    m2 = re.search(r'0x[0-9a-f]+', ins.op_str)
                    targets = []
                    if m2:
                        tab = int(m2.group(0), 16)
                        for k in range(256):
                            p = struct.unpack_from('<I', eimg, tab - ebase + 4 * k)[0]
                            if not lo <= p < hi:
                                break
                            targets.append(p)
                    if targets:
                        todo.extend(targets)
                    else:
                        rets.add('jmp')  # a jump through a pointer we cannot read: the callee decides
                    break
                elif m == 'jmp':
                    rets.add('jmp')  # tail call through a register or pointer: the callee decides
                    break
                if m == 'jmp':
                    break
    return rets


def rebuilt_rets(v):
    """rets reachable from a function of the DLL; follows branches and tail jumps inside the DLL"""
    rets, seen, todo = set(), set(), [v]
    end = dbase + len(dimg)
    while todo:
        a = todo.pop()
        while dbase <= a < end and a not in seen:
            seen.add(a)
            ins = next(md.disasm(dimg[a - dbase:a - dbase + 16], a), None)
            if ins is None:
                break
            a = ins.address + ins.size
            m = ins.mnemonic
            if m == 'ret':
                rets.add(int(ins.op_str, 16) if ins.op_str else 0)
                break
            if m.startswith('j'):
                if ins.op_str.startswith('0x'):
                    todo.append(int(ins.op_str, 16))
                if m == 'jmp':
                    if not ins.op_str.startswith('0x'):
                        rets.add('jmp ' + ins.op_str)  # tail call through a pointer: callee decides
                    break
            if m == 'ud2' or m == 'int3':
                break
    return rets


# find the table: first entry is WinMain {0x582800, 55 8B EC 6A FF}
needle = struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF])
pos = dimg.find(needle)
assert pos >= 0, 'hook table not found'
bad = 0
n = 0
while True:
    orig, = struct.unpack_from('<I', dimg, pos)
    if not 0x401000 <= orig < 0x5C0000:
        break
    rebuilt, namep = struct.unpack_from('<II', dimg, pos + 12)
    # the table ends where the rebuilt pointer leaves the DLL's code (data after the table is not a hook)
    dtext = next(s for s in dll.sections if s.Name.startswith(b'.text'))
    if not dbase + dtext.VirtualAddress <= rebuilt < dbase + dtext.VirtualAddress + dtext.Misc_VirtualSize:
        break
    name =dimg[namep - dbase:dimg.index(b'\0', namep - dbase)].decode()
    # the 5 prologue bytes the table expects must be the bytes the exe has at the hooked address
    # (a wrong prologue makes the DLL refuse to hook at load time: "unexpected code at ...")
    # trailing 0x90 is padding for a function shorter than 5 bytes, so only the real prefix is compared
    expected = bytes(dimg[pos + 4:pos + 9]).rstrip(b'\x90')
    actual = bytes(eimg[orig - ebase:orig - ebase + 5])
    if actual[:len(expected)] != expected:
        print('MISMATCH %06X %-40s prologue expected %s actual %s' % (orig, name, expected.hex(' '), actual.hex(' ')))
        bad += 1
    o, r = original_rets(orig), rebuilt_rets(rebuilt)
    # a tail jump through a pointer ('jmp', or 'jmp <operand>' in the DLL) is the same case on both sides: the callee decides
    o = {'jmp' if isinstance(x, str) and x.startswith('jmp') else x for x in o}
    r = {'jmp' if isinstance(x, str) and x.startswith('jmp') else x for x in r}
    tail = {x for x in r if isinstance(x, str)}
    ok = o == r or (len(o) == 1 and r == o | tail) or (o == {'jmp'} and r == tail and tail)
    # a function that only throws has no ret: a plain ret in the thunk is never reached and pops nothing
    ok = ok or (not o and r <= {0})
    ok = ok or (orig in PROVEN_PLAIN_JUMPS and r in ({0}, {0, 'jmp'}))
    if not ok or '-v' in sys.argv:
        print('%-8s %06X %-40s original %-10s rebuilt %s' % ('ok' if ok else 'MISMATCH', orig, name, sorted(o, key=str), sorted(r, key=str)))
    bad += not ok
    n += 1
    pos += 24  # sizeof(hooks::Hook): original, expected[5] (padded), rebuilt, name, assumedUnused (padded)
print('%d hooks checked, %d mismatches' % (n, bad))
sys.exit(1 if bad else 0)
