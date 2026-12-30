# usage: python -I tools\test\emu\draw_diff.py [S4_Main.exe] [build\S4Rebuild-checks.exe] [-j workers]
# Differential test of the StepAndDraw methods (virtual slot 5 of the map objects and of the building roles) and of the
# settler's draw record (CSettler slot 5) in a CPU
# emulator (no game is started; needs pefile and unicorn). Each runs on fake objects, once as the original and once with
# its kHooks entry patched in. The callees below are recorders; the two runs are compared by the list of
# calls and by the bytes of the role, the building, the draw record and the globals afterwards.
# The game tests only see a slot 5 through the screen, and only for the buildings and states in view.
import collections
import os
import random
import struct
import sys

from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn import x86_const as X

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import parallel                             # takes -j out of sys.argv
import dump_diff as d
from rebuilt_entries import rebuilt_entries

HEAP, STACK, STUB = d.HEAP, d.STACK, d.STUB
RET = d.RET
TRIALS = 200
OBJECT_TABLE = d.OBJECT_TABLE
GFX_POINTER = 0xA32A1C          # the pointer to the graphics manager
PLAYER_COLOURS = 0x7D19C4       # one record of 48 bytes per player
JOBS_GLOBAL = 0x72C290          # the castle's job block
ROLE_SIZE, OBJECT_SIZE, RECORD_SIZE = 0x300, 0x100, 0x300

# the callees: original address -> (name, argument dwords)
CALLEES = {
    0x586370: ('building image', 5),    # thiscall: out, race, job, flags, jobs
    0x586770: ('level image', 4),       # thiscall: out, level, 0, cycle
    0x5865A0: ('pile image', 4),
    0x429930: ('base images', 2),       # thiscall: out, player
    0x4544B0: ('target image', 1),      # thiscall: place
    0x5864E0: ('object image', 4),
    0x432CA0: ('military slot 5', 2),
}
SLOT4, GFX_SLOT1 = 'base step', 'gfx slot 1'


