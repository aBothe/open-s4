# usage: python -I tools\test\emu\dump_diff.py [S4_Main.exe] [build\S4Rebuild-checks.exe] [-j workers]
# Differential test of the rebuilt debug dumps (vtable slot 1) in a CPU emulator (no game is started; needs pefile and unicorn).
# Each dump runs on a fake object with random field values, once as the original and once with its kHooks entry patched in.
# The MSVCP60 stream operators of the import table are recorders, so the two runs are compared as lists of written values.
# Virtual calls on the fake objects are recorded too (slot number, object, first argument).
# A dump is only reached when the game writes a debug dump, so the game tests do not run these functions.
import collections
import os
import random
import struct
import sys

import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(os.path.dirname(here)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import parallel                             # takes -j out of sys.argv
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, '..', '..', 'S4_Main.exe')
DLL = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, 'build', 'S4Rebuild-checks.exe')

exe, dll = pefile.PE(EXE), pefile.PE(DLL)
eimg, dimg = bytes(exe.get_memory_mapped_image()), bytes(dll.get_memory_mapped_image())
EBASE, DBASE = exe.OPTIONAL_HEADER.ImageBase, dll.OPTIONAL_HEADER.ImageBase

HEAP, STACK, STUB = 0x20000000, 0x30000000, 0x40000000
RET = STUB + 0xF00
VSTUB = STUB + 0x100   # one byte per virtual slot
ISTUB = STUB + 0x800   # one byte per stream import
STREAM = HEAP + 0x40     # the stream object: a vbtable pointer and its ios part
OBJECT_TABLE = 0x738A4C
OBJECT_SIZE = 0x400
TRIALS = 20


def stream_imports():
    """IAT address -> (kind, name) for the MSVCP60 ostream operators and put"""
    out = {}
    for entry in exe.DIRECTORY_ENTRY_IMPORT:
        if not entry.dll.lower().startswith(b'msvcp60'):
            continue
        for imp in entry.imports:
            name = (imp.name or b'').decode()
            if name.startswith('??6std@@YA'):
                out[imp.address] = ('free', name)
            elif name.startswith('??6?$basic_ostream') or name.startswith('?put@?$basic_ostream'):
                out[imp.address] = ('member', name)
    return out


IMPORTS = stream_imports()
FPCLASS_IAT, ISPRINT_IAT = 0x5C178C, 0x5C1740   # MSVCRT _fpclass and isprint
CSTUB = STUB + 0xC00


def read_hooks():
    pos = dimg.find(struct.pack('<I', 0x582800) + bytes([0x55, 0x8B, 0xEC, 0x6A, 0xFF]))
    assert pos >= 0, 'hook table not found'
    out = {}
    while True:
        orig, = struct.unpack_from('<I', dimg, pos)
        rebuilt, = struct.unpack_from('<I', dimg, pos + 12)
        if not 0x401000 <= orig < 0x5C0000 or not DBASE < rebuilt < DBASE + len(dimg):
            return out
        out[orig] = rebuilt
        pos += 24


HOOKS = read_hooks()


class Fault(Exception):
    pass


