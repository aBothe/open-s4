# usage: disasm.py <exe> <start> <end>   - linear disassembly with string/IAT annotations
import sys, re, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1]); img = pe.get_memory_mapped_image(); base = pe.OPTIONAL_HEADER.ImageBase
imps = {i.address: (e.dll.decode() + '!' + (i.name.decode() if i.name else '#%d' % i.ordinal)) for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports}
def s(v):
    r = v - base
    if 0 <= r < len(img):
        e = img.find(b'\0', r); t = img[r:e]
        if 2 < len(t) < 90 and all(32 <= c < 127 or c in (9, 10) for c in t): return repr(t.decode())
a, b = int(sys.argv[2], 16), int(sys.argv[3], 16)
for i in Cs(CS_ARCH_X86, CS_MODE_32).disasm(img[a - base:b - base], a):
    note = ''
    for m in re.findall(r'0x[0-9a-f]+', i.op_str):
        v = int(m, 16)
        if v in imps: note += ' ' + imps[v]
        elif s(v): note += ' ' + s(v)
    print('%08x  %-6s %s%s' % (i.address, i.mnemonic, i.op_str, ('   ;' + note) if note else ''))
