# usage: python -I tools\test\emu\priority_selftest.py [S4_Main.exe] [build\S4Rebuild-checks.exe] [-j workers]
# Differential selftest of the rebuilt CBuildingSupplyPriority code (with its std::map helpers), of the priority
# functions of CEcoSector and of
# CGoodTransportPriority. Needs pefile and unicorn.
#
# The exe and the built DLL are mapped into a CPU emulator (no game is started). Every scenario runs twice: once on the
# untouched exe and once with the DLL's hooks for these functions patched in, as the launcher does. Compared:
#   - the resulting maps: keys, values, tree shape and node colours
#   - the bytes of a CGoodTransportPriority, including the ones the code must not touch
#   - the return values of the helpers
#   - the number of live heap blocks and the reference counts of the two shared nil nodes
# Every call is also checked for a balanced stack and preserved ebx/esi/edi/ebp, and every free for a live block.
# The priority globals are filled with their own address, so a value read from the wrong global shows up.
# Exit code 0: all scenarios identical.
import collections, os, random, struct, sys
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(os.path.dirname(here)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import parallel                             # takes -j out of sys.argv
from rebuilt_entries import rebuilt_entries
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, '..', '..', 'S4_Main.exe')
DLL = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, 'build', 'S4Rebuild-checks.exe')

exe, dll = pefile.PE(EXE), pefile.PE(DLL)
eimg, dimg = bytes(exe.get_memory_mapped_image()), bytes(dll.get_memory_mapped_image())
EBASE, DBASE = exe.OPTIONAL_HEADER.ImageBase, dll.OPTIONAL_HEADER.ImageBase

FUNCS = {
    0x4887F0: 'CBuildingSupplyPriority::BuildingsSuppliedWith',
    0x4888D0: 'CBuildingSupplyPriority::CountBuildingsSuppliedWith',
    0x488990: 'CBuildingSupplyPriority::SetPriorities',
    0x488A60: 'CBuildingSupplyPriority::ChangePriority',
    0x49CC40: 'CEcoSector::GetSupplyPriorities',
    0x49CC70: 'CEcoSector::SetSupplyPriorities',
    0x49CC90: 'CEcoSector::ChangeSupplyPriority',
    0x49CCB0: 'CEcoSector::GetTransportPriorities',
    0x49CCE0: 'CEcoSector::ChangeTransportPriority',
    0x488090: 'CBuildingSupplyPriority::Construct',
    0x488B30: 'CBuildingSupplyPriority::InitCommon',
    0x4892A0: 'CBuildingSupplyPriority::InitRomans',
    0x489970: 'CBuildingSupplyPriority::InitVikings',
    0x48A290: 'CBuildingSupplyPriority::InitMayans',
    0x48AAF0: 'CBuildingSupplyPriority::InitTrojans',
    0x48C370: 'CSupplyKindTable::At',
    0x48C520: 'CSupplyKindMap::ConstructUnique',
    0x48C5D0: 'CSupplyKindMap::At',
    0x48C6F0: 'CSupplyKindMap::Destroy',
    0x48C8C0: 'CSupplyKindTable::Insert',
    0x48C9C0: 'SupplyKindTableEntry::Construct',
    0x48CB60: 'CSupplyKindMap::Insert',
    0x48CC50: 'CSupplyKindMap::Construct',
    0x48CC80: 'CSupplyKindMap::Assign',
    0x48CEE0: 'SupplyKindEntry::Construct',
    0x4A5900: 'CGoodTransportPriority::StampValue',
    0x4A5910: 'CGoodTransportPriority::GoodsByPriority',
    0x4A5990: 'CGoodTransportPriority::ChangePriority',
    0x4A5A60: 'CGoodTransportPriority::Construct',
    0x4A5AE0: 'CGoodTransportPriority::FillRomans',
    0x4A5C20: 'CGoodTransportPriority::FillVikings',
    0x4A5D70: 'CGoodTransportPriority::FillMayans',
    0x4A5ED0: 'CGoodTransportPriority::FillTrojans',
}


