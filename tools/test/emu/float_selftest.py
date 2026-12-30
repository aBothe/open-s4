# usage: python -I tools\test\emu\float_selftest.py [game folder] [build\S4Rebuild-checks.exe] [-j workers]
# Offline differential selftest of the float arithmetic of rebuilt functions. Needs pefile and unicorn; no game is started.
#   - GfxEngine.dll GetRenderHeight (0x18C07E90, stdcall this + value, ret 8): value * CameraWidthFloat * 1.65f * 1/32,
#     rounded by fistp, then >> 16. Swept over many widths and values, including exact ties (product = k + 0.5).
#   - GfxEngine.dll SetCameraTriangleSize (0x18C07E00) and SetTriangleSize (0x18C05160), stdcall this + size: the float
#     scale stores and the lift tables; the whole writable data of GfxEngine.dll is compared after each call.
# Every case runs twice: on the untouched game DLL, and on the game DLL with the rebuilt program's hook entered by a jump at
# the original address. Compared: the return values and the writable data. Each run is made with the x87 control word
# 0x027F and with 0x037F.
# Exit code 0: all cases identical.
import collections, os, random, re, struct, sys
from fractions import Fraction
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(os.path.dirname(here)))
sys.path.insert(0, here)
import parallel                             # takes -j out of sys.argv
GAME = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, '..', '..')
DLL = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, 'build', 'S4Rebuild-checks.exe')
CW_VALUES = (0x027F, 0x037F)

# ---- the images ----
def load(path):
    pe = pefile.PE(path)
    return pe, bytes(pe.get_memory_mapped_image()), pe.OPTIONAL_HEADER.ImageBase

gfx_pe, gimg, GBASE = load(os.path.join(GAME, 'GfxEngine.dll'))
dll_pe, dimg, DBASE = load(DLL)
assert GBASE == 0x18C00000, 'unexpected image base'
DLL_CODE = (DBASE + 0x1000, DBASE + 0x1000 + dll_pe.sections[0].Misc_VirtualSize)

GET_RENDER_HEIGHT = 0x18C07E90
SET_CAMERA_TRIANGLE = 0x18C07E00      # IGfxEngine::SetCameraTriangleSize (stdcall, this + size)
SET_TRIANGLE = 0x18C05160             # IGfxEngine::SetTriangleSize (stdcall, this + size)
GFX_DATA = (0x18C38000, 0x18CBB000)   # the writable sections of GfxEngine.dll
CAMERA_WIDTH = 0x18C3A50C           # float global, CameraWidthFloat
HEAP, STACK, STUB, SCRATCH = 0x20000000, 0x30000000, 0x40000000, 0x50000000
FTOL_CODE, PRELUDE, RET = STUB + 0x2000, STUB + 0x2100, STUB + 0x2200
CW_ADDR = SCRATCH + 0x10
EBX, ESI, EDI, EBP = X.UC_X86_REG_EBX, X.UC_X86_REG_ESI, X.UC_X86_REG_EDI, X.UC_X86_REG_EBP


def read_hook(orig, gimg_, gbase):
    """the hook table entry of orig in the built DLL: {address, 5 expected bytes, replacement, tag}; the expected bytes
    must be the game's own bytes at orig. Returns the replacement address."""
    expect = gimg_[orig - gbase:orig - gbase + 5]
    pat = struct.pack('<I', orig) + expect
    hits, pos = [], dimg.find(pat)
    while pos >= 0:
        hits.append(pos)
        pos = dimg.find(pat, pos + 1)
    assert len(hits) == 1, '%08X: %d hook entries' % (orig, len(hits))
    rebuilt, = struct.unpack_from('<I', dimg, hits[0] + 12)
    assert DLL_CODE[0] <= rebuilt < DLL_CODE[1], '%08X: replacement %08X is outside the code' % (orig, rebuilt)
    return rebuilt


HOOKS = {GET_RENDER_HEIGHT: read_hook(GET_RENDER_HEIGHT, gimg, GBASE),
         SET_CAMERA_TRIANGLE: read_hook(SET_CAMERA_TRIANGLE, gimg, GBASE),
         SET_TRIANGLE: read_hook(SET_TRIANGLE, gimg, GBASE)}