class Machine:
    def __init__(self, address, patched, callees=None):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        page = lambda n: (n + 0xFFF) & ~0xFFF
        u.mem_map(d.EBASE, page(len(d.eimg)))
        u.mem_write(d.EBASE, d.eimg)
        u.mem_map(d.DBASE, page(len(d.dimg)))
        u.mem_write(d.DBASE, d.dimg)
        for base, size in ((HEAP, 0x100000), (STACK, 0x100000), (STUB, 0x1000)):
            u.mem_map(base, size)
        self.next = HEAP + 0x100
        self.log = []
        self.results = {}               # name -> function(argument values) giving eax, for the callees that need one
        self.names = []
        self.places = {}
        for target, (name, args) in (CALLEES if callees is None else callees).items():
            # the castle's step calls the military one directly, so both run real there
            if target == address or (address == 0x42DA30 and target == 0x432CA0):
                continue
            stub = self.stub(name, args)
            for at in [target] + rebuilt_entries(d.HOOKS, d.dimg, d.DBASE, target):
                if at != d.HOOKS.get(address):
                    u.mem_write(at, b'\xE9' + struct.pack('<i', stub - at - 5))
        if patched:
            u.mem_write(address, b'\xE9' + struct.pack('<i', d.HOOKS[address] - address - 5))
        u.hook_add(UC_HOOK_CODE, self.on_stub, begin=STUB, end=STUB + 0x80)

    def stub(self, name, args):
        self.names.append((name, args))
        return STUB + len(self.names) - 1

    def w32(self, a, v):
        self.u.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def w16(self, a, v):
        self.u.mem_write(a, struct.pack('<H', v & 0xFFFF))

    def w8(self, a, v):
        self.u.mem_write(a, struct.pack('<B', v & 0xFF))

    def alloc(self, n, rng=None):
        a = self.next
        self.next += (n + 15) & ~15
        if rng is not None:
            self.u.mem_write(a, rng.randbytes(n))
        return a

    def read(self, a, n):
        return bytes(self.u.mem_read(a, n))

    def show(self, value):
        """a pointer into a fixture as (name, offset), so that the two runs compare"""
        if STACK <= value < STACK + 0x100000:
            return 'stack'
        for name, (base, size) in self.places.items():
            if base <= value < base + size:
                return (name, value - base)
        return value

    def on_stub(self, u, address, size, data):
        name, args = self.names[address - STUB]
        esp = u.reg_read(X.UC_X86_REG_ESP)
        ecx = u.reg_read(X.UC_X86_REG_ECX)
        words = struct.unpack('<8I', u.mem_read(esp, 32))
        ret = words[0]
        if args is None:                    # not reached with a known count: the original's own callee pops
            raise Fault('unexpected call of %s' % name)
        values = words[1:1 + args]
        result = 0x1111
        if name == 'level image':
            u.mem_write(values[0], struct.pack('<II', 0x1000 + values[1], 0x2000 + values[3]))
        elif name == 'building image':
            out = values[0]
            u.mem_write(out, struct.pack('<9I', *[0x3000 + i for i in range(9)]))
        elif name == 'object image':
            u.mem_write(values[0], struct.pack('<II', 0x4000 + values[1], 0x5000))
        elif name == 'gfx slot 1':
            u.mem_write(values[0], struct.pack('<8I', *[0x6000 + i for i in range(8)]))
        this = None if name in ('building image', 'level image', 'object image', 'gfx slot 1') else self.show(ecx)
        shown = [self.show(v) for v in values]
        if name == 'base images':
            shown[1] &= 0xFF
        self.log.append((name, this) + tuple(shown))
        if name in self.results:
            result = self.results[name](values)
        u.reg_write(X.UC_X86_REG_EAX, result)
        u.reg_write(X.UC_X86_REG_ESP, esp + 4 + 4 * args)
        u.reg_write(X.UC_X86_REG_EIP, ret)

    def call(self, address, this, *args):
        u = self.u
        esp = STACK + 0xF0000 - 4 - 4 * len(args)
        u.mem_write(esp, struct.pack('<%dI' % (1 + len(args)), RET, *args))
        u.reg_write(X.UC_X86_REG_ESP, esp)
        u.reg_write(X.UC_X86_REG_ECX, this)
        for reg in (X.UC_X86_REG_EAX, X.UC_X86_REG_EBX, X.UC_X86_REG_EDX, X.UC_X86_REG_ESI, X.UC_X86_REG_EDI, X.UC_X86_REG_EBP):
            u.reg_write(reg, 0)
        try:
            u.emu_start(address, RET, count=2_000_000)
        except UcError as e:
            raise Fault('%s at eip %08X' % (e, u.reg_read(X.UC_X86_REG_EIP)))
        if u.reg_read(X.UC_X86_REG_EIP) != RET:
            raise Fault('did not return')
        left = u.reg_read(X.UC_X86_REG_ESP) - esp - 4 - 4 * len(args)
        if left:
            raise Fault('left esp off by %d' % left)


Fault = d.Fault


def words(m, at, ids):
    """a msvc6 vector of words: begin at +at, end at +at+4"""
    data = m.alloc(2 * len(ids) + 2)
    for i, ident in enumerate(ids):
        m.w16(data + 2 * i, ident)
    m.w32(at, data)
    m.w32(at + 4, data + 2 * len(ids))


