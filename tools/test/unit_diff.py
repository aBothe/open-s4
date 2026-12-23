# usage: python -I tools\test\unit_diff.py [S4_Main.exe] [build\S4Rebuild.dll] [-j workers]
# The cases are shared out among -j processes (default 4) at idle priority; -j 1 runs them all in this process.
# Differential unit test of small rebuilt functions, run in a CPU emulator (no game is started; needs pefile and unicorn).
# Each scenario runs twice: on the untouched exe, and with the DLL's kHooks entries patched in as the launcher does.
# Compared per call: the return value (eax), the stack pointer after the call, the callee-saved registers, and the memory
# the scenario reads back. Exit code 0: every scenario identical in both runs.
#
# Scenarios:
#   util::BlockPool::Init 0x588820 and its wrapper 0x4036E0 (0x18 bytes at this)
#   game::objects::ObjectPairOwnerCheck 0x43CB10 (fake objects in the table at 0x738A4C, a fake global object at 0x66063C)
#   the six forwarders 0x4268D0..0x426970 (their targets are replaced by the same recording stubs in both runs)
#   the cursor owner search 0x458000 (ring scan over the grid and the object table)
#   the entry object chain sum 0x49A960 (linked chain of objects, vtable slot 0x28)
#   the site search of CBuildingLists 0x427610 (random sites, records and grids; its callees are stubs in both runs)
import collections, json, random, struct, subprocess, sys, os
import pefile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rebuilt_entries import rebuilt_entries
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(here))
JOBS = 4
if '-j' in sys.argv:
    i = sys.argv.index('-j')
    JOBS = int(sys.argv[i + 1])
    del sys.argv[i:i + 2]
SHARD = os.environ.get('UNIT_DIFF_SHARD')       # "k/n" in a worker process
SHARD_K, SHARD_N = (int(v) for v in SHARD.split('/')) if SHARD else (0, 1)
LOW_PRIORITY = getattr(subprocess, 'IDLE_PRIORITY_CLASS', 0)  # Windows "Low": the machine stays usable
STATS = collections.Counter()
case_number = 0


def mine():
    """True when the next case is this process's: the cases are dealt out in turn, so every worker builds the same
    random parameters and runs its share."""
    global case_number
    case_number += 1
    return case_number % SHARD_N == SHARD_K


EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, '..', '..', 'S4_Main.exe')
DLL = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, 'build', 'S4Rebuild.dll')

exe, dll = pefile.PE(EXE), pefile.PE(DLL)
eimg, dimg = bytes(exe.get_memory_mapped_image()), bytes(dll.get_memory_mapped_image())
EBASE, DBASE = exe.OPTIONAL_HEADER.ImageBase, dll.OPTIONAL_HEADER.ImageBase

FORWARDERS = [0x4268D0, 0x4268F0, 0x426910, 0x426930, 0x426950, 0x426970]
TARGETS = [0x41E0B0, 0x436E20, 0x436FF0, 0x43D720, 0x43D5E0, 0x43A630]
WANTED = {0x588820, 0x4036E0, 0x43CB10, 0x458000, 0x49A960, 0x457800, 0x457620, 0x49BEB0, 0x427610, 0x518730, 0x4AF230, 0x4B0240, 0x4B0760, 0x4AE1D0, 0x4AAA70, 0x4AE1C0, 0x4AE250, 0x4AD050, 0x4AF2E0, 0x4ACB10, 0x4AFE70, 0x4262C0, 0x4B02F0, 0x4AF300, 0x4AF5F0, 0x4AF340, 0x4AF330, 0x4AF420, 0x4AC030, 0x4AC0E0, 0x4AB670, 0x4AB730, 0x4ABDA0, 0x4AC1A0, 0x4AAC70, 0x4ABCA0, 0x4AB2F0, 0x4AB460, 0x4AB4A0, 0x4AB4E0, 0x4AB520, 0x4AB5A0, 0x4AB5E0, 0x4ACCB0, 0x4A1760, 0x4A18C0, 0x475090} | set(FORWARDERS)


def read_hooks():
    """original address -> rebuilt address for the wanted hooks (kHooks, located as tools/checkrets.py does)"""
    pos = dimg.find(struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]))
    assert pos >= 0, 'hook table not found'
    out = {}
    ALL_HOOKS.clear()
    while True:
        orig, = struct.unpack_from('<I', dimg, pos)
        rebuilt, = struct.unpack_from('<I', dimg, pos + 12)
        if not 0x401000 <= orig < 0x5C0000 or not DBASE < rebuilt < DBASE + len(dimg):
            return out
        ALL_HOOKS[orig] = rebuilt
        if orig in WANTED:
            out[orig] = rebuilt
        pos += 24


ALL_HOOKS = {}                  # every kHooks entry, filled by read_hooks
HOOKS = read_hooks()


assert set(HOOKS) == WANTED, 'missing hooks: %s' % [hex(a) for a in sorted(WANTED - set(HOOKS))]

HEAP, STACK, STUB, SCRATCH = 0x20000000, 0x30000000, 0x40000000, 0x50000000
RET = STUB + 0xF00
TABLE = 0x738A4C
GLOBAL_OBJ = 0x66063C
GRID_PTR, STRIDE, OWNER_TABLE = 0x681DFC, 0x6829A8, 0x9040FC


class Machine:
    def __init__(self, rebuilt):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        page = lambda n: (n + 0xFFF) & ~0xFFF
        u.mem_map(0, 0x1000)
        u.mem_map(EBASE, page(len(eimg)))
        u.mem_write(EBASE, eimg)
        u.mem_map(DBASE, page(len(dimg)))
        u.mem_write(DBASE, dimg)
        for base, size in ((HEAP, 0x100000), (STACK, 0x100000), (STUB, 0x1000), (SCRATCH, 0x20000)):
            u.mem_map(base, size)
        self.scratch = SCRATCH
        self.stub_code = STUB + 0x100
        # the forwarders' targets are replaced in both runs by a recorder: it stores ecx and its two stack arguments in a
        # record, returns 0x1235 and pops 8 bytes (ret 8)
        self.records = {}
        for target in TARGETS:
            rec = self.scratch
            self.scratch += 16
            self.records[target] = rec
            code = (b'\x89\x0D' + struct.pack('<I', rec)            # mov [rec], ecx
                    + b'\x8B\x44\x24\x04'                             # mov eax, [esp+4]
                    + b'\xA3' + struct.pack('<I', rec + 4)            # mov [rec+4], eax
                    + b'\x8B\x44\x24\x08'                             # mov eax, [esp+8]
                    + b'\xA3' + struct.pack('<I', rec + 8)            # mov [rec+8], eax
                    + b'\xB8\x35\x12\x00\x00'                         # mov eax, 0x1235
                    + b'\xC2\x08\x00')                                # ret 8
            u.mem_write(target, code)
        if rebuilt:
            for orig, target in HOOKS.items():
                u.mem_write(orig, b'\xE9' + struct.pack('<i', target - orig - 5))

    def r32(self, a):
        return struct.unpack('<I', self.u.mem_read(a, 4))[0]

    def w32(self, a, v):
        self.u.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def alloc(self, n):
        a = self.scratch
        self.scratch += (n + 15) & ~15
        assert self.scratch < SCRATCH + 0x20000
        return a

    def call(self, addr, this, args, pops):
        """call addr with this in ecx and the arguments on the stack; pops = bytes the callee removes with ret N (0 for cdecl)"""
        u = self.u
        top = STACK + 0xF0000
        esp = top - 4 * len(args) - 4
        u.mem_write(esp, struct.pack('<%dI' % (len(args) + 1), RET, *args))
        saved = {X.UC_X86_REG_EBX: 0x0B0B0B0B, X.UC_X86_REG_ESI: 0x05050505,
                 X.UC_X86_REG_EDI: 0x0D0D0D0D, X.UC_X86_REG_EBP: 0x0E0E0E0E}
        for r, v in saved.items():
            u.reg_write(r, v)
        u.reg_write(X.UC_X86_REG_ESP, esp)
        u.reg_write(X.UC_X86_REG_ECX, this)
        try:
            u.emu_start(addr, RET, count=5_000_000)
        except UcError as e:
            raise AssertionError('%X: %s at eip %08X' % (addr, e, u.reg_read(X.UC_X86_REG_EIP)))
        assert u.reg_read(X.UC_X86_REG_EIP) == RET, '%X did not return' % addr
        final_esp = u.reg_read(X.UC_X86_REG_ESP)
        assert final_esp == esp + 4 + pops, '%X left esp at %X, expected %X' % (addr, final_esp, esp + 4 + pops)
        for r, v in saved.items():
            assert u.reg_read(r) == v, '%X clobbered a callee-saved register' % addr
        return u.reg_read(X.UC_X86_REG_EAX)


def scenario_blockpool(m, addr, size, per, debug):
    this = m.alloc(0x18)
    m.u.mem_write(this, b'\xCC' * 0x18)
    eax = m.call(addr, this, (size, per, debug) if addr == 0x588820 else (per, debug), 12 if addr == 0x588820 else 8)
    return eax == this, bytes(m.u.mem_read(this, 0x18))


