# usage: rets.py exe addr...  - print the ret instructions of each function (up to the first padding run)
import sys, struct, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); base = pe.OPTIONAL_HEADER.ImageBase
md = Cs(CS_ARCH_X86, CS_MODE_32)
for a in sys.argv[2:]:
    if a.startswith('tbl:'):
        t, n = a[4:].split(','); t = int(t, 16)
        print('table', hex(t), [hex(struct.unpack_from('<I', img, t - base + 4 * i)[0]) for i in range(int(n))]); continue
    v = int(a, 16); rets = []; far = v
    for i in md.disasm(img[v - base:v - base + 0x3000], v):
        if i.mnemonic == 'ret': rets.append(i.op_str or '0')
        if i.mnemonic.startswith('j') and i.op_str.startswith('0x'):
            far = max(far, int(i.op_str, 16))
        if i.mnemonic in ('ret', 'jmp') and i.address >= far: break
    print('%06X ret %s' % (v, sorted(set(rets))))