def build(m, address, rng):
    role = m.alloc(ROLE_SIZE, rng)
    building = m.alloc(OBJECT_SIZE, rng)
    record = m.alloc(RECORD_SIZE, rng)
    vtable = m.alloc(0x100)
    base = m.stub(SLOT4, 1)
    for slot in range(0x40):
        m.w32(vtable + 4 * slot, base if slot == 4 else 0xDEAD0000 + slot)
    m.w32(role, vtable)
    gfx, gfx_vtable = m.alloc(0x100, rng), m.alloc(0x40)
    m.w32(gfx, gfx_vtable)
    m.w32(gfx_vtable + 4, m.stub(GFX_SLOT1, 3))
    m.w32(GFX_POINTER, gfx)
    m.u.mem_write(PLAYER_COLOURS, rng.randbytes(48 * 16))
    m.u.mem_write(JOBS_GLOBAL, rng.randbytes(0x60))
    m.places = {'role': (role, ROLE_SIZE), 'building': (building, OBJECT_SIZE), 'record': (record, RECORD_SIZE)}

    # the object table: piles; ids 1 to 12, some of them without the pile flag (+0x49), trade piles have kind 0x10
    for ident in range(1, 13):
        pile = m.alloc(0x80, rng)
        m.w8(pile + 0x49, rng.choice((1, 1, 0, 2)))
        m.w8(pile + 0x0A, rng.choice((0x10, 0x10, 8)))
        m.w8(pile + 0x0C, rng.randrange(1, 40))
        m.places['pile%d' % ident] = (pile, 0x80)
        missing = address == 0x43CA70 and ident == 12   # only the trading building checks for a missing object
        m.w32(OBJECT_TABLE + 4 * ident, 0 if missing else pile)
    pick = lambda limit=4: [rng.randrange(1, 13 if address == 0x43CA70 else 12) for _ in range(rng.randrange(limit))]

    m.w8(building + 0x20, rng.randrange(16 * 4))
    m.w16(building + 0x0C, rng.choice((0x1B, 0x2E, 0x2F, 0x30, rng.randrange(80))))
    m.w8(role + 4, rng.choice((3, rng.randrange(8))))
    m.w16(role + 8, rng.randrange(1, 12))
    m.w8(role + 0x1D, rng.choice((0, 1, 1, 2)))
    m.w8(role + 0x164, rng.choice((0, rng.randrange(1, 200))))
    m.w16(role + 0x17C, rng.randrange(1, 12))
    m.w16(role + 0x17E, rng.randrange(1, 12))
    if address in (0x41E030, 0x436B90, 0x444500):
        words(m, role + 0x184, pick())
    if address == 0x436B90:
        words(m, role + 0x194, pick())
    if address == 0x443630:
        entry = m.alloc(0x200, rng)
        m.w8(entry + 0x1DC, rng.randrange(-3, 4))
        m.w32(role + 0x178, entry)
        words(m, role + 0x188, pick())
    if address == 0x435430:
        words(m, role + 0x18C, pick())
    if address == 0x43A400:
        words(m, role + 0x1B0, pick())
    if address == 0x43CA70:
        words(m, role + 0x264, pick(6))
    if address == 0x42E120:
        m.w32(role + 0x188, rng.choice((0, rng.randrange(1, 100))))
    if address == 0x42B2F0:
        for at in (0x19C, 0x1A0, 0x1A4, 0x1AC):
            m.w32(role + at, rng.randrange(-50, 400))
        m.w8(role + 0x191, rng.randrange(40))
    if address in (0x432CA0, 0x42DA30):
        m.w8(building + 0x20, rng.randrange(5) | rng.randrange(4) << 4)
        m.w16(building + 0x0C, rng.choice((0x2E, 0x2F, 0x30)))
        m.w8(role + 0x150, rng.randrange(2))
        ident = rng.randrange(1, 12)
        m.w16(role + 0x182, ident)
        m.w16(role + 0x184, rng.choice((ident, rng.randrange(1, 12))))
        m.w32(role + 0x18C, rng.randrange(-1, 6))
        m.w8(role + 0x190, rng.randrange(2))
        m.w8(role + 0x1D, rng.choice((0, 1)))
        entry = m.alloc(0x100, rng)
        m.w32(role + 0x178, entry)
        words(m, role + 0x1AC, [rng.choice((0, ident, rng.randrange(1, 12))) for _ in range(rng.randrange(8))])
    return role, building, record


def run(address, seed, patched):
    m = Machine(address, patched)
    rng = random.Random(seed)
    role, building, record = build(m, address, rng)
    m.call(address, role, building, record)
    state = {name: m.read(at, size) for name, (at, size) in m.places.items()}
    state['jobs global'] = m.read(JOBS_GLOBAL, 0x60)
    return m.log, state


