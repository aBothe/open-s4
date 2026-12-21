# usage: python -I tools\test\unit_diff.py [S4_Main.exe] [build\S4Rebuild.dll]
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
import random, struct, sys, os
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(here))
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, '..', '..', 'S4_Main.exe')
DLL = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, 'build', 'S4Rebuild.dll')

exe, dll = pefile.PE(EXE), pefile.PE(DLL)
eimg, dimg = bytes(exe.get_memory_mapped_image()), bytes(dll.get_memory_mapped_image())
EBASE, DBASE = exe.OPTIONAL_HEADER.ImageBase, dll.OPTIONAL_HEADER.ImageBase

FORWARDERS = [0x4268D0, 0x4268F0, 0x426910, 0x426930, 0x426950, 0x426970]
TARGETS = [0x41E0B0, 0x436E20, 0x436FF0, 0x43D720, 0x43D5E0, 0x43A630]
WANTED = {0x588820, 0x4036E0, 0x43CB10, 0x458000, 0x49A960, 0x457800, 0x457620, 0x49BEB0} | set(FORWARDERS)


def read_hooks():
    """original address -> rebuilt address for the wanted hooks (kHooks, located as tools/checkrets.py does)"""
    pos = dimg.find(struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]))
    assert pos >= 0, 'hook table not found'
    out = {}
    while True:
        orig, = struct.unpack_from('<I', dimg, pos)
        rebuilt, = struct.unpack_from('<I', dimg, pos + 12)
        if not 0x401000 <= orig < 0x5C0000 or not DBASE < rebuilt < DBASE + len(dimg):
            return out
        if orig in WANTED:
            out[orig] = rebuilt
        pos += 24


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


def main():
    rnd = random.Random(1)
    allok = True
    count = 0
    for addr in (0x588820, 0x4036E0):
        for size in (0, 1, 4, 12, 100):
            for per in (0, 1, 16):
                for debug in (0, 1, 0x100):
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
        pair = [scenario_pair(Machine(r), 5, 9, objs, slot_ret, grid_vals, owners) for r in (False, True)]
        allok &= compare('ObjectPairOwner trial %d' % trial, pair)
        count += 1
    for index in range(len(FORWARDERS)):
        for trial in range(6):
            a, b = rnd.randrange(0, 1 << 32), rnd.randrange(0, 1 << 32)
            ident = rnd.choice([3, 7, 12])
            pair = [scenario_forward(Machine(r), index, a, b, ident) for r in (False, True)]
            allok &= compare('forwarder %X trial %d' % (FORWARDERS[index], trial), [(p[0], p[1]) for p in pair])
            count += 1
    cursor_hits = 0
    for trial in range(120):
        r = random.Random(1000 + trial)
        width = r.randrange(2, 7)
        scale = r.randrange(2, 5) << 17
        fields = (r.randrange(-3, 12) * (scale >> 16), r.randrange(-3, 12) * (scale >> 17), scale)
        grid_vals = [r.randrange(0, 64) for _ in range(12)]
        recs = [r.randrange(0, 6) if r.random() < 0.8 else 0 for _ in range(64)]
        owner_bytes = [r.randrange(0, 4) for _ in range(6)]
        player = r.randrange(0, 4)
        pair = [scenario_cursor(Machine(x), fields, width, grid_vals, recs, owner_bytes, player) for x in (False, True)]
        if pair[0]:
            cursor_hits += 1
        allok &= compare('cursor owner 0x458000 trial %d' % trial, pair)
        count += 1
    print('cursor trials that returned an object: %d of 120' % cursor_hits)
    chain_hits = 0
    for trial in range(120):
        r = random.Random(2000 + trial)
        self_ids = [r.randrange(0, 9) for _ in range(4)]
        objects = {}
        for oid in range(1, 9):
            nxt = r.choice([0] + list(range(oid + 1, 9)))   # strictly increasing chains: no cycles
            objects[oid] = (r.randrange(0, 0x10000), nxt)
        index = r.randrange(0, 4)
        pair = [scenario_chain(Machine(x), self_ids, objects, index) for x in (False, True)]
        if pair[0]:
            chain_hits += 1
        allok &= compare('chain sum 0x49A960 trial %d' % trial, pair)
        count += 1
    print('chain trials with a nonzero sum: %d of 120' % chain_hits)
    cmd_sent = 0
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
        pair = [scenario_command(Machine(x), fields, width, grid_vals, recs, player, trial, chain, flag, engine_mode, trial)
                for x in (False, True)]
        if pair[0][2]:
            cmd_sent += 1
        allok &= compare('command 0x457800 trial %d' % trial, pair)
        count += 1
    print('command trials that sent an event: %d of 120' % cmd_sent)
    settler_hits = 0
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
        pair = [scenario_command(Machine(x), fields, width, grid_vals, recs, player, trial, chain, flag, engine_mode, trial,
                                 target=0x457620, size=0xA0, c_value=c_value) for x in (False, True)]
        if pair[0][2]:
            settler_hits += 1
        allok &= compare('settler command 0x457620 trial %d' % trial, pair)
        count += 1
    print('settler command trials that sent an event: %d of 120' % settler_hits)
    lookup_hits = 0
    for key in list(range(0, 0x60)) + [0x30, 0x32, 0x31, 0x2E, 0x2F, 0xFFFF]:
        pair = [scenario_lookup(Machine(x), key, key) for x in (False, True)]
        if pair[0]:
            lookup_hits += 1
        allok &= compare('lookup 0x49BEB0 key %X' % key, pair)
        count += 1
    print('lookup keys with a nonzero value: %d' % lookup_hits)
    print('%d scenarios' % count)
    print('ALL IDENTICAL' if allok else 'FAILURES')
    return 0 if allok else 1


if __name__ == '__main__':
    sys.exit(main())
