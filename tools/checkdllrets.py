# usage: python -I tools\checkdllrets.py [build\S4Rebuild.dll]
# The checkrets.py of the hooks into the other game DLLs (needs pefile, capstone): every table entry must
# be in the built DLL, have the original's "ret N" values and its 5 expected bytes.
import os, re, struct, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(here)
game = os.path.join(repo, '..', '..')
DLL = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, 'build', 'S4Rebuild.dll')
TABLES = (('EventEngine.dll', 'eventengine/EventEngineHooks.cpp'),
          ('GuiEngine2.dll', 'guiengine/GuiEngineHooks.cpp'),
          ('SoundEngine.dll', 'soundengine/SoundEngineHooks.cpp'),
          ('VideoEngine.dll', 'videoengine/VideoEngineHooks.cpp'),
          ('BB_Support.dll', 'bbsupport/BBSupportHooks.cpp'),
          ('MapAccess.dll', 'mapaccess/MapAccessHooks.cpp'),
          ('EconomyAI.dll', 'economyai/EconomyAIHooks.cpp'))

dll = pefile.PE(DLL, fast_load=True)
dimg, dbase = dll.get_memory_mapped_image(), dll.OPTIONAL_HEADER.ImageBase
src = open(os.path.join(here, 'checkrets.py')).read()
walkers = src[src.index('def original_rets'):src.index('# find the table')]
# checked by hand: the rebuilt side ends in a tail jump (or a helper call) that the walker cannot follow
KNOWN = {0x1840125D, 0x18401F18, 0x18401F68, 0x19001D69, 0x19001F60, 0x19002362, 0x1900236F,
         0x188075D0,
         0x18804B60,  # the event switch ends in a jump table
         0x1980F5B0}  # EconomyAI: a switch compiled to a jump table
bad_total = 0
for name, table in TABLES:
    pe = pefile.PE(os.path.join(game, name))
    img, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    ns = {'re': re, 'struct': struct, 'exe': pe, 'md': Cs(CS_ARCH_X86, CS_MODE_32),
          'eimg': img, 'ebase': base, 'dimg': dimg, 'dbase': dbase}
    exec(walkers, ns)  # reuse the two walkers of checkrets.py
    text = open(os.path.join(repo, 'main', 'src', 'engine', table), encoding='latin-1').read()
    n = bad = 0
    for m in re.finditer(r'\{\s*0x([0-9A-Fa-f]{8})[uU]?\s*,\s*\{([^}]*)\}', text):
        orig = int(m.group(1), 16)
        expect = bytes(int(x.strip(), 16) for x in m.group(2).split(','))
        n += 1
        pos = dimg.find(struct.pack('<I', orig) + expect)
        if pos < 0 or img[orig - base:orig - base + 5] != expect:
            bad += 1
            print('%08X not found in the built DLL, or wrong bytes' % orig)
            continue
        rebuilt, tag = struct.unpack_from('<II', dimg, pos + 12)
        label = dimg[tag - dbase:dimg.index(b'\0', tag - dbase)].decode()
        o, r = ns['original_rets'](orig), ns['rebuilt_rets'](rebuilt)
        if o != r and orig not in KNOWN:
            bad += 1
            print('%08X %-50s original %s rebuilt %s' % (orig, label, sorted(o, key=str), sorted(r, key=str)))
    print(name, n, 'hooks checked,', bad, 'mismatches')
    bad_total += bad
sys.exit(1 if bad_total else 0)