def read_hooks():
    """original address -> rebuilt address, from kHooks in the DLL (located as tools/checkrets.py does)"""
    pos = dimg.find(struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]))
    assert pos >= 0, 'hook table not found'
    out = {}
    while True:
        orig, = struct.unpack_from('<I', dimg, pos)
        rebuilt, = struct.unpack_from('<I', dimg, pos + 12)
        if not 0x401000 <= orig < 0x5C0000 or not DBASE < rebuilt < DBASE + len(dimg):
            return out
        ALL_HOOKS[orig] = rebuilt
        if orig in FUNCS:
            assert dimg[pos + 4:pos + 9] == eimg[orig - EBASE:orig - EBASE + 5], 'wrong expected bytes for %X' % orig
            out[orig] = rebuilt
        pos += 24


ALL_HOOKS = {}                  # every kHooks entry, filled by read_hooks
HOOKS = read_hooks()
HEAP, STACK, STUB, SCRATCH = 0x20000000, 0x30000000, 0x40000000, 0x50000000
NEW, DELETE = 0x5B0242, 0x5AFEF6
RET = STUB + 0xF00
NIL_TABLE, REFS_TABLE, NIL_MAP, REFS_MAP = 0x77985C, 0x779858, 0x779864, 0x779860


class Machine:
    def __init__(self, rebuilt):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        page = lambda n: (n + 0xFFF) & ~0xFFF
        u.mem_map(0, 0x1000)  # fs:[0], the SEH chain of the original code
        u.mem_map(EBASE, page(len(eimg)))
        u.mem_write(EBASE, eimg)
        u.mem_map(DBASE, page(len(dimg)))
        u.mem_write(DBASE, dimg)
        for base, size in ((HEAP, 0x2000000), (STACK, 0x100000), (STUB, 0x1000), (SCRATCH, 0x10000)):
            u.mem_map(base, size)
        self.next, self.live, self.error = HEAP, {}, None
        self.scratch = SCRATCH
        self.refreshes = 0
        for at in [0x56CBB0] + rebuilt_entries(ALL_HOOKS, dimg, DBASE, 0x56CBB0):  # rebuilt code calls its copy directly
            u.hook_add(UC_HOOK_CODE, self.on_refresh, begin=at, end=at)
        for a in range(0x7793E0, 0x779880, 4):
            self.w32(a, a)
        for a in range(0x7937D0, 0x793F20, 4):  # the TransportPriority variables
            self.w32(a, a)
        for a in (NIL_TABLE, REFS_TABLE, NIL_MAP, REFS_MAP):
            self.w32(a, 0)
        u.mem_write(STUB, b'\x89\xC8\xC3')  # _Lockit ctor and dtor: mov eax, ecx; ret
        self.w32(0x5C1538, STUB)
        self.w32(0x5C1534, STUB)
        u.hook_add(UC_HOOK_CODE, self.on_new, begin=NEW, end=NEW)
        u.hook_add(UC_HOOK_CODE, self.on_delete, begin=DELETE, end=DELETE)
        if rebuilt:
            for orig, target in HOOKS.items():
                u.mem_write(orig, b'\xE9' + struct.pack('<i', target - orig - 5))

    def r32(self, a):
        return struct.unpack('<I', self.u.mem_read(a, 4))[0]

    def w32(self, a, v):
        self.u.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def arg(self, i):
        return self.r32(self.u.reg_read(X.UC_X86_REG_ESP) + 4 + 4 * i)

    def ret(self, eax):
        esp = self.u.reg_read(X.UC_X86_REG_ESP)
        self.u.reg_write(X.UC_X86_REG_EAX, eax)
        self.u.reg_write(X.UC_X86_REG_EIP, self.r32(esp))
        self.u.reg_write(X.UC_X86_REG_ESP, esp + 4)

    def on_new(self, u, address, size, _):
        n, p = self.arg(0), self.next
        self.next += (n + 31) & ~15
        u.mem_write(p, b'\xCD' * n)
        self.live[p] = n
        self.ret(p)

    def on_delete(self, u, address, size, _):
        p = self.arg(0)
        if p and self.live.pop(p, None) is None:
            self.error = 'free of %08X, which is not a live block' % p
            u.emu_stop()
        self.ret(0)

    def on_refresh(self, u, address, size, _):
        """0x56CBB0 stays original and returns early here, so only the number of calls shows whether it was made"""
        self.refreshes += 1
        self.ret(0)

    def call(self, addr, this, *args):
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
            u.emu_start(addr, RET, count=50_000_000)
        except UcError as e:
            raise AssertionError('%s: %s at eip %08X' % (FUNCS[addr], e, u.reg_read(X.UC_X86_REG_EIP)))
        assert not self.error, '%s: %s' % (FUNCS[addr], self.error)
        assert u.reg_read(X.UC_X86_REG_EIP) == RET, '%s did not return' % FUNCS[addr]
        assert u.reg_read(X.UC_X86_REG_ESP) == top, '%s left the stack unbalanced' % FUNCS[addr]
        for r, v in saved.items():
            assert u.reg_read(r) == v, '%s clobbered a callee-saved register' % FUNCS[addr]
        return u.reg_read(X.UC_X86_REG_EAX)

    def buf(self, *dwords, size=None):
        a = self.scratch
        data = struct.pack('<%dI' % len(dwords), *[d & 0xFFFFFFFF for d in dwords])
        self.u.mem_write(a, data)
        self.scratch += (max(size or 0, len(data)) + 15) & ~15
        assert self.scratch < SCRATCH + 0x10000
        return a

    def tree(self, obj, nil, color_at, value):
        """(size, nested nodes) of the tree at obj; a node is (color, key, value, left, right)"""
        head = self.r32(obj + 4)
        count = 0

        def node(n, parent):
            nonlocal count
            if n == self.r32(nil):
                return None
            assert self.r32(n + 4) == parent, 'broken parent link'
            count += 1
            return (self.r32(n + color_at), self.r32(n + 0xC), value(n + 0x10), node(self.r32(n), n), node(self.r32(n + 8), n))

        root = self.r32(head + 4)
        t = node(root, head)
        assert count == self.r32(obj + 0xC), 'size field does not match the tree'
        lo = hi = root
        if t is None:
            lo = hi = head
        else:
            while self.r32(lo) != self.r32(nil):
                lo = self.r32(lo)
            while self.r32(hi + 8) != self.r32(nil):
                hi = self.r32(hi + 8)
        assert (self.r32(head), self.r32(head + 8)) == (lo, hi), 'header does not point at first / last'
        return t

    def kind_map(self, obj):
        return self.tree(obj, NIL_MAP, 0x14, self.r32)

    def table(self, obj):
        return self.tree(obj, NIL_TABLE, 0x20, self.kind_map)

    def counters(self):
        return (len(self.live), self.r32(REFS_TABLE), self.r32(REFS_MAP))