ADDRESSES = (0x42FAA0, 0x4302A0, 0x430A20, 0x435430, 0x436B90, 0x4390B0, 0x43A400, 0x444500, 0x443630, 0x439970,
             0x43CA70, 0x41E030, 0x431A10, 0x42DA30, 0x42E120, 0x42B2F0, 0x42F540, 0x4378F0, 0x41E9E0, 0x430F30,
             0x432CA0)


# ---- the map objects: this is the object, no arguments; the returned value and the globals of the draw record count
OBJECT_CALLEES = {
    0x5864E0: ('object image', 4),
    0x5866B0: ('animal image', 4),
    0x586540: ('pile image', 4),
    0x586600: ('moving image', 7),
    0x586030: ('tree frames', 1),
    0x470E50: ('record pick', 0),
    0x46A020: ('advance motion', 0),
    0x4B72F0: ('statistic', 0),
}
OBJECTS = (0x40DD80, 0x410F40, 0x411790, 0x411E20, 0x412410, 0x4129A0, 0x412F20, 0x413710, 0x41A230, 0x41F8E0,
           0x460C30, 0x463B00, 0x466E00, 0x467600, 0x468E20, 0x46D290, 0x46E5E0)
DRAW_GLOBALS = (0x732C98, 0x2E0)   # the draw record
PICK_FLAGS = (0x794C02, 0x794BCC)
VSLOTS = {0x14: ('role draw', 2), 0x28: ('slot 10', 0), 0x78: ('slot 30', 0), 0xB8: ('slot 46', 0)}


def build_object(m, address, rng):
    obj = m.alloc(0x100, rng)
    vtable = m.alloc(0x100)
    for offset in range(0, 0x100, 4):
        m.w32(vtable + offset, 0xDEAD0000 + offset)
    for offset, (name, args) in VSLOTS.items():
        m.w32(vtable + offset, m.stub(name, args))
    m.w32(obj, vtable)
    m.places = {'object': (obj, 0x100)}
    m.u.mem_write(DRAW_GLOBALS[0], rng.randbytes(DRAW_GLOBALS[1]))
    for flag in PICK_FLAGS:
        m.w8(flag, rng.choice((0, 0, 1)))
    m.u.mem_write(PLAYER_COLOURS, rng.randbytes(48 * 16))
    m.w32(GFX_POINTER, m.alloc(0x100, rng))
    m.w32(0xA32A04, m.alloc(0x40, rng))      # the game clock: the tick count at +0x20
    # the flags with each of the bits the draws test
    m.w32(obj + 0x14, rng.getrandbits(32) & rng.getrandbits(32))
    # the race nibble without the Viking's own level table (it reads the statistics)
    m.w8(obj + 0x20, rng.choice((0, 2, 3, 4)) | rng.randrange(4) << 4)
    for at, limit in ((0x24, 12), (0x44, 6), (0x45, 12), (0x48, 2), (0x49, 12), (0x4A, 12)):
        m.w8(obj + at, rng.randrange(0 if at != 0x4A else 1, limit))
    if address in (0x460C30, 0x463B00, 0x466E00, 0x467600, 0x468E20, 0x46D290, 0x46E5E0):
        data = m.alloc(0x80, rng)
        for at in (0x30, 0x54):
            m.w32(data + at, rng.randrange(1, 50))
        m.w32(obj + 0x60, rng.choice((data, data, data, 0)) if address == 0x463B00 else data)
        for at in (0x2A, 0x2B, 0x36, 0x3E, 0x58, 0x5A, 0x5C):
            m.w8(obj + at, rng.choice((0, 0, rng.randrange(4))))
        m.w8(obj + 0x65, rng.choice((0, 1 + rng.randrange(255))))   # turnDistance: 0 takes the draw's own image

        if rng.choice((False, True)):              # the job word equal to the type's +0x18 (the ship's second path)
            job = rng.randrange(0x10000)
            m.w32(data + 0x18, job)
            m.u.mem_write(obj + 0x26, struct.pack('<H', job))
    role = m.alloc(0x40, rng)
    m.w32(role, vtable)
    if address == 0x41F8E0:
        m.w32(obj + 0x58, role)
        m.places['role'] = (role, 0x40)
    return obj