def scenario_pair(m, first_id, second_id, objects, slot_ret, grid_vals, owners):
    """objects: two (kind, flags, type, pos, pos2) tuples for first_id and second_id"""
    for oid, (kind, flag, typ, pos, pos2) in ((first_id, objects[0]), (second_id, objects[1])):
        blob = bytearray(0x60)
        blob[0xA] = kind
        struct.pack_into('<I', blob, 0x14, flag)
        struct.pack_into('<I', blob, 0x18, pos)
        struct.pack_into('<H', blob, 0xC, typ)
        struct.pack_into('<I', blob, 0x4C, pos2)
        o = m.alloc(0x60)
        m.u.mem_write(o, bytes(blob))
        m.w32(TABLE + 4 * oid, o)
    # the global object: its vtable slot 0x20 returns slot_ret for any position
    code = bytes([0xB8]) + struct.pack('<I', slot_ret) + bytes([0xC2, 0x08, 0x00])
    slot = STUB + 0x800
    m.u.mem_write(slot, code)
    vtbl = m.alloc(0x40)
    m.w32(vtbl + 0x20, slot)
    gobj = m.alloc(0x10)
    m.w32(gobj, vtbl)
    m.w32(GLOBAL_OBJ, gobj)
    # the grid (u16 cells), the stride and the owner table (20-byte entries; the owner is the low word)
    stride = 8
    m.w32(STRIDE, stride)
    grid = m.alloc(0x1000)
    m.w32(GRID_PTR, grid)
    for i in range(0x100):
        m.u.mem_write(grid + 2 * i, struct.pack('<H', grid_vals[i % len(grid_vals)]))
    for i, ow in enumerate(owners):
        m.w32(OWNER_TABLE + 20 * i, ow)
    rec = m.alloc(16)
    m.u.mem_write(rec, b'\x00' * 16)
    m.u.mem_write(rec + 6, struct.pack('<H', second_id))
    eax = m.call(0x43CB10, rec, (first_id,), 4)
    return eax & 0xFF


def scenario_forward(m, index, a, b, ident):
    obj = m.alloc(0x80)
    sub = m.alloc(0x80)
    m.w32(obj + 0x58, sub)
    m.w32(TABLE + 4 * ident, obj)
    eax = m.call(FORWARDERS[index], 0xDEAD0000, (a, b, ident), 0)
    target = TARGETS[index]
    rec = m.records[target]
    recorded = bytes(m.u.mem_read(rec, 12))
    return eax, recorded, sub


def compare(name, pair):
    ok = pair[0] == pair[1]
    if not ok:
        print('%-44s DIFFERENT\n    exe:   %r\n    dll:   %r' % (name, pair[0], pair[1]))
    return ok


def scenario_cursor(m, fields, width, grid_vals, recs, owner_bytes, player):
    """0x458000: the CStateGame object at 0xA32A04 (fields +0x34, +0x38, +0x3C), the map width, the grid, the record table,
    the object table and the local player at 0x7D2080"""
    obj = m.alloc(0x40)
    for off, v in zip((0x34, 0x38, 0x3C), fields):
        m.w32(obj + off, v)
    m.w32(0xA32A04, obj)
    m.w32(STRIDE, width)
    grid = m.alloc(2 * width * width + 16)
    for i in range(width * width):
        m.u.mem_write(grid + 2 * i, struct.pack('<H', grid_vals[i % len(grid_vals)]))
    m.w32(GRID_PTR, grid)
    for rec in range(64):
        m.w32(0x9040FC + 20 * rec, recs[rec] << 16)
    for index in range(1, 6):
        owner = m.alloc(0x20)
        m.u.mem_write(owner + 0x12, bytes([owner_bytes[index]]))
        m.w32(0x7798A4 + 4 * index, owner)
    m.w32(0x7D2080, player)
    return m.call(0x458000, 0, (), 0)


def scenario_chain(m, self_ids, objects, index):
    """0x49A960: self_ids are the 16-bit ids at +0x130; objects maps id -> (value of vtable slot 0x28, next id at +0x2A)"""
    self_obj = m.alloc(0x200)
    for i, v in enumerate(self_ids):
        m.u.mem_write(self_obj + 0x130 + 2 * i, struct.pack('<H', v))
    for oid, (value, nxt) in objects.items():
        code = m.alloc(8)
        m.u.mem_write(code, b'\xB8' + struct.pack('<I', value) + b'\xC3')   # mov eax, value; ret
        vtbl = m.alloc(0x40)
        m.w32(vtbl + 0x28, code)
        obj = m.alloc(0x40)
        m.w32(obj, vtbl)
        m.u.mem_write(obj + 0x2A, struct.pack('<H', nxt))
        m.w32(TABLE + 4 * oid, obj)
    return m.call(0x49A960, self_obj, (index,), 4)


def scenario_command(m, fields, width, grid_vals, recs, player, owner_seed, chain_objects, flag, engine_mode, record_seed,
                     target=0x457800, size=0x38, c_value=None):
    """0x457800: the cursor (as scenario_cursor), owner objects with words and chain ids, the record, the event import at
    0x5C10A4 (a recording stub), the vtable value at 0x5C10A8 and the event engine at 0xA32A10"""
    rnd = random.Random(owner_seed)
    obj = m.alloc(0x40)
    for off, v in zip((0x34, 0x38, 0x3C), fields):
        m.w32(obj + off, v)
    m.w32(0xA32A04, obj)
    m.w32(STRIDE, width)
    grid = m.alloc(2 * width * width + 16)
    for i in range(width * width):
        m.u.mem_write(grid + 2 * i, struct.pack('<H', grid_vals[i % len(grid_vals)]))
    m.w32(GRID_PTR, grid)
    for rec in range(64):
        m.w32(0x9040FC + 20 * rec, recs[rec] << 16)
    # owner objects: 0x200 bytes, the owner byte at +0x12, words at +0x20..+0x12F random, chain ids at +0x130 (ids 0..8)
    for index in range(1, 6):
        owner = m.alloc(0x800)
        blob = bytearray(rnd.randrange(0, 256) for _ in range(0x800))
        blob[0x12] = rnd.randrange(0, 4)
        for k in range(0x100):
            blob[0x130 + 2 * k] = rnd.randrange(0, 9)
            blob[0x131 + 2 * k] = 0
        m.u.mem_write(owner, bytes(blob))
        m.w32(0x7798A4 + 4 * index, owner)
    m.w32(0x7D2080, player)
    # the chain objects of the table 0x738A4C: slot 0x28 returns a value, the next id at +0x2A
    for oid, (value, nxt) in chain_objects.items():
        code = m.alloc(8)
        m.u.mem_write(code, b'\xB8' + struct.pack('<I', value) + b'\xC3')
        vtbl = m.alloc(0x40)
        m.w32(vtbl + 0x28, code)
        o = m.alloc(0x40)
        m.w32(o, vtbl)
        m.u.mem_write(o + 0x2A, struct.pack('<H', nxt))
        m.w32(TABLE + 4 * oid, o)
    # the record: a vtable whose slot 0 is a plain ret (Reset), and 0x38 bytes of its own content
    reset = m.alloc(8)
    m.u.mem_write(reset, b'\xC3')
    rvt = m.alloc(0x40)
    m.w32(rvt, reset)
    record = m.alloc(max(size, 0x40))
    m.w32(record, rvt)
    m.u.mem_write(record + 4, bytes(random.Random(record_seed).randrange(0, 256) for _ in range(size - 4)))
    if c_value is not None:
        m.w32(0x7D19B4 + 48 * player, c_value)
    # the event import (stdcall, two arguments): records the event pointer and the engine, returns 1
    cell = m.alloc(16)
    code = m.alloc(0x40)
    stub = (b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', cell)
            + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', cell + 4)
            + b'\xB8\x01\x00\x00\x00' + b'\xC2\x08\x00')
    m.u.mem_write(code, stub)
    m.w32(0x5C10A4, code)
    fake_vtbl = m.alloc(0x40)
    m.w32(0x5C10A8, fake_vtbl)
    engine = 0
    if engine_mode:
        handle_cell = m.alloc(16)
        m.w32(handle_cell, 0x1234 + engine_mode)
        engine = m.alloc(0x40)
        m.w32(engine + 0x18, 0 if engine_mode == 3 else handle_cell)
    m.w32(0xA32A10, engine)
    eax = m.call(target, 0, (record, flag), 0)
    ev_ptr, eng = struct.unpack('<II', bytes(m.u.mem_read(cell, 8)))
    ev_bytes = bytes(m.u.mem_read(ev_ptr, 0x18)) if ev_ptr else b''
    return eax, bytes(m.u.mem_read(record, size)), ev_bytes, eng


def scenario_lookup(m, key, blob_seed):
    rnd = random.Random(blob_seed)
    obj = m.alloc(0x800)
    m.u.mem_write(obj, bytes(rnd.randrange(0, 256) for _ in range(0x800)))
    return m.call(0x49BEB0, obj, (key,), 4)


SITE_HEAP = 0x60000000        # a region of the emulator for the CBuildingLists object and its arrays
SITE_OBJECT_SIZE = 0x472F4    # sizeof(CBuildingLists)
SITE_PLACED_ID = 0x2B         # the building id 0x424750 (stub) returns when it places one
SITE_RECORDS = 430            # the site records 0x68CFB0 + 848 n; n = kind + 83 race stays below this


class Bump:
    def __init__(self, m):
        self.m = m
        self.p = SITE_HEAP + 0x100000

    def take(self, n, data=None):
        a = self.p
        self.p += (n + 15) & ~15
        if data is not None:
            self.m.u.mem_write(a, bytes(data))
        return a


def make_stub(m, bump, value, nargs, retbytes):
    """a stub for a callee: it copies its nargs stack arguments and ecx into a record, returns value and pops retbytes"""
    rec = bump.take(4 * (nargs + 1))
    code = bytearray()
    for i in range(nargs):
        code += b'\x8B\x44\x24' + bytes([4 + 4 * i])            # mov eax, [esp+4+4i]
        code += b'\xA3' + struct.pack('<I', rec + 4 * i)        # mov [rec+4i], eax
    code += b'\x89\x0D' + struct.pack('<I', rec + 4 * nargs)   # mov [rec+4n], ecx
    code += b'\xB8' + struct.pack('<I', value & 0xFFFFFFFF)     # mov eax, value
    code += (b'\xC2' + struct.pack('<H', retbytes)) if retbytes else b'\xC3'
    addr = bump.take(len(code), bytes(code))
    return addr, rec, 4 * (nargs + 1)