def tribes(m):
    """the constructor with every tribe, and one value past the jump table"""
    out = []
    for tribe in range(6):
        m.scratch = SCRATCH
        obj = m.buf(size=0x20)
        assert m.call(0x488090, obj, tribe) == obj
        out.append((tribe, m.r32(obj), bytes(m.u.mem_read(obj + 4, 2)), m.table(obj + 4), m.counters()))
    return out


def helpers(m, seed):
    """random calls of the map helpers on four maps (the last one a multimap) and a table"""
    rng = random.Random(seed)
    m.scratch = SCRATCH
    obj = m.buf(size=0x20)
    m.call(0x488090, obj, 3)  # DarkTribe: no initializer, an empty table
    table = obj + 4
    zero = m.buf(0)
    maps = [m.buf(size=0x10) for _ in range(4)]
    for i, p in enumerate(maps):
        if i & 1:
            assert m.call(0x48C520, p, zero, zero) == p
        else:
            assert m.call(0x48CC50, p, zero, int(i == 2), zero) == p
    base = m.scratch
    log = []
    for step in range(500):
        m.scratch = base
        op = rng.randrange(6)
        i, j = rng.randrange(4), rng.randrange(4)
        key = m.buf(rng.randrange(-8, 40))
        val = m.buf(rng.randrange(1000))
        if op == 0:
            e = m.buf(size=8)
            assert m.call(0x48CEE0, e, key, val) == e
            res = m.buf(size=8)
            assert m.call(0x48CB60, maps[i], res, e) == res
            node = m.r32(res)
            r = ('insert', m.r32(node + 0xC), m.r32(node + 0x10), m.u.mem_read(res + 4, 1)[0])
        elif op == 1:
            p = m.call(0x48C5D0, maps[i], key)
            r = ('at', m.r32(p))
            m.w32(p, m.r32(val))
        elif op == 2:
            assert m.call(0x48CC80, maps[i], maps[j]) == maps[i]
            r = ('assign', i, j)
        elif op == 3:
            pair = m.buf(size=0x14)
            assert m.call(0x48C9C0, pair, key, maps[i]) == pair
            res = m.buf(size=8)
            assert m.call(0x48C8C0, table, res, pair) == res
            r = ('table insert', m.r32(m.r32(res) + 0xC), m.u.mem_read(res + 4, 1)[0], m.kind_map(pair + 4))
            m.call(0x48C6F0, pair + 4)
        elif op == 4:
            p = m.call(0x48C370, table, key)
            r = ('table at', m.kind_map(p))
            assert m.call(0x48CC80, p, maps[i]) == p
        else:
            m.call(0x48C6F0, maps[i])
            if i == 2:
                assert m.call(0x48CC50, maps[i], zero, 1, zero) == maps[i]
            else:
                assert m.call(0x48C520, maps[i], zero, zero) == maps[i]
            r = ('recreate', i)
        log.append((step, r, [m.kind_map(p) for p in maps], m.table(table), m.counters()))
    return log