def run_object(address, seed, patched):
    m = Machine(address, patched, OBJECT_CALLEES)
    rng = random.Random(seed)
    obj = build_object(m, address, rng)
    m.call(address, obj)
    state = {name: m.read(at, size) for name, (at, size) in m.places.items()}
    state['draw record'] = m.read(*DRAW_GLOBALS)
    state['returned'] = struct.pack('<I', m.u.reg_read(X.UC_X86_REG_EAX))
    return m.log, state


# ---- the settler's draw record (CSettler slot 5): this is the settler, no arguments
SETTLER = 0x4540A0
SETTLER_CALLEES = {
    0x470E50: ('record pick', 0),
    0x585FA0: ('gfx frames', 3),       # thiscall on the graphics manager: race, job, 2
    0x585EB0: ('settler image', 5),    # thiscall on the graphics manager: out, race, job, frame, heading
}
CLOCK_POINTER = 0xA32A04
LOCAL_PLAYER = 0x7D2080
TEAMS, MASKS = 0x8076DC, 0x807700
MAP_WIDTH, TILE_IDS, TILE_RECORDS = 0x6829A8, 0x9A4124, 0x9040F8
ID_FLAG, ID_MATCH = 0x629BC4, 0x629BC8
CAP_TABLE = 0x72E14A
FTOL = 0x5B043E                 # the original's _ftol thunk into MSVCRT, which the emulator does not load
# _ftol: st(0) truncated to a 64-bit integer in edx:eax
FTOL_CODE = bytes.fromhex('558BEC83C4F4D97DFE668B45FE80CC0C668945FCD96DFCDF7DF4D96DFE8B45F48B55F8C9C3')


def build_settler(m, rng):
    at = STUB + 0x800
    m.u.mem_write(at, FTOL_CODE)
    m.u.mem_write(FTOL, b'\xE9' + struct.pack('<i', at - FTOL - 5))
    obj = m.alloc(0x100, rng)
    role = m.alloc(0x40, rng)
    vtable, role_vtable = m.alloc(0x100), m.alloc(0x100)
    for offset in range(0, 0x100, 4):
        m.w32(vtable + offset, 0xDEAD0000 + offset)
        m.w32(role_vtable + offset, 0xBEEF0000 + offset)
    m.w32(role_vtable + 0x48, m.stub('role slot 18', 0))
    m.w32(role_vtable + 0x6C, m.stub('role slot 27', 1))
    m.w32(obj, vtable)
    m.w32(role, role_vtable)
    m.w32(obj + 0x64, role)
    m.places = {'object': (obj, 0x100), 'role': (role, 0x40)}
    m.u.mem_write(DRAW_GLOBALS[0], rng.randbytes(DRAW_GLOBALS[1]))
    for flag in PICK_FLAGS:
        m.w8(flag, rng.choice((0, 0, 1)))

    flags = rng.getrandbits(32) & ~0x04080100 | 0x100       # past the gate, unless chosen otherwise below
    for bit in (0x10000000, 0x08000000):
        flags = flags | bit if rng.random() < 0.4 else flags & ~bit
    if rng.random() < 0.05:
        flags ^= rng.choice((0x04000000, 0x80000, 0x100))
    m.w32(obj + 0x14, flags)
    race, owner = rng.randrange(5), rng.randrange(4)
    m.w8(obj + 0x20, race | owner << 4)
    kind = rng.choice((0x1D + rng.randrange(0x23), rng.randrange(0x46)))
    m.w16(obj + 0x0C, kind)
    m.w16(obj + 0x26, rng.choice((0x12F, 0x130, rng.randrange(0x200))))
    ident = rng.randrange(1, 100)
    m.w16(obj + 8, ident)
    m.w32(ID_MATCH, rng.choice((ident, ident + 1)))
    m.w32(ID_FLAG, rng.choice((-1, 0, 1)))

    tick = rng.randrange(1, 100000)
    clock = m.alloc(0x40, rng)
    m.w32(clock + 0x20, tick)
    m.w32(CLOCK_POINTER, clock)
    m.w32(obj + 0x2C, tick)                                  # no ticks since the last step: WalkStep does nothing else

    x, y, width = rng.randrange(8), rng.randrange(8), 16
    m.w32(obj + 0x18, x | y << 16)
    m.w32(MAP_WIDTH, width)
    tiles = m.alloc(2 * width * 8, rng)
    m.w32(TILE_IDS, tiles)
    tile = rng.randrange(1, 8)
    m.w16(tiles + 2 * (y * width + x), tile)
    m.w32(TILE_RECORDS + 20 * tile, rng.getrandbits(32) & ~0xF | rng.choice((0, 0, rng.randrange(1, 4))))

    m.w32(LOCAL_PLAYER, rng.randrange(4))
    for player in range(16):
        m.w32(TEAMS + 4 * player, rng.randrange(2))
        m.w32(MASKS + 4 * player, rng.choice((1, 2, 3)))
    m.u.mem_write(PLAYER_COLOURS - 16, rng.randbytes(48 * 16 + 16))
    m.u.mem_write(CAP_TABLE + 44 * (kind + 70 * race), struct.pack('<B', rng.choice((0, 1 + rng.randrange(255)))))
    for at in (0x24, 0x28):
        m.u.mem_write(role + at, struct.pack('<f', rng.uniform(-5000, 5000)))
    m.w32(GFX_POINTER, m.alloc(0x100, rng))

    jobs = [rng.choice((7, 0x17, 3)), rng.choice((7, 0x17, 3))]
    m.results['role slot 18'] = lambda values: jobs.pop(0)
    m.results['role slot 27'] = lambda values: tick & 0xFF
    m.results['gfx frames'] = lambda values: (values[1] * 7 + values[0] + ident) % 13 + 1
    return obj