def redirect(m, callee, stub):
    for at in [callee] + rebuilt_entries(ALL_HOOKS, dimg, DBASE, callee):
        m.u.mem_write(at, b'\xE9' + struct.pack('<i', stub - (at + 5)))


def scenario_site(m, s):
    """0x427610 (thiscall, x, y, player, kind, mode; ret 0x14): the site search of CBuildingLists. The callees it reaches
    through their addresses are stubs in both runs (they record their arguments); 0x4262C0 and 0x420470 run as they are."""
    m.u.mem_map(SITE_HEAP, 0x400000)
    b = Bump(m)
    W = s['width']
    this = SITE_HEAP
    m.w32(0x6829A8, W)
    flags = b.take(W * W, s['flags'])
    m.w32(0x681CF0, flags)
    m.w32(0x9A4124, b.take(2 * W * W, s['cells']))
    m.w32(0x6829A0, b.take(4 * W * W, s['kinds']))
    for i, arr in enumerate(s['blocks']):
        m.w32(0x681E20 + 4 * i, (b.take(W * W, arr) - flags) & 0xFFFFFFFF)
    for c in range(4):
        m.w32(0x9040F8 + 20 * c, s['owners'][c])
    for p in range(4):
        m.w32(0x7D19B4 + 48 * p, s['race'][p])
    for n, (dx, dy, kb, l1, l2) in enumerate(s['recs']):
        rec = 0x68CFB0 + 848 * n
        m.u.mem_write(rec, bytes([dx & 0xFF, dy & 0xFF]))
        m.u.mem_write(rec + 0x1DD, bytes([kb]))
        for base, words in ((0x2D4, l1), (0x2E4, l2)):
            if words:
                arr = b.take(4 * len(words), b''.join(struct.pack('<I', w) for w in words))
                m.w32(rec + base, arr)
                m.w32(rec + base + 4, arr + 4 * len(words))
            else:
                m.w32(rec + base, 0)
                m.w32(rec + base + 4, 0)
    # the CBuildingLists object: the scratch heights, the site flags (the grid bytes of each site are the marks)
    m.u.mem_write(this + 0x467DB, s['heights'])
    for p in range(4):
        for k in range(30):
            m.u.mem_write(this + 0x2ECD + 1025 * (k + 30 * p), bytes([s['siteflags'][p][k]]))
    sub = b.take(0x200)
    m.w32(sub + 0x17C, s['sub17c'])
    obj = b.take(0x80)
    m.w32(obj + 0x58, sub)
    m.w32(TABLE + 4 * SITE_PLACED_ID, obj)
    # the callees: 0x427DD0 (4 args), 0x427E30 (5), 0x424750 (5), 0x426D90 (6). 0x42B2A0 runs for real in both runs (rebuilt
    # code inlines it; it only writes into the role object, which is compared)
    recs = []
    for callee, value, nargs, ret in ((0x427DD0, s['rval'], 4, 0x10), (0x427E30, s['v427e30'], 5, 0x14),
                                      (0x424750, s['placed'], 5, 0x14), (0x426D90, s['v426d90'], 6, 0x18),):
        stub, rec, size = make_stub(m, b, value, nargs, ret)
        redirect(m, callee, stub)
        recs.append((rec, size))
    # the vtable object at 0x5F916C: its slot 0x40 (index 16) is a stub of 5 arguments
    vt = b.take(0x80)
    vstub, vrec, vsize = make_stub(m, b, s['ok'], 5, 0x14)
    m.w32(vt + 0x40, vstub)
    vobj = b.take(0x10)
    m.w32(vobj, vt)
    m.w32(0x5F916C, vobj)
    recs.append((vrec, vsize))
    eax = m.call(0x427610, this, (s['x'], s['y'], s['player'], s['kind'], s['mode']), 0x14)
    out = [eax, bytes(m.u.mem_read(this, SITE_OBJECT_SIZE)), bytes(m.u.mem_read(flags, W * W)),
           bytes(m.u.mem_read(sub, 0x200))]
    out += [bytes(m.u.mem_read(rec, size)) for rec, size in recs]
    return tuple(out)


def make_site_setup(r):
    W = r.choice([48, 56])
    s = {'width': W}
    s['x'] = r.randrange(16, W - 16)
    s['y'] = r.randrange(16, W - 16)
    s['kind'] = r.choice(list(range(0, 13)) + [0x1E, 0x1F, 0x20, 0x1F, 0x20])
    s['mode'] = r.choice([0, 1, 1, 2, 3])
    s['player'] = r.randrange(0, 4)
    s['race'] = [r.randrange(0, 5) for _ in range(4)]
    s['flags'] = bytes(r.choice([0] * 18 + [0x10, 0x01, 0x40, 0x20, 0x5F, 0x80]) for _ in range(W * W))
    s['cells'] = b''.join(struct.pack('<H', r.randrange(0, 4)) for _ in range(W * W))
    kinds = []
    for _ in range(W * W):
        kinds.append(r.choice([0, 1, 2, 5, 9, 0x80, 0xFF]))
        kinds.append(r.choice([0x11, 0x31, 0x41, 0x91, 0x21, 0x11, 0x31, 0x41, 0x30, 0x20, 0x15, 0x00, 0x25, 0x50, 0x70]))
        kinds.extend([0, 0])
    s['kinds'] = bytes(kinds)
    s['blocks'] = [bytes(1 if r.random() < 0.1 else 0 for _ in range(W * W)) for _ in range(6)]
    good = s['player'] if s['mode'] < 2 else 0
    s['owners'] = [(r.randrange(0, 1 << 32) & ~0xF) | (good if r.random() < 0.8 else r.randrange(0, 4)) for _ in range(4)]
    s['heights'] = bytes(r.choice([0, 0, 0, 1, 2, 5, 9, 0x20]) for _ in range(1024))
    s['siteflags'] = [[1 if r.random() < 0.5 else 0 for _ in range(30)] for _ in range(4)]
    s['sub17c'] = r.randrange(0, 1000)
    s['rval'] = r.choice([0, 1, 2, 5, 9])
    s['v427e30'] = r.choice([0, 1, 5, 0xFFFFFFFF])
    s['placed'] = r.choice([0, SITE_PLACED_ID])
    s['v426d90'] = r.choice([0, 1, 0x20, 0x30, 0x60, 0xA0, 0x100, 0x180, 0x1C0, 0x300])
    s['ok'] = r.choice([0, 1])
    recs = []
    for _ in range(SITE_RECORDS):
        dx = r.randrange(-2, 3)
        dy = r.randrange(-2, 3)
        kb = 7 if r.random() < 0.3 else r.choice([0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12])
        lists = []
        for _ in range(2):
            words = [r.choice([0, r.randrange(0, 1 << 32)]) for _ in range(r.randrange(0, 5))]
            lists.append(words)
        recs.append((dx, dy, kb, lists[0], lists[1]))
    s['recs'] = recs
    return s


def scenario_site_pair(setup):
    return [scenario_site(Machine(x), setup) for x in (False, True)]


def call_fastcall(m, addr, ecx, edx):
    """fastcall with ret 0: the two arguments in ecx and edx, the return address is the only stack word"""
    u = m.u
    esp = STACK + 0xF0000 - 4
    u.mem_write(esp, struct.pack('<I', RET))
    u.reg_write(X.UC_X86_REG_ECX, ecx)
    u.reg_write(X.UC_X86_REG_EDX, edx)
    u.reg_write(X.UC_X86_REG_ESP, esp)
    u.emu_start(addr, RET, count=5_000_000)
    assert u.reg_read(X.UC_X86_REG_EIP) == RET and u.reg_read(X.UC_X86_REG_ESP) == esp + 4
    return u.reg_read(X.UC_X86_REG_EAX)


# --- FindPath 0x518730 (AStarTiling::FindPath, cdecl, start/goal packed, result object, mode) ---
# An open grid (or one with blocked cells): tile id = y * width + x + 1 (0 is invalid), the record of a tile is packed
# (y << 16) | x at +8, its neighbour list at +0x10 is a count byte and the u16 ids from +4 (the 4 neighbours in the grid).
FP_TILE_TABLE = 0x009040F8
FP_CELLS_PTR = 0x009A4124
FP_WIDTH = 0x006829A8
FP_HEAP = 0x60000000
FP_OUT_SIZE = 0x100
FP_FN_SLOTS = (0x0081FE08, 0x0081FE18, 0x0081FE24, 0x0081FE20)   # function pointers: the rebuild stores its own addresses
FP_GLOBALS = 0x0081FE00


def fp_setup(m, width, blocked):
    m.u.mem_map(FP_HEAP, 0x200000)
    cursor = [FP_HEAP]

    def take(n, data=None):
        a = cursor[0]
        cursor[0] += (n + 15) & ~15
        if data is not None:
            m.u.mem_write(a, bytes(data))
        return a

    m.w32(FP_WIDTH, width)
    cells = b''.join(struct.pack('<H', y * width + x + 1) for y in range(width) for x in range(width))
    cell_arr = take(len(cells), cells)
    m.w32(FP_CELLS_PTR, cell_arr)
    m.w32(FP_CELLS_PTR + 4, cell_arr)
    for y in range(width):
        for x in range(width):
            tid = y * width + x + 1
            nb = []
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < width and 0 <= ny < width:
                    nb.append(ny * width + nx + 1)
            words = take(4 + 2 * len(nb), bytes([len(nb), 0, 0, 0]) + b''.join(struct.pack('<H', v) for v in nb))
            rec = FP_TILE_TABLE + 20 * tid
            m.w32(rec + 0, blocked.get((x, y), 0))
            m.w32(rec + 8, ((y << 16) | x) & 0xFFFFFFFF)
            m.w32(rec + 0x10, words)
    return take(FP_OUT_SIZE)