def last_reference(m):
    """one map alone: destroying it drops the last reference, which frees the shared nil node; then again from nothing"""
    out = []
    for round_ in range(2):
        m.scratch = SCRATCH
        zero, p = m.buf(0), m.buf(size=0x10)
        assert m.call(0x48C520, p, zero, zero) == p
        for k in (5, 2, 9, 7, 1):
            m.w32(m.call(0x48C5D0, p, m.buf(k)), k * 10)
        before = (m.kind_map(p), m.counters(), m.r32(NIL_MAP) != 0)
        m.call(0x48C6F0, p)
        after = (m.counters(), m.r32(NIL_MAP))
        assert after == ((0, 0, 0), 0), 'the last Destroy left %r' % (after,)
        out.append((round_, before, after))
    return out


def transport(m):
    """the constructor with every tribe (only the low byte of the argument counts) and the four fillers on their own"""
    out = []

    def fresh():
        m.scratch = SCRATCH
        obj = m.buf(size=0x80)
        m.u.mem_write(obj, b'\xA5' * 0x80)
        return obj

    for arg in (0, 1, 2, 3, 4, 5, 0xFF, 0xDEADBE00, 0xDEADBE01, 0xDEADBE02, 0xDEADBE04):
        obj = fresh()
        assert m.call(0x4A5A60, obj, arg) == obj
        out.append((arg, bytes(m.u.mem_read(obj, 0x80))))
    for fn in (0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0):
        obj = fresh()
        m.call(fn, obj)
        out.append((fn, bytes(m.u.mem_read(obj, 0x80))))
    return out


def transport_members(m, seed):
    """StampValue, the listing by priority and the priority changes, on random tables with ties, zeros and 0xFFFF"""
    rng = random.Random(seed)
    m.scratch = SCRATCH
    obj, out = m.buf(size=0x80), m.buf(size=0x100)
    m.w32(0x650224, 0x1234ABCD + seed)
    log = [('stamp value', m.call(0x4A5900, obj))]
    for step in range(400):
        if step % 20 == 0:
            values = rng.choice((
                lambda: rng.randrange(0, 6),
                lambda: rng.randrange(0, 45),
                lambda: rng.choice((0, 1, 2, 0xFFFE, 0xFFFF, rng.randrange(0x10000))),
            ))
            data = bytearray(b'\xA5' * 0x80)
            struct.pack_into('<43H', data, 4, *[values() for _ in range(43)])
            struct.pack_into('<i', data, 0x5C, rng.choice((-1, 0, 1, 28, 30, 43, rng.randrange(44))))
            m.u.mem_write(obj, bytes(data))
        if rng.randrange(3) == 0:
            m.u.mem_write(out, b'\x5A' * 0x100)
            r = ('list', m.call(0x4A5910, obj, out), bytes(m.u.mem_read(out, 0x100)))
        else:
            good = rng.choice((-2, -1, 0, 43, 44, rng.randrange(1, 43), rng.randrange(1, 43), rng.randrange(1, 43)))
            change = rng.choice((0, 100, -1, 1, -2, 2, rng.randrange(-50, 50), 0x10000, -0x10000))
            m.call(0x4A5990, obj, good & 0xFFFFFFFF, change & 0xFFFFFFFF)
            r = ('change', good, change)
        log.append((step, r, bytes(m.u.mem_read(obj, 0x80))))
    return log


