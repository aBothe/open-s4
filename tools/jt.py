# jt.py exe base_of_dword_table n [byte_table bias count]
import sys, struct, pefile
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); B = pe.OPTIONAL_HEADER.ImageBase
t = int(sys.argv[2], 16); n = int(sys.argv[3])
tg = [struct.unpack_from('<I', img, t - B + 4*i)[0] for i in range(n)]
print('targets', [hex(x) for x in tg])
if len(sys.argv) > 4:
    bt = int(sys.argv[4], 16); bias = int(sys.argv[5], 16); cnt = int(sys.argv[6], 0)
    m = {}
    for i in range(cnt):
        m.setdefault(img[bt - B + i], []).append(hex(i + bias))
    for k, v in sorted(m.items()): print(k, hex(tg[k]), v if len(v) < 20 else '(default %d values)' % len(v))