def fp_blank_fn_slots(glob):
    g = bytearray(glob)
    for slot in FP_FN_SLOTS:
        off = slot - FP_GLOBALS
        g[off:off + 4] = b'\0\0\0\0'
    return bytes(g)


def scenario_findpath(m, width, blocked, flags, start, goal):
    """the eax, the result object and the globals of the search (the function pointer slots blanked: they hold each run's
    own addresses)"""
    out = fp_setup(m, width, blocked)
    eax = m.call(0x518730, 0, (((start[1] << 16) | start[0]), ((goal[1] << 16) | goal[0]), out, flags), 0)
    return (eax & 0xFFFFFFFF, bytes(m.u.mem_read(out, FP_OUT_SIZE)), fp_blank_fn_slots(bytes(m.u.mem_read(FP_GLOBALS, 0x40))))


def fp_trial(seed):
    r = random.Random(seed)
    width = r.randrange(6, 41)
    density = r.choice([0.0, 0.0, 0.05, 0.15, 0.25])
    blocked = {}
    for y in range(width):
        for x in range(width):
            if r.random() < density:
                blocked[(x, y)] = r.choice([0x2C000000, 0x1C000000, 0x34000000, 0x04000000])
    start = (r.randrange(width), r.randrange(width))
    goal = start if r.random() < 0.1 else (r.randrange(width), r.randrange(width))
    flags = r.choice([0x0, 0x0, 0x10, 0x40, 0x50, 0x80, 0x80, 0x90, 0x180, 0x200, 0x1F0])
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        try:
            pair.append(scenario_findpath(m, width, blocked, flags, start, goal))
        except AssertionError as e:
            pair.append(('exception', str(e)[:120]))
    return flags, pair


def fp_budget_chains(port_budget, count):
    """the budget callback 0x519160 (fastcall: candidates in ecx, result object in edx) on random walks from a goal to the
    start: the candidate chain (parent ids at +4 of each 8-byte entry), the goal and the start in the globals"""
    W = 60
    pairs = []
    for t in range(count):
        r = random.Random(1900 + t)
        x, y = r.randrange(30, W), r.randrange(30, W)
        chain = []
        while True:
            chain.append(y * W + x + 1)
            if x == 0 and y == 0:
                break
            if x > 0 and (y == 0 or r.random() < 0.5):
                x -= 1
            else:
                y -= 1
        row = []
        for dll, addr in ((False, 0x519160), (True, port_budget)):
            m = Machine(dll)
            cand = m.alloc(0x2000 * 4)
            out = m.alloc(FP_OUT_SIZE)
            for a, b in zip(chain, chain[1:]):
                m.u.mem_write(cand + 8 * a + 4, struct.pack('<H', b))
            for t_id in chain:
                m.u.mem_write(FP_TILE_TABLE + 20 * t_id + 8, struct.pack('<I', (((t_id - 1) // W) << 16) | ((t_id - 1) % W)))
            m.w32(0x0081FE10, chain[0])
            m.w32(0x0081FE2C, ((((chain[0] - 1) // W) << 16) | ((chain[0] - 1) % W)))
            m.w32(0x0081FE38, chain[-1])
            m.u.mem_write(out, b'\0' * FP_OUT_SIZE)
            eax = call_fastcall(m, addr, cand, out)
            row.append((eax, bytes(m.u.mem_read(out, FP_OUT_SIZE))))
        pairs.append(row)
    return pairs


def fp_port_budget_address():
    m = Machine(True)
    scenario_findpath(m, 10, {}, 0x80, (0, 0), (5, 8))
    return struct.unpack('<I', bytes(m.u.mem_read(0x0081FE18, 4)))[0]


# --- CInputProcessor::RemoveId 0x4AF230 (thiscall, one stack argument: the id; ret 4) ---
CIP_INSTANCE = 0x00794B98
CIP_SIZE = 0x100
CIP_VECTOR = CIP_INSTANCE + 0x70          # msvc6::Vector<uint16_t>: allocator byte, first at +4, last at +8, end at +0xC
OBJECT_TABLE = 0x00738A4C                 # CObjectList: one ObjectBase pointer per id


def scenario_removeid(m, ids, objects_present, removed_id):
    """the selection holds ids (the vector), each id with an object (field14 at +0x14 set to 0x600) unless missing; the id
    removed is removed. Returns the result, the instance bytes, the vector elements and the field14 of each object."""
    n = len(ids)
    buf = m.alloc(2 * max(n, 1) + 16)
    for i, v in enumerate(ids):
        m.u.mem_write(buf + 2 * i, struct.pack('<H', v))
    m.w32(CIP_VECTOR + 4, buf)
    m.w32(CIP_VECTOR + 8, buf + 2 * n)
    m.w32(CIP_VECTOR + 0xC, buf + 2 * n)
    objs = {}
    for v in ids:
        if v in objects_present:
            obj = m.alloc(0x40)
            m.w32(obj + 0x14, 0x600 | 0x10)      # the selection bits set, plus an unrelated bit kept
            m.w32(OBJECT_TABLE + 4 * v, obj)
            objs[v] = obj
    try:
        # the empty selection reaches ResetSelectionDisplay, which calls GfxEngine through IAT slots the emulator does not
        # resolve: each slot gets a stub that counts its calls, returns 0 and pops its stack arguments (ret N)
        counts = []
        for slot, pops in ((0x005C11A4, 12), (0x005C1234, 8), (0x005C11A0, 8)):
            cnt = m.alloc(4)
            stub = m.alloc(16)
            m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt) + b'\x31\xC0\xC2' + struct.pack('<H', pops))
            m.w32(slot, stub)
            counts.append((slot, cnt))
        m.call(0x4AF230, CIP_INSTANCE, (removed_id,), 4)
        gfx_calls = tuple(m.r32(cnt) for _, cnt in counts)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    # eax is not compared: the original returns a leftover value that none of its 19 call sites reads (each writes eax
    # first, or tests the result of the virtual call that follows); the function is void in the port
    first = m.r32(CIP_VECTOR + 4)
    last = m.r32(CIP_VECTOR + 8)
    elems = b''
    if first and last > first:
        elems = bytes(m.u.mem_read(first, last - first))
    fields = tuple(m.r32(objs[v] + 0x14) for v in sorted(objs))
    return (None, bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), elems, fields, gfx_calls)


def removeid_cases():
    """the cases of the RemoveId check: (ids in the selection, which of them have an object, the id removed)"""
    return [
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, 12),     # a present id from the middle
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, 5),      # the first element
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, 3),      # the last element
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, 44),     # not in the selection
        ([5, 9, 12, 7, 3], {9, 12, 7, 3}, 5),         # in the selection, no object behind the id
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, 0),      # zero does nothing
        ([5, 9, 12, 7, 3], {5, 9, 12, 7, 3}, -1),     # negative does nothing
        ([42], {42}, 42),                             # the only element: the selection is emptied (0x4AF340, 0x4AF560)
        ([42, 43], {42, 43}, 43),                     # the last of two
        ([], {}, 7),                                  # an empty selection
    ]


def removeid_pair(case):
    ids, present, removed = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_removeid(m, ids, present, removed & 0xFFFFFFFF))
    return pair


# --- CInputProcessor::ClearIds 0x4B0240 (thiscall, no arguments; ret) ---

def scenario_clearids(m, ids, objects, first_null=False):
    """the selection holds ids; objects maps an id to (kind, role) where role is None for a non-building. A building's role
    has a vtable whose slot 12 is a stub that counts its calls and records the role it was called on. Returns the instance,
    the vector, the flags and kinds of the objects, and the role stub records."""
    n = len(ids)
    buf = m.alloc(2 * max(n, 1) + 16)
    for i, v in enumerate(ids):
        m.u.mem_write(buf + 2 * i, struct.pack('<H', v))
    counter = m.alloc(8)
    slot12 = m.alloc(0x40)
    stub = m.alloc(0x40)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', counter)      # inc dword [counter]
                  + b'\x89\x0D' + struct.pack('<I', counter + 4)      # mov [counter+4], ecx
                  + b'\xC3')                                          # ret
    vtbl = m.alloc(0x40)
    m.w32(vtbl + 48, stub)
    m.w32(slot12, 0)
    if first_null:
        m.w32(CIP_VECTOR + 4, 0)
        m.w32(CIP_VECTOR + 8, 0)
    else:
        m.w32(CIP_VECTOR + 4, buf)
        m.w32(CIP_VECTOR + 8, buf + 2 * n)
    m.w32(CIP_VECTOR + 0xC, buf + 2 * n)
    made = {}
    for v in ids:
        if v not in objects:
            continue
        kind, role = objects[v]
        obj = m.alloc(0x80)
        m.w32(obj + 0x14, 0x600 | 0x10)
        m.u.mem_write(obj + 0x0A, struct.pack('<H', kind))
        if role:
            role_obj = m.alloc(0x10)
            m.w32(role_obj, vtbl)
            m.w32(obj + 0x58, role_obj)
        m.w32(OBJECT_TABLE + 4 * v, obj)
        made[v] = obj
    m.call(0x4B0240, CIP_INSTANCE, (), 0)
    first = m.r32(CIP_VECTOR + 4)
    last = m.r32(CIP_VECTOR + 8)
    elems = bytes(m.u.mem_read(first, last - first)) if first and last > first else b''
    flags = tuple(m.r32(made[v] + 0x14) for v in sorted(made))
    kinds = tuple(bytes(m.u.mem_read(made[v] + 0x0A, 2)) for v in sorted(made))
    calls = m.r32(counter)
    recorded = m.r32(counter + 4)
    return (bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), elems, flags, kinds, calls, recorded)