def sector_members(m, tribe):
    """the priority functions of CEcoSector and, through them, of its two sub-objects, on the tables of one tribe"""
    rng = random.Random(100 + tribe)
    m.scratch = SCRATCH
    sector, record = m.buf(size=0x2B0), m.buf(size=0x400)
    table = sector + 0x230
    assert m.call(0x488090, sector + 0x22C, tribe) == sector + 0x22C
    assert m.call(0x4A5A60, sector + 0x240, tribe) == sector + 0x240
    m.u.mem_write(sector + 0x244, struct.pack('<43H', 0, *rng.sample(range(1, 43), 42)))
    m.w32(sector + 0x29C, 30)
    buildings = []

    def keys(node):
        if node:
            keys(node[3]); buildings.append(node[1]); keys(node[4])

    keys(m.table(table))
    log = [('start', m.table(table), m.counters())]
    for step in range(600):
        op = rng.randrange(8)
        good = rng.randrange(0, 44)
        m.u.mem_write(record, b'\x5A' * 0x400)
        m.w32(record + 0x3C, good)
        arg = record if rng.randrange(8) else 0
        if op == 0:
            m.call(0x49CC40, sector, arg)
            r = ('get supply', good, arg != 0)
        elif op == 1:
            for k in range(100):
                if 0x10 + 8 * k + 4 != 0x3C:
                    m.w32(record + 0x10 + 8 * k + 4, rng.randrange(-200, 300))
            m.call(0x49CC70, sector, arg)
            r = ('set supply', good, arg != 0)
        elif op in (2, 3, 4):
            building = rng.choice(buildings + [0, 999, -1]) if buildings else rng.randrange(80)
            change = rng.choice((0, 1, -1, 5, -5, 99, 100, 101, -100, -101, 127, -128, 128, -129, 255, 300, 0x12345680,
                                 rng.randrange(-120, 120)))
            m.call(0x49CC90, sector, good, building & 0xFFFFFFFF, change & 0xFFFFFFFF)
            r = ('change supply', good, building, change)
        elif op == 5:
            r = ('count supplied', good, m.call(0x4888D0, sector + 0x22C, good))
        elif op == 6:
            m.call(0x49CCB0, sector, arg)
            r = ('get transport', arg != 0)
        else:
            change = rng.choice((0, 100, -1, 1, -3, 4))
            m.call(0x49CCE0, sector, good, change & 0xFFFFFFFF)
            r = ('change transport', good, change, m.refreshes)
        log.append((step, r, bytes(m.u.mem_read(record, 0x400)), m.table(table),
                    bytes(m.u.mem_read(sector + 0x240, 0x64)), m.counters(), m.refreshes))
    assert m.refreshes > 0
    return log


def first_difference(a, b, path='result'):
    if type(a) == type(b) and isinstance(a, (tuple, list)) and len(a) == len(b):
        for i, (x, y) in enumerate(zip(a, b)):
            if x != y:
                return first_difference(x, y, '%s[%d]' % (path, i))
    show = lambda v: hex(v) if isinstance(v, int) else repr(v)[:300]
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
    for a, b in zip(want, got):
        if a != b:
            print('FAIL  %s\n%s' % (name, first_difference(a, b)))
            return False
    print('ok    %s' % name)
    return len(want) == len(got)


def report(counts, ok):
    print('%d of %d functions hooked in this DLL' % (len(HOOKS), len(FUNCS)))
    for a in sorted(set(FUNCS) - set(HOOKS)):
        print('      not hooked, runs original: %06X %s' % (a, FUNCS[a]))


def main():
    ok = compare('constructor, all tribes', tribes)
    ok &= compare('last reference to the nil node', last_reference)
    ok &= compare('transport priority, constructor and fillers', transport)
    for seed in range(8):
        ok &= compare('transport priority members, seed %d' % seed, lambda m, s=seed: transport_members(m, s))
    for seed in range(8):
        ok &= compare('map helpers, seed %d' % seed, lambda m, s=seed: helpers(m, s))
    for tribe in range(5):
        ok &= compare('sector priority members, tribe %d' % tribe, lambda m, t=tribe: sector_members(m, t))
    return collections.Counter(), bool(ok)


parallel.run(main, report)
