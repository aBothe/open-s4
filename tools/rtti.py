# rtti.py exe [filter] - map vtables to class names via MSVC RTTI (COL -> TypeDescriptor)
import sys, struct, pefile
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); B = pe.OPTIONAL_HEADER.ImageBase
flt = sys.argv[2] if len(sys.argv) > 2 else ''
n = len(img)
def u32(o): return struct.unpack_from('<I', img, o)[0]
res = []
for o in range(0, n - 8, 4):
    col = u32(o)
    if not (B <= col < B + n - 20): continue
    c = col - B
    if u32(c) != 0: continue
    td = u32(c + 12)
    if not (B <= td < B + n - 12): continue
    name = img[td - B + 8: td - B + 80].split(b'\0')[0]
    if not name.startswith(b'.?AV'): continue
    vt = B + o + 4
    if flt.encode() in name:
        res.append((name.decode(), vt, u32(c + 4)))
for nm, vt, off in sorted(res): print('%-40s vtable %06X  offset %d  first %06X %06X %06X' % (nm, vt, off, u32(vt-B), u32(vt-B+4), u32(vt-B+8)))