def bits(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def float_of(b):
    return struct.unpack('<f', struct.pack('<I', b & 0xFFFFFFFF))[0]


class Machine:
    """the game DLL and the built program in one emulator. rebuilt: the hooks of HOOKS are entered (jumps at the originals)"""

    def __init__(self, rebuilt):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        page = lambda n: (n + 0xFFF) & ~0xFFF
        u.mem_map(0, 0x1000)
        for base, img in ((GBASE, gimg), (DBASE, dimg)):
            u.mem_map(base, page(len(img)))
            u.mem_write(base, img)
        for base, size in ((HEAP, 0x400000), (STACK, 0x100000), (STUB, 0x4000), (SCRATCH, 0x100000)):
            u.mem_map(base, size)
        self.scratch_at = SCRATCH + 0x100
        u.mem_write(PRELUDE, b'\xD9\x2D' + struct.pack('<I', CW_ADDR) + b'\xC3')    # fldcw [CW_ADDR]; ret
        if rebuilt:
            for orig, target in HOOKS.items():
                u.mem_write(orig, b'\xE9' + struct.pack('<i', target - orig - 5))

    # ---- memory and stack helpers ----
    def r32(self, a):
        return struct.unpack('<I', self.u.mem_read(a, 4))[0]

    def w32(self, a, v):
        self.u.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def scratch(self, n):
        p = self.scratch_at
        self.scratch_at += (n + 15) & ~15
        assert self.scratch_at < SCRATCH + 0x100000
        return p

    # ---- calls: stdcall and thiscall (the callee pops its arguments), balanced stack and saved registers checked ----
    def call(self, addr, args=(), ecx=None):
        u = self.u
        top = STACK + 0xF0000
        esp = top - 4 - 4 * len(args)
        u.mem_write(esp, struct.pack('<%dI' % (1 + len(args)), RET, *[a & 0xFFFFFFFF for a in args]))
        saved = {EBX: 0x0B0B0B0B, ESI: 0x05050505, EDI: 0x0D0D0D0D, EBP: 0x0E0E0E0E}
        for r, v in saved.items():
            u.reg_write(r, v)
        if ecx is not None:
            u.reg_write(X.UC_X86_REG_ECX, ecx & 0xFFFFFFFF)
        u.reg_write(X.UC_X86_REG_ESP, esp)
        try:
            u.emu_start(addr, RET, count=20_000_000)
        except UcError as e:
            raise AssertionError('%08X: %s at eip %08X' % (addr, e, u.reg_read(X.UC_X86_REG_EIP)))
        assert u.reg_read(X.UC_X86_REG_EIP) == RET, '%08X did not return' % addr
        assert u.reg_read(X.UC_X86_REG_ESP) == top, '%08X left the stack unbalanced' % addr
        for r, v in saved.items():
            assert u.reg_read(r) == v, '%08X clobbered a callee-saved register' % addr
        return u.reg_read(X.UC_X86_REG_EAX)

    def set_cw(self, cw):
        self.u.mem_write(CW_ADDR, struct.pack('<H', cw))
        self.call(PRELUDE)


# ---- GetRenderHeight ----
K_165 = struct.unpack_from('<f', gimg, 0x18C333F0 - GBASE)[0]     # the DLL's constants, read from the image
K_1_32 = struct.unpack_from('<f', gimg, 0x18C3345C - GBASE)[0]
assert (K_165, K_1_32) == (struct.unpack('<f', struct.pack('<f', 1.65))[0], 0.03125), 'unexpected constants'


def exact_product(value, width):
    """value * width * 1.65f * 0.03125f in exact arithmetic (every factor is an exact binary number)"""
    return Fraction(value) * Fraction(width) * Fraction(K_165) * Fraction(K_1_32)


def render_height_pairs(seed):
    """(width bits, value) pairs: random widths with random and edge values, then exact ties"""
    rng = random.Random(seed)
    widths = [24.0, 0.0, -0.0, 0.5, -24.0, 1e-3, 1e6, float('inf'), float('-inf'), float('nan'), 1.4e-45]
    widths += [rng.uniform(0, 100) for _ in range(12)] + [rng.uniform(-1000, 1000) for _ in range(4)]
    widths += [10 ** rng.uniform(-3, 9) for _ in range(8)]
    pairs = []
    edge = [0, 1, -1, 2, 16, 255, 256, 65535, 65536, -65536, 0x7FFFFFFF, -0x80000000, 1000, -1000]
    for w in widths:
        values = edge + [rng.randrange(-70000, 70000) for _ in range(24)] + [rng.randrange(-2 ** 31, 2 ** 31) for _ in range(4)]
        pairs += [(bits(w), v) for v in values]
    for a in range(0, 20):                                   # exact ties: value = 2^a * odd, width = j * 2^(27 - a), j odd
        for _ in range(6):
            v = (2 ** a) * rng.randrange(1, 2000, 2)
            if abs(v) >= 2 ** 31:
                continue
            j = rng.randrange(1, 256, 2)
            pairs.append((bits(float(j) * 2.0 ** (27 - a)), v))
    rng.shuffle(pairs)
    return pairs


def render_height_run(m, seed, cw):
    m.set_cw(cw)
    out = []
    for width_bits, value in render_height_pairs(seed):
        m.w32(CAMERA_WIDTH, width_bits)
        out.append((width_bits, value, m.call(GET_RENDER_HEIGHT, (0x12345678, value))))
    return out


def count_exact_ties(seed):
    """how many pairs of render_height_pairs(seed) have an exact .5 product (a tie for fistp)"""
    n = 0
    for width_bits, value in render_height_pairs(seed):
        w = float_of(width_bits)
        if w == w and abs(w) != float('inf') and exact_product(value, w).denominator == 2:
            n += 1
    return n


# ---- harness ----
# ---- SetCameraTriangleSize, SetTriangleSize and InitShadeTables: the whole writable data is compared after each call ----
def gfx_data(m):
    return bytes(m.u.mem_read(GFX_DATA[0], GFX_DATA[1] - GFX_DATA[0]))


def camera_run(m, seed, cw, target=SET_CAMERA_TRIANGLE):
    rng = random.Random(seed)
    m.set_cw(cw)
    this = m.scratch(0x40)
    m.w32(this + 4, 0xFFFFFFFF)                         # the constructor's -1 (the size of SetCameraTriangleSize)
    m.w32(this, 0xFFFFFFFF)                             # ... and of SetTriangleSize (this+0)
    m.w32(0x18C386E8, rng.choice((0, 1)))               # MapViewGeometry::CameraMode
    log = [('start', gfx_data(m), bytes(m.u.mem_read(this, 0x40)))]
    size = 0x40000
    for step in range(12):
        size = rng.choice((size, 0x20000, 0x20001, 0x1FFFF, 0xBE0000, 0xBE0001, 0, -1, 0x7FFFFFFF,
                           24 * rng.randrange(0x1000, 0x80000), rng.randrange(0x20000, 0xBE0001),
                           rng.randrange(0x20000, 0xBE0001) | 1, 0x80000000))
        if rng.random() < 0.3:
            m.w32(0x18C386E8, rng.choice((0, 1, -1, 2)))  # a camera mode set by the game, not by these calls
        m.call(target, (this, size))
        log.append((step, size, gfx_data(m), bytes(m.u.mem_read(this, 0x40))))
    return log


def first_difference(a, b, path='result'):
    if type(a) == type(b) and isinstance(a, (tuple, list)) and len(a) == len(b):
        for i, (x, y) in enumerate(zip(a, b)):
            if x != y:
                return first_difference(x, y, '%s[%d]' % (path, i))
    show = lambda v: hex(v) if isinstance(v, int) else repr(v)[:400]
    return '  at %s\n  original: %s\n  rebuilt:  %s' % (path, show(a), show(b))


def compare(name, run):
    if not parallel.mine():
        return True
    try:
        want = run(Machine(False))
    except AssertionError as e:
        sys.exit('%s: the harness fails on the ORIGINAL code: %s' % (name, e))
    try:
        got = run(Machine(True))
    except AssertionError as e:
        print('FAIL  %s: %s' % (name, e))
        return False
    if want != got:
        print('FAIL  %s\n%s' % (name, first_difference(want, got)))
        return False
    print('ok    %s (%d entries)' % (name, len(want)))
    return True


def report(counts, ok):
    print('hooks used: %s' % ', '.join('%08X -> %08X' % (a, b) for a, b in sorted(HOOKS.items())))
    if not os.environ.get('DIFF_SHARD'):
        print('exact .5 ties among the GetRenderHeight pairs of seeds 0-2: %d' % sum(count_exact_ties(s) for s in range(3)))


def main():
    ok = True
    for cw in CW_VALUES:
        for seed in range(3):
            ok &= compare('GetRenderHeight, cw %04X, seed %d' % (cw, seed),
                          lambda m, s=seed, c=cw: render_height_run(m, s, c))
    for cw in CW_VALUES:
        for seed in range(3):
            ok &= compare('SetCameraTriangleSize, cw %04X, seed %d' % (cw, seed),
                          lambda m, s=seed, c=cw: camera_run(m, s, c))
            ok &= compare('SetTriangleSize, cw %04X, seed %d' % (cw, seed),
                          lambda m, s=seed, c=cw: camera_run(m, s, c, target=SET_TRIANGLE))
    return collections.Counter(), bool(ok)


parallel.run(main, report)