class Machine:
    def __init__(self, patched):
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        page = lambda n: (n + 0xFFF) & ~0xFFF
        u.mem_map(EBASE, page(len(eimg)))
        u.mem_write(EBASE, eimg)
        u.mem_map(DBASE, page(len(dimg)))
        u.mem_write(DBASE, dimg)
        for base, size in ((HEAP, 0x100000), (STACK, 0x100000), (STUB, 0x1000), (0, 0x1000)):    # page 0: fs:[0]
            u.mem_map(base, size)
        self.next = HEAP + 0x100
        self.w32(FPCLASS_IAT, CSTUB)
        self.w32(ISPRINT_IAT, CSTUB + 1)
        self.w32(STREAM, STREAM + 0x80)          # vbptr
        self.w32(STREAM + 0x84, 8)               # displacement of the ios part
        self.log = []
        for i, iat in enumerate(IMPORTS):
            self.w32(iat, ISTUB + i)
        self.iats = list(IMPORTS)
        u.hook_add(UC_HOOK_CODE, self.on_stub, begin=VSTUB, end=CSTUB + 1)
        if patched is not None:
            u.mem_write(patched, b'\xE9' + struct.pack('<i', HOOKS[patched] - patched - 5))
        self.vtable = self.alloc(0x200)
        for slot in range(0x80):
            self.w32(self.vtable + 4 * slot, VSTUB + slot)
        self.walker_vtable = self.alloc(4)
        self.w32(self.walker_vtable, VSTUB + 0x80)

    def on_stub(self, u, address, size, data):
        esp = u.reg_read(X.UC_X86_REG_ESP)
        ecx = u.reg_read(X.UC_X86_REG_ECX)
        ret, a1, a2 = struct.unpack('<III', u.mem_read(esp, 12))
        if address >= CSTUB:
            pops = 0
            if address == CSTUB:
                value = struct.unpack('<d', u.mem_read(esp + 4, 8))[0]
                result = 2 if value != value else 0x200 if value == float('inf') else 4 if value == float('-inf') else 0x100
            else:
                result = 1 if 0x20 <= (a1 & 0xFF) < 0x7F else 0
        elif address >= ISTUB:
            kind, name = IMPORTS[self.iats[address - ISTUB]]
            stream, value = (a1, a2) if kind == 'free' else (ecx, a1)
            if '_N@' in name:                                             # bool: the low byte, written as 0 or 1
                value = 1 if value & 0xFF else 0
            elif name.endswith('D@Z'):                                    # char: the low byte counts
                value &= 0xFF
            elif name.endswith('F@Z') or name.endswith('G@Z'):            # short and unsigned short
                value &= 0xFFFF
            # unsigned long and long write the same text as unsigned and int
            self.log.append((name[-12:].replace('@K@Z', '@I@Z').replace('@J@Z', '@H@Z'), value, stream == STREAM))
            pops, result = (0, stream) if kind == 'free' else (4, stream)
        else:
            slot = address - VSTUB
            pops = 0 if slot == 0 else 4   # slot 0 takes no argument, except on a walker (slot 0x80)
            if slot == 0x80:
                pops = 4
            self.log.append(('slot', slot, ecx, a1 if pops else 0))
            result = 0x1111
        u.reg_write(X.UC_X86_REG_EAX, result)
        u.reg_write(X.UC_X86_REG_ESP, esp + 4 + pops)
        u.reg_write(X.UC_X86_REG_EIP, ret)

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
            self.u.mem_write(a, bytes(rng.getrandbits(8) for _ in range(n)))
        return a

    def vector(self, at, elem, count, rng):
        """msvc6 vector: first at +at, last at +at+4"""
        data = self.alloc(max(1, elem * count), rng)
        self.w32(at, data)
        self.w32(at + 4, data + elem * count)
        self.w32(at + 8, data + elem * count)
        return data

    def queue(self, head_at, size_at, count, rng):
        """the task queue: a sentinel node and count nodes (next, prev, the record with its vtable)"""
        nodes = [self.alloc(0x40, rng) for _ in range(count + 1)]
        for i, node in enumerate(nodes):
            self.w32(node, nodes[(i + 1) % len(nodes)])
            self.w32(node + 4, nodes[i - 1])
            self.w32(node + 8, self.vtable)
        self.w32(head_at, nodes[0])
        self.w32(size_at, count)
        return nodes

    def call(self, addr, this):
        u = self.u
        esp = STACK + 0xF0000 - 8
        u.mem_write(esp, struct.pack('<II', RET, STREAM))
        u.reg_write(X.UC_X86_REG_ESP, esp)
        u.reg_write(X.UC_X86_REG_ECX, this)
        try:
            u.emu_start(addr, RET, count=2_000_000)
        except UcError as e:
            raise Fault('%s at eip %08X' % (e, u.reg_read(X.UC_X86_REG_EIP)))
        if u.reg_read(X.UC_X86_REG_EIP) != RET:
            raise Fault('did not return')
        if u.reg_read(X.UC_X86_REG_ESP) != esp + 8:
            raise Fault('left esp off by %d' % (u.reg_read(X.UC_X86_REG_ESP) - esp - 8))
        return self.log


# fixtures: what a dump dereferences. Every other byte of the object is random.
def plain(m, o, rng):
    pass


def events(m, o, rng):
    """an entity: the event vector at +0x38 (0x18-byte elements with a vtable)"""
    count = rng.randrange(3)
    data = m.vector(o + 0x38, 0x18, count, rng)
    for i in range(count):
        m.w32(data + 0x18 * i, m.vtable)
    walker = m.alloc(0x40, rng)      # a moving entity's walker at +0x54
    m.w32(walker, m.walker_vtable)
    m.w32(o + 0x54, walker)


def queue_at(head, size):
    def build(m, o, rng):
        nodes = m.queue(o + head, o + size, rng.randrange(4), rng)
        owner = m.alloc(0x100, rng)
        m.w32(owner + 0x5C, rng.choice(nodes))
        ident = rng.randrange(1, 100)
        m.w16(o + 0x12, ident)
        m.w32(OBJECT_TABLE + 4 * ident, owner)
    return build


def vectors(*specs):
    def build(m, o, rng):
        for at, elem in specs:
            m.vector(o + at, elem, rng.randrange(4), rng)
    return build


def list_at(head, size):
    """a linked list without a cursor"""
    def build(m, o, rng):
        m.queue(o + head, o + size, rng.randrange(4), rng)
    return build