def clearids_cases():
    plain = (1, None)
    building = (8, 'role')
    return [
        ([5, 9, 12, 7], {5: plain, 9: plain, 12: plain, 7: plain}, False),       # plain objects
        ([5, 9, 12, 7], {5: building, 9: building, 12: building, 7: building}, False),   # all buildings
        ([5, 9, 12, 7], {5: plain, 9: building, 12: plain, 7: building}, False),  # mixed
        ([5, 9, 12, 7], {5: plain, 12: building, 7: plain}, False),              # id 9 missing an object
        ([5, 9, 12, 7], {}, False),                                              # no objects at all
        ([42], {42: building}, False),                                           # one building
        ([], {}, False),                                                         # empty selection (first == last)
        ([5, 9], {5: plain, 9: plain}, True),                                    # vector with no storage (first null)
    ]


def clearids_pair(case):
    ids, objs, first_null = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        try:
            pair.append(scenario_clearids(m, ids, objs, first_null))
        except AssertionError as e:
            pair.append(('exception', str(e)[:120]))
    return pair


# --- small CInputProcessor members: the bool results (al), the instance and the CLogic words ---
CLOGIC_PTR = 0x00A32A28
RECORD_TABLE = 0x0068CFB0
RECORD_SIZE = 848


def scenario_small_member(m, addr, mode, flag69, logic_fill, source_dword):
    """a thiscall with one stack argument (a pointer to a source whose dword at +8 is source_dword). Returns al (the bool
    result), the instance, the CLogic object and the source."""
    m.w32(CIP_INSTANCE + 0x50, mode)
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    m.w32(CIP_INSTANCE + 0x14, 0x1234)
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes(logic_fill))
    m.w32(CLOGIC_PTR, logic)
    source = m.alloc(0x20)
    m.u.mem_write(source, b'\x11' * 0x20)
    m.w32(source + 8, source_dword)
    # SetSelectionModeNine calls GfxEngine::EnableIconLayer through an IAT slot the emulator does not resolve: a counting
    # stub stands in for it in both runs (ret 8: this and the flag are its stack arguments)
    cnt = m.alloc(4)
    stub = m.alloc(16)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt) + b'\x31\xC0\xC2\x08\x00')
    m.w32(0x005C1234, stub)
    eax = m.call(addr, CIP_INSTANCE, (source,), 4)
    return (eax & 0xFF, bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), bytes(m.u.mem_read(logic, 0x40)),
            bytes(m.u.mem_read(source, 0x20)), m.r32(cnt))


def small_member_cases():
    fill = [(i * 7 + 3) & 0xFF for i in range(0x40)]
    other = [0x5A] * 0x40
    return [
        (0x004B0760, 4, 0, fill, 0),        # SetSelectionModeTen from press
        (0x004AE1D0, 5, 1, other, 0),       # SetSelectionModeNine from hold
        (0x004AAA70, 0, 0, fill, 0),        # ReturnTrue
        (0x004AE1C0, 0, 0, fill, 0),        # ReturnFalse (slot 140)
        (0x004AE250, 0, 0, fill, 0),        # ReturnFalse (slot 124)
        (0x004AD050, 4, 0, fill, 0),        # ClearLogicWords: CLogic +0x10, +0x14, +0x18 cleared
        (0x004AF2E0, 4, 0, fill, 0),        # ToggleFlag69: 0 becomes 1, copied to CLogic +0xC
        (0x004AF2E0, 4, 1, other, 0),       # ToggleFlag69: 1 becomes 0
        (0x004ACB10, 4, 0, fill, 0xDEAD0007),  # StoreArgumentDword: source +8 to this +0x14
    ]


def small_member_pair(case):
    addr, mode, flag69, logic_fill, source_dword = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        try:
            pair.append(scenario_small_member(m, addr, mode, flag69, logic_fill, source_dword))
        except AssertionError as e:
            pair.append(('exception', str(e)[:120]))
    return pair


def scenario_clamp(m, value, lo, hi):
    ptr = m.alloc(8)
    m.w32(ptr, value)
    m.call(0x004AFE70, 0, (ptr, lo & 0xFFFFFFFF, hi & 0xFFFFFFFF), 0)
    return m.r32(ptr)


def clamp_cases():
    return [(5, 10, 20), (25, 10, 20), (15, 10, 20), (10, 10, 20), (20, 10, 20), (-3, 0, 9), (9, 0, 9)]


def scenario_record_kind(m, index, value):
    m.u.mem_write(RECORD_TABLE + RECORD_SIZE * index + 0x1DD, bytes([value]))
    return m.call(0x004262C0, 0, (index,), 0) & 0xFF


def record_kind_cases():
    return [(0, 7), (1, 6), (2, 8), (3, 0), (5, 7), (7, 7), (9, 255)]


# --- the selection reset members: ClearSelectionIfAny 0x4B02F0, ClearIdsAndNotify 0x4AF300, ResetAndNotify 0x4AF5F0,
#     NotifySelectionReset 0x4AF340, EmptySelectionReturnFalse 0x4AF330 (the reset and the clear through the engine stubs) ---
GFX_OBJECT_PTR = 0x00A32A08
EVENT_MANAGER_PTR = 0x00A32A10
RESET_STUBS = ((0x005C11A4, 12), (0x005C1234, 8), (0x005C11A0, 8))


def counting_stub(m, pops):
    """a stub that counts its calls, returns 0 and pops pops bytes (ret N); returns (address, counter address)"""
    cnt = m.alloc(4)
    stub = m.alloc(16)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt) + b'\x31\xC0' + (b'\xC2' + struct.pack('<H', pops) if pops else b'\xC3'))
    return stub, cnt


def scenario_reset_member(m, addr, kind_fn, ids, objects, mode, pops, this_arg_style):
    """runs one of the reset members with the selection ids (objects maps an id to (kind, role_flag)); returns the result
    byte, the instance, the vector, the flags and kinds of the objects, and the counts of the engine stubs and the role
    slots (12 and 22). The CLogic and the gfx object exist; the event manager is absent (no event is sent)."""
    n = len(ids)
    buf = m.alloc(2 * max(n, 1) + 16)
    for i, v in enumerate(ids):
        m.u.mem_write(buf + 2 * i, struct.pack('<H', v))
    m.w32(CIP_VECTOR + 4, buf)
    m.w32(CIP_VECTOR + 8, buf + 2 * n)
    m.w32(CIP_VECTOR + 0xC, buf + 2 * n)
    m.w32(CIP_INSTANCE + 0x50, mode)
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x5A] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    gfx = m.alloc(0x40)
    m.w32(GFX_OBJECT_PTR, gfx)
    m.w32(EVENT_MANAGER_PTR, 0)
    counts = []
    for slot, pops_n in RESET_STUBS:
        stub, cnt = counting_stub(m, pops_n)
        m.w32(slot, stub)
        counts.append(cnt)
    role_slot_count = m.alloc(8)
    # slot 12 (ClearIds) is called with no arguments; slot 22 (ResetSelectionDisplay) with two, so it pops 8
    stub12 = m.alloc(16)
    m.u.mem_write(stub12, b'\xFF\x05' + struct.pack('<I', role_slot_count) + b'\x31\xC0\xC3')
    stub22 = m.alloc(16)
    m.u.mem_write(stub22, b'\xFF\x05' + struct.pack('<I', role_slot_count) + b'\x31\xC0\xC2\x08\x00')
    slots = [stub12] * 24
    slots[22] = stub22
    vtbl = m.alloc(0x60)
    m.u.mem_write(vtbl, struct.pack('<24I', *slots))
    role_obj = m.alloc(0x10)
    m.w32(role_obj, vtbl)
    made = {}
    for v in ids:
        if v not in objects:
            continue
        kind, role_flag = objects[v]
        obj = m.alloc(0x80)
        m.w32(obj + 0x14, 0x600 | 0x10)
        m.u.mem_write(obj + 0x0A, struct.pack('<H', kind))
        if role_flag:
            m.w32(obj + 0x58, role_obj)
        m.w32(OBJECT_TABLE + 4 * v, obj)
        made[v] = obj
    try:
        if this_arg_style:
            r = m.call(addr, CIP_INSTANCE, (0,), pops)
        else:
            r = m.call(addr, CIP_INSTANCE, (), pops)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    first = m.r32(CIP_VECTOR + 4)
    last = m.r32(CIP_VECTOR + 8)
    elems = bytes(m.u.mem_read(first, last - first)) if first and last > first else b''
    flags = tuple(m.r32(made[v] + 0x14) for v in sorted(made))
    return (r & 0xFF, bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), elems, flags,
            tuple(m.r32(c) for c in counts), m.r32(role_slot_count), bytes(m.u.mem_read(logic, 0x40)))


def reset_member_cases():
    building = (8, True)
    plain = (1, False)
    return [
        (0x004B02F0, [5, 9], {5: building, 9: plain}, 4, 0, False),   # ClearSelectionIfAny with ids: clears and resets
        (0x004B02F0, [], {}, 4, 0, False),                            # ClearSelectionIfAny without ids: nothing
        (0x004AF300, [5, 9, 12], {5: building, 9: plain, 12: building}, 4, 4, True),  # ClearIdsAndNotify
        (0x004AF300, [], {}, 4, 4, True),                             # ClearIdsAndNotify with an empty selection
        (0x004AF5F0, [7], {7: building}, 4, 0, False),                # ResetAndNotify with one building
        (0x004AF5F0, [], {}, 4, 0, False),                            # ResetAndNotify with nothing selected
        (0x004AF340, [5, 9], {5: plain, 9: plain}, 4, 4, True),       # NotifySelectionReset (the argument unused)
        (0x004AF330, [5], {5: building}, 4, 4, True),                 # EmptySelectionReturnFalse (slot 8)
    ]


