# cfgvars.py exe xrefs.txt - classify the static initializers of config variables (callers of 0x4498C0)
import sys, re, struct, pefile, collections
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); B = 0x400000
md = Cs(CS_ARCH_X86, CS_MODE_32)
def cstr(a):
    e = img.find(b'\0', a - B); return img[a - B:e].decode('latin1')
line = [l for l in open(sys.argv[2]) if l.startswith('4498C0')][0]
funcs = sorted(set(int(m, 16) for m in re.findall(r'\(FUN_([0-9a-f]+),', line)))
shapes = collections.Counter(); out = []; odd = []
for f in funcs:
    ins = []
    for i in md.disasm(img[f - B:f - B + 0x60], f):
        ins.append(i)
        if i.mnemonic == 'ret': break
    shape = ' '.join(i.mnemonic for i in ins); shapes[shape] += 1
    ops = [i.op_str for i in ins]
    if shape == 'push push push mov call ret' and ins[4].op_str == '0x4498c0':
        d = int(ops[0], 16) if ops[0].startswith('0x') else int(ops[0]); d = d - (1 << 32) if d >= 1 << 31 else d
        out.append((f, int(ops[3].split(', ')[1], 16), cstr(int(ops[2], 16)), cstr(int(ops[1], 16)), d))
    else:
        odd.append((f, '; '.join('%s %s' % (i.mnemonic, i.op_str) for i in ins)))
for s, n in shapes.most_common(): print(n, s)
print('simple', len(out), 'odd', len(odd))
for o in odd[:12]: print(hex(o[0]), o[1])
import json; json.dump({'simple': out, 'odd': odd}, open('cfgvars.json', 'w'))