def flying(m, o, rng):
    events(m, o, rng)
    list_at(0x58, 0x5C)(m, o, rng)


def vehicle(m, o, rng):
    events(m, o, rng)
    list_at(0x9C, 0xA0)(m, o, rng)
    data = m.vector(o + 0x8C, 0x18, rng.randrange(3), rng)   # a second event vector
    for i in range((struct.unpack('<I', m.u.mem_read(o + 0x90, 4))[0] - data) // 0x18):
        m.w32(data + 0x18 * i, m.vtable)


def ferry(m, o, rng):
    vehicle(m, o, rng)
    vectors((0xB4, 24))(m, o, rng)


def land_animal(m, o, rng):
    events(m, o, rng)
    list_at(0x68, 0x6C)(m, o, rng)


def pile(m, o, rng):
    role = m.alloc(0x40, rng)
    m.w32(role, m.vtable)
    m.w32(o + 0x58, role)
    events(m, o, rng)


def cart(m, o, rng):
    vehicle(m, o, rng)
    vectors((0xB4, 0x10), (0xC4, 0x14))(m, o, rng)


def manakopter(m, o, rng):
    flying(m, o, rng)
    vectors((0x64, 12))(m, o, rng)


FIXTURES = {
    0x410DC0: events, 0x411630: events, 0x411CA0: events, 0x4122B0: events, 0x4128C0: events, 0x412DC0: events,
    0x4135C0: events, 0x418230: land_animal,
    0x4476D0: plain, 0x449A60: plain, 0x449D20: plain, 0x44E600: queue_at(0x58, 0x5C), 0x452030: list_at(0x34, 0x38), 0x452A60: queue_at(0x58, 0x5C),
    0x452D30: plain, 0x444C40: plain, 0x45B590: queue_at(0x58, 0x5C), 0x45D250: queue_at(0x58, 0x5C),
    0x4194A0: plain, 0x419710: plain, 0x419EF0: pile, 0x41BE90: plain, 0x41C5A0: plain,
    0x44CBD0: queue_at(0x34, 0x38), 0x44FA10: plain, 0x450650: plain, 0x4510F0: queue_at(0x44, 0x48),
    0x45DA60: queue_at(0x34, 0x38),
    0x445320: plain, 0x446A10: queue_at(0x30, 0x34), 0x4482F0: plain, 0x44B880: queue_at(0x34, 0x38),
    0x431630: plain, 0x434D80: vectors((0x18C, 2), (0x19C, 2)),
    0x43BB40: vectors((0x264, 2), (0x2A0, 12)), 0x443F40: vectors((0x184, 2)),
    0x463940: vehicle, 0x464650: vehicle, 0x464860: vehicle, 0x464AE0: vehicle, 0x464CE0: vehicle,
    0x465110: ferry, 0x46D060: vehicle, 0x46EB10: flying, 0x472B90: plain,
    0x460280: cart, 0x469610: vehicle, 0x46FAF0: manakopter,
}


def run(addr, fixture, seed, patched):
    m = Machine(addr if patched else None)
    rng = random.Random(seed)
    o = m.alloc(OBJECT_SIZE, rng)
    m.w32(o, m.vtable)
    fixture(m, o, rng)
    return list(m.call(addr, o))


def report(counts, ok):
    print('%d dumps identical, %d different, %d not hooked' % (counts['same'], counts['different'], counts['skipped']))


def main():
    same = different = skipped = 0
    for addr, fixture in FIXTURES.items():
        if not parallel.mine():
            continue
        if addr not in HOOKS:
            print('%06X not hooked' % addr)
            skipped += 1
            continue
        bad = None
        writes = 0
        for trial in range(TRIALS):
            seed = addr * 100 + trial
            try:
                original = run(addr, fixture, seed, False)
            except Fault as e:
                bad = 'fixture: the original faults: %s' % e
                break
            try:
                rebuilt = run(addr, fixture, seed, True)
            except Fault as e:
                bad = 'the rebuilt faults: %s' % e
                break
            writes += len(original)
            if original != rebuilt:
                i = next((i for i, (a, b) in enumerate(zip(original, rebuilt)) if a != b), min(len(original), len(rebuilt)))
                bad = 'trial %d, %d / %d writes, first difference at %d: %r / %r' % (
                    trial, len(original), len(rebuilt), i, original[i:i + 1], rebuilt[i:i + 1])
                break
        if bad:
            print('%06X DIFFERENT %s' % (addr, bad))
            different += 1
        else:
            assert writes, '%06X wrote nothing' % addr
            same += 1
    return collections.Counter(same=same, different=different, skipped=skipped), not (different or skipped)


if __name__ == '__main__':
    parallel.run(main, report)
