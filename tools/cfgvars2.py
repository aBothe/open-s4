# cfgvars2.py exe - for every config-variable initializer find its CRT thunk, atexit registration and destructor stub
import sys, json, struct, pefile, collections
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); B = 0x400000
md = Cs(CS_ARCH_X86, CS_MODE_32)
def ins(a, n=12):
    r = []
    for i in md.disasm(img[a - B:a - B + 0x40], a):
        r.append(i)
        if i.mnemonic in ('ret', 'jmp') and len(r) > 1 or len(r) >= n: break
    return r
data = json.load(open('cfgvars.json'))['simple']
text = pe.sections[0]; tlo = text.VirtualAddress; thi = tlo + text.Misc_VirtualSize
res = []; bad = collections.Counter()
for f, var, sec, key, d in data:
    # thunk: e8 <rel to f> e9 <rel to reg>
    t = None
    for cand in range(f - 0x40, f):
        o = cand - B
        if img[o] == 0xE8 and cand + 5 + struct.unpack_from('<i', img, o + 1)[0] == f and img[o + 5] == 0xE9:
            t = cand; break
    if t is None: bad['nothunk'] += 1; continue
    reg = t + 10 + struct.unpack_from('<i', img, t - B + 6)[0]
    r = ins(reg, 4)
    if [i.mnemonic for i in r] != ['push', 'call', 'pop', 'ret'] or r[1].op_str != '0x5b0204':
        bad['reg'] += 1
        if bad['reg'] < 3: print(hex(f), hex(t), hex(reg), [(i.mnemonic, i.op_str) for i in r])
        continue
    dt = int(r[0].op_str, 16)
    q = ins(dt, 9)
    m = ' '.join(i.mnemonic for i in q)
    if m == 'mov mov test jne or mov mov jmp' and q[7].op_str == '0x449910':
        guard = int(q[0].op_str.split('[')[1].rstrip(']'), 16); bit = int(q[1].op_str.split(', ')[1], 16)
        v2 = int(q[6].op_str.split(', ')[1], 16)
    elif m == 'mov jmp' and q[1].op_str == '0x449910':
        guard = 0; bit = 0; v2 = int(q[0].op_str.split(', ')[1], 16)
    else:
        bad['dtor:' + m] += 1; continue
    if v2 != var: bad['var'] += 1; continue
    res.append(dict(thunk=t, init=f, reg=reg, dtor=dt, var=var, section=sec, key=key, default=d, guard=guard, bit=bit,
                    bytes=list(img[t - B:t - B + 5])))
print(len(res), dict(bad))
json.dump(res, open('cfgvars2.json', 'w'))
for r in res:
    if r['key'] in ('ShowVideos', 'Fullscreen', 'PlayerName', 'MusicEnabled'): print({k: (hex(v) if isinstance(v, int) else v) for k, v in r.items() if k != 'bytes'})