def run_settler(address, seed, patched):
    m = Machine(address, patched, SETTLER_CALLEES)
    rng = random.Random(seed)
    obj = build_settler(m, rng)
    m.call(address, obj)
    state = {name: m.read(at, size) for name, (at, size) in m.places.items()}
    state['draw record'] = m.read(*DRAW_GLOBALS)
    state['returned'] = struct.pack('<I', m.u.reg_read(X.UC_X86_REG_EAX))
    return m.log, state


def report(counts, ok):
    print('%d identical, %d different, %d not hooked' % (counts['same'], counts['different'], counts['missing']))


def main():
    same = different = missing = 0
    for address in ADDRESSES + OBJECTS + (SETTLER,):
        if not parallel.mine():
            continue
        if address not in d.HOOKS:
            print('%06X not hooked' % address)
            missing += 1
            continue
        bad = None
        calls = 0
        once = run_settler if address == SETTLER else run if address in ADDRESSES else run_object
        for trial in range(10 * TRIALS if address == SETTLER else TRIALS):
            seed = address * 1000 + trial
            try:
                log, state = once(address, seed, False)
            except Fault as e:
                bad = 'trial %d, fixture: the original faults: %s' % (trial, e)
                break
            try:
                rebuilt_log, rebuilt_state = once(address, seed, True)
            except Fault as e:
                bad = 'trial %d, the rebuilt faults: %s' % (trial, e)
                break
            calls += len(log)
            if log != rebuilt_log:
                i = next((i for i, (a, b) in enumerate(zip(log, rebuilt_log)) if a != b), min(len(log), len(rebuilt_log)))
                bad = 'trial %d, call %d: %r / %r' % (trial, i, log[i:i + 1], rebuilt_log[i:i + 1])
                break
            for name in state:
                if state[name] != rebuilt_state[name]:
                    at = next(i for i, (a, b) in enumerate(zip(state[name], rebuilt_state[name])) if a != b)
                    bad = 'trial %d, %s differs at +0x%X' % (trial, name, at)
                    break
            if bad:
                break
        if bad:
            print('%06X DIFFERENT %s' % (address, bad))
            different += 1
        else:
            assert calls or once is run_object, '%06X made no calls' % address
            same += 1
    return collections.Counter(same=same, different=different, missing=missing), not (different or missing)


if __name__ == '__main__':
    parallel.run(main, report)
