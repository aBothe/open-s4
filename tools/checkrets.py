# usage: checkrets.py S4_Main.exe build\S4Rebuild.dll
# Reads the hook table (kHooks) out of the built DLL and compares the stack cleanup ("ret N") of
# every rebuilt function with the original it replaces. A mismatch means a wrong calling convention
# or argument list, which corrupts the caller's stack. Exit code 1 if any hook does not match.
import sys, struct, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

exe = pefile.PE(sys.argv[1], fast_load=True)
dll = pefile.PE(sys.argv[2], fast_load=True)
eimg, ebase = exe.get_memory_mapped_image(), exe.OPTIONAL_HEADER.ImageBase
dimg, dbase = dll.get_memory_mapped_image(), dll.OPTIONAL_HEADER.ImageBase
md = Cs(CS_ARCH_X86, CS_MODE_32)


def original_rets(v):
    """rets of a function of the exe, linear sweep up to the last jump target (as rets.py).
    Skipped: "mov eax, imm; ret" (a VC6 catch funclet returning its continuation address).
    A function that starts with "call x; jmp y" is a CRT initializer thunk: y decides."""
    first = list(md.disasm(eimg[v - ebase:v - ebase + 16], v, 2))
    if len(first) == 2 and first[0].mnemonic == 'call' and first[1].mnemonic == 'jmp' and first[1].op_str.startswith('0x'):
        return original_rets(int(first[1].op_str, 16))
    rets, far, prev = set(), v, None
    for i in md.disasm(eimg[v - ebase:v - ebase + 0x3000], v):
        funclet = prev is not None and prev.mnemonic == 'mov' and prev.op_str.startswith('eax, 0x')
        prev = i
        if i.mnemonic == 'ret' and not funclet:
            rets.add(int(i.op_str, 16) if i.op_str else 0)
        if i.mnemonic.startswith('j') and i.op_str.startswith('0x'):
            far = max(far, int(i.op_str, 16))
        if i.mnemonic in ('ret', 'jmp') and i.address >= far:
            if i.mnemonic == 'jmp' and not i.op_str.startswith('0x') and '*' not in i.op_str:
                rets.add('jmp')  # ends in a tail call through a pointer (a vfunc): the callee decides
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
    name = dimg[namep - dbase:dimg.index(b'\0', namep - dbase)].decode()
    o, r = original_rets(orig), rebuilt_rets(rebuilt)
    tail = {x for x in r if isinstance(x, str)}
    ok = o == r or (len(o) == 1 and r == o | tail) or (o == {'jmp'} and r == tail and tail)
    if not ok or '-v' in sys.argv:
        print('%-8s %06X %-40s original %-10s rebuilt %s' % ('ok' if ok else 'MISMATCH', orig, name, sorted(o), sorted(r, key=str)))
    bad += not ok
    n += 1
    pos += 20
print('%d hooks checked, %d mismatches' % (n, bad))
sys.exit(1 if bad else 0)