def reset_member_pair(case):
    addr, ids, objects, mode, pops, this_arg_style = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_reset_member(m, addr, None, ids, objects, mode, pops, this_arg_style))
    return pair


# --- the send family of CInputProcessor: SendOrder13A7 0x4AC030, 13A8 0x4AC0E0, 138B 0x4ABDA0, 13B0 0x4AB670,
#     13B4 0x4AB730, and BeginModeSeven 0x4AC1A0 (the mode and two engine calls) ---
NET_GAME_PTR = 0x00A32A38
NET_SEND = 0x0057C980
LOCAL_PLAYER = 0x007D2080


def scenario_send(m, addr, ids, arg_word, arg_dword, net_present):
    """one thiscall with the argument source (the word at +8 and the dword at +0xC); the session's Send is replaced by a
    stub that records its count, this and the event pointer; the event's first 0x20 bytes are read back after the call"""
    n = len(ids)
    buf = m.alloc(2 * max(n, 1) + 16)
    for i, v in enumerate(ids):
        m.u.mem_write(buf + 2 * i, struct.pack('<H', v))
    m.w32(CIP_VECTOR + 4, buf)
    m.w32(CIP_VECTOR + 8, buf + 2 * n)
    m.w32(CIP_VECTOR + 0xC, buf + 2 * n)
    m.w32(LOCAL_PLAYER, 2)
    cnt = m.alloc(8)
    rec = m.alloc(8)
    stub = m.alloc(0x20)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)            # inc dword [cnt]
                  + b'\x8B\x44\x24\x04'                                 # mov eax, [esp+4] (the event pointer)
                  + b'\xA3' + struct.pack('<I', rec)                    # mov [rec], eax
                  + b'\x89\x0D' + struct.pack('<I', rec + 4)            # mov [rec+4], ecx (this)
                  + b'\xC2\x04\x00')                                    # ret 4
    redirect(m, NET_SEND, stub)
    gfx_counts = []
    for slot, pops in ((0x005C1234, 8), (0x005C11A4, 12)):
        gstub = m.alloc(16)
        gcnt = m.alloc(4)
        m.u.mem_write(gstub, b'\xFF\x05' + struct.pack('<I', gcnt) + b'\x31\xC0\xC2' + struct.pack('<H', pops))
        m.w32(slot, gstub)
        gfx_counts.append(gcnt)
    m.w32(GFX_OBJECT_PTR, m.alloc(0x40))
    m.w32(CLOGIC_PTR, m.alloc(0x40))
    m.w32(NET_GAME_PTR, m.alloc(0x40) if net_present else 0)
    source = m.alloc(0x20)
    m.u.mem_write(source, b'\x22' * 0x20)
    m.w32(source + 8, arg_word)
    m.w32(source + 0xC, arg_dword)
    try:
        r = m.call(addr, CIP_INSTANCE, (source,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    ev_ptr = m.r32(rec)
    ev = bytes(m.u.mem_read(ev_ptr, 0x20)) if m.r32(cnt) else b''
    return (r & 0xFF, bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), m.r32(cnt), m.r32(rec + 4) if m.r32(cnt) else 0,
            ev, tuple(m.r32(g) for g in gfx_counts), bytes(m.u.mem_read(CLOGIC_PTR and m.r32(CLOGIC_PTR), 0x40)))


def send_cases():
    return [
        (0x004AC030, [0x1234, 0x77], 0xBEEF, 0x00ABCDEF, True),    # SendOrder13A7 with a session
        (0x004AC030, [0x1234, 0x77], 0xBEEF, 0x00ABCDEF, False),   # SendOrder13A7 without a session
        (0x004AC0E0, [0x0042], 0x1357, 0x0F0F0F0F, True),         # SendOrder13A8: the first id high, the word low
        (0x004AB670, [0x0042], 0x2468, 0x55AA55AA, True),         # SendOrder13B0 (returns false)
        (0x004AB730, [0x0042], 0x9ABC, 0x12345678, True),         # SendOrder13B4 (returns false)
        (0x004ABDA0, [0x0009], 0, 0, True),                       # SendOrder138B: lParam 0
        (0x004AC1A0, [], 0, 0x0000CAFE, True),                    # BeginModeSeven: mode 7 and the two engine calls
    ]


def send_pair(case):
    addr, ids, arg_word, arg_dword, net = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_send(m, addr, ids, arg_word, arg_dword, net))
    return pair


# --- table members that call original helpers: SetLogicFlagFromArgument 0x4AAC70, CallFirstSelectedObject 0x4ABCA0,
#     SetLogicCallback 0x4AB2F0 ---
STATISTIC_OBJECT = 0x00795938


def scenario_table_member(m, addr, ids, objects, word8, ptr12_value, flag69):
    """one thiscall with the argument source: its word at +8 and the pointer at +0xC (to a struct whose +4 is ptr12_value).
    Returns al, the instance, the CLogic object, the source, the selected objects' bytes and the statistic object"""
    n = len(ids)
    buf = m.alloc(2 * max(n, 1) + 16)
    for i, v in enumerate(ids):
        m.u.mem_write(buf + 2 * i, struct.pack('<H', v))
    m.w32(CIP_VECTOR + 4, buf)
    m.w32(CIP_VECTOR + 8, buf + 2 * n)
    m.w32(CIP_VECTOR + 0xC, buf + 2 * n)
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x33] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    stat = m.alloc(0x100)
    m.u.mem_write(stat, bytes([0x44] * 0x100))
    # the statistic helper 0x4BA360 starts with call [eax], eax = [0x794610]: 0x794610 holds a vtable whose slot 0 is a
    # stub (counts, returns 0)
    tcount = m.alloc(4)
    tstub = m.alloc(16)
    m.u.mem_write(tstub, b'\xFF\x05' + struct.pack('<I', tcount) + b'\x31\xC0\xC3')
    tvt = m.alloc(16)
    m.w32(tvt, tstub)
    m.w32(0x00794610, tvt)
    # CallFirstSelectedObject reads the object's role (+0x58) and calls its vtable slot 10 (returns 0): the role gets a
    # counting stub there (the counter is in the result)
    rcnt = m.alloc(4)
    rstub = m.alloc(16)
    m.u.mem_write(rstub, b'\xFF\x05' + struct.pack('<I', rcnt) + b'\x31\xC0\xC3')
    rvt = m.alloc(0x40)
    m.w32(rvt + 0x28, rstub)
    role = m.alloc(0x10)
    m.w32(role, rvt)
    made = {}
    for v in ids:
        if v in objects:
            obj = m.alloc(0x80)
            m.u.mem_write(obj, bytes([0x66] * 0x80))
            m.w32(obj + 0x58, role)
            m.w32(obj + 0x14, 0x600)
            m.u.mem_write(obj + 0x0A, struct.pack('<H', objects[v]))
            m.w32(OBJECT_TABLE + 4 * v, obj)
            made[v] = obj
    # SetLogicCallback's 0x426710 divides by the high word of the struct's +0x3C: the fields are sane values
    struct_ptr = m.alloc(0x80)
    m.u.mem_write(struct_ptr, b'\x77' * 0x80)
    m.w32(struct_ptr + 4, ptr12_value)
    m.w32(struct_ptr + 0x34, 0x100)
    m.w32(struct_ptr + 0x38, 0x40)
    m.w32(struct_ptr + 0x3C, 0x00020000)
    source = m.alloc(0x20)
    m.u.mem_write(source, b'\x88' * 0x20)
    m.w32(source + 8, word8)
    m.w32(source + 0xC, struct_ptr)
    try:
        r = m.call(addr, CIP_INSTANCE, (source,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    objs = tuple(bytes(m.u.mem_read(made[v], 0x80)) for v in sorted(made))
    return (r & 0xFF, bytes(m.u.mem_read(CIP_INSTANCE, CIP_SIZE)), bytes(m.u.mem_read(logic, 0x40)),
            bytes(m.u.mem_read(stat, 0x100)), objs, m.r32(rcnt))


def table_member_cases():
    return [
        (0x004AAC70, [], {}, 1, 0x1C, 0),          # SetLogicFlagFromArgument: word 1 sets the flag
        (0x004AAC70, [], {}, 2, 0x1C, 0),          # word 2 clears it
        (0x004ABCA0, [9], {9: 1}, 0, 0x1C, 0),     # CallFirstSelectedObject with one plain object
        (0x004ABCA0, [9, 5], {9: 8, 5: 1}, 0, 0x1C, 0),  # with a building first
        # SetLogicCallback with the pointer's +4 equal to 0x1C is not in the suite: 0x426710 reads the local player's record
        # (0x7D19B4 + 0x30 * player) and divides by a field of it at 0x4CA970; the fixture does not model that table yet
        (0x004AB2F0, [], {}, 0, 0x2A, 1),          # the pointer's +4 is another value: nothing
    ]


def table_member_pair(case):
    addr, ids, objects, word8, ptr12_value, flag69 = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_table_member(m, addr, ids, objects, word8, ptr12_value, flag69))
    return pair


# --- Register*Info members: RegisterSettlerStatisticInfo 0x4AB460, RegisterFreeCarrierInfo 0x4AB4A0,
#     RegisterSettlerProductionInfo 0x4AB4E0. Each calls its register function as cdecl (info, 0, flag69) and then stores
#     the function in CLogic +4, the info in +8 and the flag in +0xC. The register functions (0x4572E0, 0x457800, 0x457620)
#     need their own state (their records), which their own scenarios set up; here they are replaced by a recording stub
#     in both runs, so only the member's call and its CLogic writes are compared. ---
REGISTER_CASES = (
    (0x004AB460, 0x004572E0, 0x00794868),
    (0x004AB4A0, 0x00457800, 0x00793F70),
    (0x004AB4E0, 0x00457620, 0x00794108),
    (0x004AB5A0, 0x004A1760, 0x007946C0),
)


def scenario_register(m, addr, callee, info, flag69):
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x2B] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    cnt = m.alloc(4)
    rec = m.alloc(12)
    stub = m.alloc(64)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)               # inc dword [cnt]
                  + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', rec)       # arg 1 -> rec
                  + b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', rec + 4)   # arg 2 -> rec+4
                  + b'\x8B\x44\x24\x0C' + b'\xA3' + struct.pack('<I', rec + 8)   # arg 3 -> rec+8
                  + b'\x31\xC0\xC3')                                             # xor eax, eax; ret (cdecl)
    redirect(m, callee, stub)
    try:
        eax = m.call(addr, CIP_INSTANCE, (0,), 4)   # thiscall with one unused stack argument (ret 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    logic_bytes = bytearray(m.u.mem_read(logic, 0x40))
    logic_bytes[4:8] = b'\0\0\0\0'          # the function stored there: the port's own rebuilt address in one run
    args = tuple(m.r32(rec + 4 * i) for i in range(3))
    return (eax & 0xFF, bytes(logic_bytes), m.r32(cnt), args)


