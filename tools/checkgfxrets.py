# Needs the kGfxHooks table, which is gone since GfxEngine.dll is not loaded: use a build of commit ea5cc483 or earlier.
# usage: python -I tools\checkgfxrets.py [build\S4Rebuild.exe] [GfxEngine.dll]
# The checkrets.py of the GfxEngine.dll hooks (needs pefile, capstone): every kGfxHooks entry of the built DLL must have
# the original's "ret N" values and its 5 expected bytes. Run it after changing GfxEngineHooks.cpp.
import os, re, struct, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(here)
DLL = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, 'build', 'S4Rebuild.exe')
GFX = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, '..', '..', 'GfxEngine.dll')

exe, dll = pefile.PE(GFX), pefile.PE(DLL, fast_load=True)
dimg, dbase = dll.get_memory_mapped_image(), dll.OPTIONAL_HEADER.ImageBase
ns = {'re': re, 'struct': struct, 'exe': exe, 'md': Cs(CS_ARCH_X86, CS_MODE_32),
      'eimg': exe.get_memory_mapped_image(), 'ebase': exe.OPTIONAL_HEADER.ImageBase, 'dimg': dimg, 'dbase': dbase}
# reuse the two walkers of checkrets.py
src = open(os.path.join(here, 'checkrets.py')).read()
exec(src[src.index('def original_rets'):src.index('# find the table')], ns)

# the table is found by its first entry
pos = dimg.find(struct.pack('<I', 0x18C04F80) + bytes([0x56, 0x8B, 0xF1, 0x83, 0xC8]))
assert pos >= 0, 'kGfxHooks not found in ' + DLL
n = bad = 0
while True:
    orig, = struct.unpack_from('<I', dimg, pos)
    if not 0x18C01000 <= orig < 0x18C40000:
        break
    rebuilt, tag = struct.unpack_from('<II', dimg, pos + 12)
    if not 0 <= tag - dbase < len(dimg):    # past the table: unrelated data that looks like an address
        break
    name = dimg[tag - dbase:dimg.index(b'\0', tag - dbase)].decode()
    o, r = ns['original_rets'](orig), ns['rebuilt_rets'](rebuilt)
    same = bytes(ns['eimg'][orig - ns['ebase']:orig - ns['ebase'] + 5]) == bytes(dimg[pos + 4:pos + 9])
    if o != r or not same:
        bad += 1
        print('%08X %-40s original %s rebuilt %s bytes %s' % (orig, name, sorted(o, key=str), sorted(r, key=str), same))
    n += 1
    pos += 20
print(n, 'gfx hooks checked,', bad, 'mismatches')
sys.exit(1 if bad else 0)