def register_cases():
    return [(addr, callee, info, flag) for (addr, callee, info) in REGISTER_CASES for flag in (0, 1)]


def register_pair(case):
    addr, callee, info, flag69 = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_register(m, addr, callee, info, flag69))
    return pair


# --- SetGlobal7943D4AndRegister 0x4AB5E0 (source: +8 dword to the global 0x7943D4; then the register call),
#     RegisterInfo794B58 0x4ACCB0 (0x475090 on 0x794B58 with 0, 0; CLogic +0x10, +0x14, +0x18), SendEvent278 0x4AB520 ---
GLOBAL_7943D4 = 0x007943D4
EVENT_ENGINE_PTR = 0x00A32A10
SEND_AMESSAGE_SLOT = 0x005C10A4


def scenario_source_register(m, addr, callee, info, flag69, source_dword):
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x2B] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    source = m.alloc(0x20)
    m.u.mem_write(source, b'\x99' * 0x20)
    m.w32(source + 8, source_dword)
    cnt = m.alloc(4)
    rec = m.alloc(12)
    stub = m.alloc(64)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)
                  + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', rec)
                  + b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', rec + 4)
                  + b'\x8B\x44\x24\x0C' + b'\xA3' + struct.pack('<I', rec + 8)
                  + b'\x31\xC0\xC3')
    redirect(m, callee, stub)
    m.w32(GLOBAL_7943D4, 0)
    try:
        eax = m.call(addr, CIP_INSTANCE, (source,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    logic_bytes = bytearray(m.u.mem_read(logic, 0x40))
    logic_bytes[4:8] = b'\0\0\0\0'
    args = tuple(m.r32(rec + 4 * i) for i in range(3))
    return (eax & 0xFF, bytes(logic_bytes), m.r32(cnt), args, m.r32(GLOBAL_7943D4))


def scenario_register794b58(m, addr, callee, flag69):
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x2B] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    cnt = m.alloc(4)
    rec = m.alloc(12)
    stub = m.alloc(64)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)
                  + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', rec)
                  + b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', rec + 4)
                  + b'\x8B\x44\x24\x0C' + b'\xA3' + struct.pack('<I', rec + 8)
                  + b'\x31\xC0\xC3')
    redirect(m, callee, stub)
    if callee == 0x475090:
        # 0x475090 only forwards its three arguments to the thiscall 0x4749F0, and rebuilt code inlines it, so record there too
        inner = m.alloc(64)
        body = bytes(m.u.mem_read(stub, 6 + 3 * 9 + 2))
        m.u.mem_write(inner, body + b'\xC2\x0C\x00')               # the same recorder, ending in ret 0xC
        redirect(m, 0x4749F0, inner)
    try:
        eax = m.call(addr, CIP_INSTANCE, (0,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    logic_bytes = bytearray(m.u.mem_read(logic, 0x40))
    logic_bytes[0x10:0x14] = b'\0\0\0\0'
    args = tuple(m.r32(rec + 4 * i) for i in range(3))
    return (eax & 0xFF, bytes(logic_bytes), m.r32(cnt), args)


def scenario_send278(m, engine):
    """SendEvent278: the event engine pointer (0 or an object); its SendAMessage is the IAT slot, a stub (ret 8) that
    records its count, this and the event pointer"""
    m.w32(EVENT_ENGINE_PTR, engine)
    cnt = m.alloc(4)
    rec = m.alloc(8)
    stub = m.alloc(64)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)
                  + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', rec)     # the first argument (this)
                  + b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', rec + 4)  # the second: the event pointer
                  + b'\x31\xC0\xC2\x08\x00')
    m.w32(SEND_AMESSAGE_SLOT, stub)
    try:
        eax = m.call(0x004AB520, CIP_INSTANCE, (0,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    count = m.r32(cnt)
    # CEvn_Event is 0x18 bytes (vtable, type, wParam, lParam, extra, handled); beyond it the original leaves its own
    # exception frame on the stack, so only the event's bytes are compared
    ev = bytes(m.u.mem_read(m.r32(rec + 4), 0x18)) if count else b''
    return (eax & 0xFF, count, m.r32(rec) if count else 0, ev)


def scenario_first_register(m, addr, callee, flag69, first_id):
    """RegisterFirstSelectedInfo7940F0 0x4ACD20: the selection holds first_id; callee(info, 0, first id) is cdecl; CLogic's
    record at +0x10, +0x14 and +0x18 is written"""
    m.u.mem_write(CIP_INSTANCE + 0x69, bytes([flag69]))
    buf = m.alloc(4)
    m.u.mem_write(buf, struct.pack('<H', first_id))
    m.w32(CIP_VECTOR + 4, buf)
    m.w32(CIP_VECTOR + 8, buf + 2)
    m.w32(CIP_VECTOR + 0xC, buf + 2)
    logic = m.alloc(0x40)
    m.u.mem_write(logic, bytes([0x2B] * 0x40))
    m.w32(CLOGIC_PTR, logic)
    cnt = m.alloc(4)
    rec = m.alloc(12)
    stub = m.alloc(64)
    m.u.mem_write(stub, b'\xFF\x05' + struct.pack('<I', cnt)
                  + b'\x8B\x44\x24\x04' + b'\xA3' + struct.pack('<I', rec)
                  + b'\x8B\x44\x24\x08' + b'\xA3' + struct.pack('<I', rec + 4)
                  + b'\x8B\x44\x24\x0C' + b'\xA3' + struct.pack('<I', rec + 8)
                  + b'\x31\xC0\xC3')
    redirect(m, callee, stub)
    try:
        eax = m.call(addr, CIP_INSTANCE, (0,), 4)
    except AssertionError as e:
        return ('exception', str(e)[:120])
    logic_bytes = bytearray(m.u.mem_read(logic, 0x40))
    logic_bytes[0x10:0x14] = b'\0\0\0\0'
    args = tuple(m.r32(rec + 4 * i) for i in range(3))
    return (eax & 0xFF, bytes(logic_bytes), m.r32(cnt), args)


def first_register_pair(case):
    addr, callee, flag69, first_id = case
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        pair.append(scenario_first_register(m, addr, callee, flag69, first_id))
    return pair


def cluster_cases():
    return [
        ('source', 0x004AB5E0, 0x004A18C0, 0x00794398, 0, 0x00C0FFEE),
        ('source', 0x004AB5E0, 0x004A18C0, 0x00794398, 1, 0x00000042),
        ('block', 0x004ACCB0, 0x00475090, 0x00794B58, 0, 0),
        ('block', 0x004ACCB0, 0x00475090, 0x00794B58, 1, 0),
        ('block', 0x004ACCE0, 0x004750B0, 0x007941A8, 0, 0),
        ('first', 0x004ACD20, 0x004268D0, 0, 0x0042),
        ('first', 0x004ACD20, 0x004268D0, 1, 0x0007),
        ('send', 0, 0),
        ('send', 0x00A32B00, 1),
    ]


def cluster_pair(case):
    kind = case[0]
    pair = []
    for dll in (False, True):
        m = Machine(dll)
        if kind == 'source':
            _, addr, callee, info, flag, dword = case
            pair.append(scenario_source_register(m, addr, callee, info, flag, dword))
        elif kind == 'first':
            _, addr, callee, flag, first_id = case
            pair.append(scenario_first_register(m, addr, callee, flag, first_id))
        elif kind == 'block':
            _, addr, callee, info, flag, _unused = case
            pair.append(scenario_register794b58(m, addr, callee, flag))
        else:
            _, engine, _unused = case
            engine_ptr = m.alloc(0x40) if engine else 0
            pair.append(scenario_send278(m, engine_ptr))
    return pair


def report(count, allok, stats):
    for key in sorted(stats):
        print(key % stats[key] if '%d' in key else '%s: %d times' % (key, stats[key]))
    print('%d scenarios' % count)
    print('ALL IDENTICAL' if allok else 'FAILURES')


def run_parallel():
    """Starts JOBS copies of this script, one share of the cases each, and sums their results."""
    cmd = [sys.executable, '-I', os.path.abspath(__file__), EXE, DLL, '-j', '1']
    workers = [subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True, creationflags=LOW_PRIORITY,
                                env=dict(os.environ, UNIT_DIFF_SHARD='%d/%d' % (k, JOBS))) for k in range(JOBS)]
    count, allok, stats = 0, True, collections.Counter()
    for worker in workers:
        out = worker.communicate()[0]
        finished = False
        for line in out.splitlines():
            if line.startswith('SHARD '):
                n, ok, s = json.loads(line[6:])
                count, allok, finished = count + n, allok and ok, True
                stats.update(s)
            else:
                print(line)
        if not finished:
            print('a worker stopped before its end (exit %s)' % worker.returncode)
            allok = False
    report(count, allok, stats)
    return 0 if allok else 1


def main():
    rnd = random.Random(1)
    allok = True
    count = 0
    for addr in (0x588820, 0x4036E0):
        for size in (0, 1, 4, 12, 100):
            for per in (0, 1, 16):
                for debug in (0, 1, 0x100):
                    if not mine():
                        continue
                    pair = [scenario_blockpool(Machine(r), addr, size, per, debug) for r in (False, True)]
                    allok &= compare('BlockPool %X size %d per %d debug %X' % (addr, size, per, debug), pair)
                    count += 1
    for trial in range(60):
        objs = []
        for _ in range(2):
            kind = rnd.choice([8, 8, 2, 4, 3])
            flag = rnd.choice([0, 0x2000000, 0x2000000 | 0x200, 0x600])
            typ = rnd.choice([0x20, 0x21, 0x22])
            pos = (rnd.randrange(0, 8) << 16) | rnd.randrange(0, 8)   # map coordinates inside the 8-wide grid
            pos2 = (rnd.randrange(0, 8) << 16) | rnd.randrange(0, 8)
            objs.append((kind, flag, typ, pos, pos2))
        slot_ret = rnd.choice([0, 1])
        grid_vals = [rnd.randrange(0, 4) for _ in range(8)]
        owners = [rnd.randrange(0, 1 << 32) for _ in range(8)]
        owners = [(o & 0xFFFF0000) | rnd.randrange(0, 4) for o in owners]
        if not mine():
            continue
        pair = [scenario_pair(Machine(r), 5, 9, objs, slot_ret, grid_vals, owners) for r in (False, True)]
        allok &= compare('ObjectPairOwner trial %d' % trial, pair)
        count += 1
    for index in range(len(FORWARDERS)):
        for trial in range(6):
            a, b = rnd.randrange(0, 1 << 32), rnd.randrange(0, 1 << 32)
            ident = rnd.choice([3, 7, 12])
            if not mine():
                continue
            pair = [scenario_forward(Machine(r), index, a, b, ident) for r in (False, True)]
            allok &= compare('forwarder %X trial %d' % (FORWARDERS[index], trial), [(p[0], p[1]) for p in pair])
            count += 1
    for trial in range(120):
        r = random.Random(1000 + trial)
        width = r.randrange(2, 7)
        scale = r.randrange(2, 5) << 17
        fields = (r.randrange(-3, 12) * (scale >> 16), r.randrange(-3, 12) * (scale >> 17), scale)
        grid_vals = [r.randrange(0, 64) for _ in range(12)]
        recs = [r.randrange(0, 6) if r.random() < 0.8 else 0 for _ in range(64)]
        owner_bytes = [r.randrange(0, 4) for _ in range(6)]
        player = r.randrange(0, 4)
        if not mine():
            continue
        pair = [scenario_cursor(Machine(x), fields, width, grid_vals, recs, owner_bytes, player) for x in (False, True)]
        if pair[0]:
            STATS['cursor trials that returned an object: %d of 120'] += 1
        allok &= compare('cursor owner 0x458000 trial %d' % trial, pair)
        count += 1
    for trial in range(120):
        r = random.Random(2000 + trial)
        self_ids = [r.randrange(0, 9) for _ in range(4)]
        objects = {}
        for oid in range(1, 9):
            nxt = r.choice([0] + list(range(oid + 1, 9)))   # strictly increasing chains: no cycles
            objects[oid] = (r.randrange(0, 0x10000), nxt)
        index = r.randrange(0, 4)
        if not mine():
            continue
        pair = [scenario_chain(Machine(x), self_ids, objects, index) for x in (False, True)]
        if pair[0]:
            STATS['chain trials with a nonzero sum: %d of 120'] += 1
        allok &= compare('chain sum 0x49A960 trial %d' % trial, pair)
        count += 1
    for trial in range(120):
        r = random.Random(3000 + trial)
        width = r.randrange(2, 7)
        scale = r.randrange(2, 5) << 17
        fields = (r.randrange(-3, 12) * (scale >> 16), r.randrange(-3, 12) * (scale >> 17), scale)
        grid_vals = [r.randrange(0, 64) for _ in range(12)]
        recs = [r.randrange(0, 6) if r.random() < 0.8 else 0 for _ in range(64)]
        player = r.randrange(0, 4)
        chain = {}
        for oid in range(1, 9):
            chain[oid] = (r.randrange(0, 0x10000), r.choice([0] + list(range(oid + 1, 9))))
        flag = r.choice([0, 1, 0x100])
        engine_mode = r.choice([0, 1, 2, 3])
        if not mine():
            continue
        pair = [scenario_command(Machine(x), fields, width, grid_vals, recs, player, trial, chain, flag, engine_mode, trial)
                for x in (False, True)]
        if pair[0][2]:
            STATS['command trials that sent an event: %d of 120'] += 1
        allok &= compare('command 0x457800 trial %d' % trial, pair)
        count += 1
    for trial in range(120):
        r = random.Random(4000 + trial)
        width = r.randrange(2, 7)
        scale = r.randrange(2, 5) << 17
        fields = (r.randrange(-3, 12) * (scale >> 16), r.randrange(-3, 12) * (scale >> 17), scale)
        grid_vals = [r.randrange(0, 64) for _ in range(12)]
        recs = [r.randrange(0, 6) if r.random() < 0.8 else 0 for _ in range(64)]
        player = r.randrange(0, 4)
        chain = {}
        for oid in range(1, 9):
            chain[oid] = (r.randrange(0, 0x10000), r.choice([0] + list(range(oid + 1, 9))))
        flag = r.choice([0, 1, 0x100])
        engine_mode = r.choice([0, 1, 2, 3])
        c_value = r.randrange(0, 4)
        if not mine():
            continue
        pair = [scenario_command(Machine(x), fields, width, grid_vals, recs, player, trial, chain, flag, engine_mode, trial,
                                 target=0x457620, size=0xA0, c_value=c_value) for x in (False, True)]
        if pair[0][2]:
            STATS['settler command trials that sent an event: %d of 120'] += 1
        allok &= compare('settler command 0x457620 trial %d' % trial, pair)
        count += 1
    for key in list(range(0, 0x60)) + [0x30, 0x32, 0x31, 0x2E, 0x2F, 0xFFFF]:
        if not mine():
            continue
        pair = [scenario_lookup(Machine(x), key, key) for x in (False, True)]
        if pair[0]:
            STATS['lookup keys with a nonzero value: %d'] += 1
        allok &= compare('lookup 0x49BEB0 key %X' % key, pair)
        count += 1
    for trial in range(400):
        setup = make_site_setup(random.Random(5000 + trial))
        if not mine():
            continue
        pair = scenario_site_pair(setup)
        STATS['site search returned %s (exe run)' % pair[0][0]] += 1
        allok &= compare('site search 0x427610 trial %d' % trial, pair)
        count += 1
    for trial in range(300):
        if not mine():
            continue
        flags, pair = fp_trial(7000 + trial)
        key = pair[0][0] if pair[0][0] == 'exception' else 'return %d' % pair[0][0]
        STATS['FindPath outcome %s (exe run)' % key] += 1
        allok &= compare('FindPath 0x518730 trial %d flags %X' % (trial, flags), pair)
    for i, case in enumerate(removeid_cases()):
        if not mine():
            continue
        allok &= compare('RemoveId 0x4AF230 case %d %r' % (i, case[2]), removeid_pair(case))
    for i, case in enumerate(clearids_cases()):
        if not mine():
            continue
        allok &= compare('ClearIds 0x4B0240 case %d ids %r' % (i, case[0]), clearids_pair(case))
    for case in small_member_cases():
        if not mine():
            continue
        allok &= compare('small member 0x%06X mode %d flag69 %d' % (case[0], case[1], case[2]), small_member_pair(case))
    for value, lo, hi in clamp_cases():
        if not mine():
            continue
        pair = []
        for dll in (False, True):
            pair.append(scenario_clamp(Machine(dll), value, lo, hi))
        allok &= compare('ClampToRange 0x4AFE70 value %d lo %d hi %d' % (value, lo, hi), pair)
    for index, value in record_kind_cases():
        if not mine():
            continue
        pair = [scenario_record_kind(Machine(dll), index, value) for dll in (False, True)]
        allok &= compare('RecordKindIsSeven 0x4262C0 index %d value %d' % (index, value), pair)
    for i, case in enumerate(reset_member_cases()):
        if not mine():
            continue
        allok &= compare('reset member 0x%06X case %d ids %r' % (case[0], i, case[1]), reset_member_pair(case))
    for i, case in enumerate(send_cases()):
        if not mine():
            continue
        allok &= compare('send member 0x%06X case %d' % (case[0], i), send_pair(case))
    for i, case in enumerate(table_member_cases()):
        if not mine():
            continue
        allok &= compare('table member 0x%06X case %d' % (case[0], i), table_member_pair(case))
    for i, case in enumerate(register_cases()):
        if not mine():
            continue
        allok &= compare('register member 0x%06X callee 0x%06X flag69 %d' % (case[0], case[1], case[3]), register_pair(case))
    for i, case in enumerate(cluster_cases()):
        if not mine():
            continue
        allok &= compare('cluster member %s case %d' % (case[0], i), cluster_pair(case))
    if mine():
        budget_port = fp_port_budget_address()
        for i, row in enumerate(fp_budget_chains(budget_port, 40)):
            allok &= compare('budget callback 0x519160 chain %d' % i, row)
    if SHARD:
        print('SHARD ' + json.dumps([count, allok, STATS]))
    else:
        report(count, allok, STATS)
    return 0 if allok else 1


if __name__ == '__main__':
    sys.exit(run_parallel() if JOBS > 1 and not SHARD else main())
