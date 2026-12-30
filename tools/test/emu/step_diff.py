# usage: python -I tools\test\emu\step_diff.py [S4_Main.exe] [build\S4Rebuild-checks.exe] [-j workers]
# Differential test of the building roles' slot 3 (the logic step, a small state machine) in a CPU emulator (no game is
# started; needs pefile and unicorn). Each runs on a fake building and role with random fields, once as the original and once
# with its kHooks entry patched in. Virtual calls, the event registrations and the unrebuilt predicates are recorded stubs
# (slot 22 also changes the building's flags, as a callee may). Compared: the calls and the role's and objects' memory.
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

HEAP, STACK, STUB, VSTUB, RET = d.HEAP, d.STACK, d.STUB, d.VSTUB, d.RET
REGISTER, PREDICATE = STUB + 0x200, STUB + 0x210
OBJECT_TABLE = 0x738A4C
REGISTER_AT = 0x4767E0          # the object manager's event registration (delta, id), behind ObjectBase 0x470C70
# the barrack step's callees: address -> number of stack arguments the stub pops (0x4F5E80 is cdecl: it pops none)
BARRACK_CALLS = {0x49DA90: 1, 0x49B870: 3, 0x454770: 0, 0x454780: 0, 0x454700: 1, 0x49A8A0: 2, 0x4F5E80: 0,
                 0x47DE90: 2}
BARRACK_ARGS = dict(BARRACK_CALLS, **{})
# callees that rebuilt code reaches as members, not through the hooked address
INLINED = (0x47DE90, 0x49DA90, 0x49B870, 0x49A8A0, 0x454700)
BARRACK_ARGS[0x4F5E80] = 4
TRIALS, IDS = 400, 8

FUNCTIONS = {0x41D140: 'ranch', 0x41DB60: 'barrack', 0x42FFC0: 'farm', 0x4307F0: 'gather', 0x436690: 'production', 0x438BF0: 'simple',
             0x439810: 'small temple', 0x443110: 'workshop', 0x444350: 'workup'}
# virtual slot -> number of stack arguments
SLOT_ARGS = {5: 1, 10: 0, 14: 1, 15: 0, 17: 2, 18: 2, 20: 1, 22: 2, 26: 2, 30: 1, 31: 1}
# unrebuilt predicates: address -> number of stack arguments
PREDICATES = {0x436860: 0, 0x40EE20: 3, 0x40EB20: 4}
MEMBER_CALLED = {0x40EE20, 0x40EB20}                   # CDecoObjects::ChooseCode and MarkKindCells


def run(address, seed, patched):
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    page = lambda n: (n + 0xFFF) & ~0xFFF
    u.mem_map(d.EBASE, page(len(d.eimg)))
    u.mem_write(d.EBASE, d.eimg)
    u.mem_map(d.DBASE, page(len(d.dimg)))
    u.mem_write(d.DBASE, d.dimg)
    for base, size in ((HEAP, 0x100000), (STACK, 0x100000), (STUB, 0x1000), (0, 0x1000)):
        u.mem_map(base, size)
    rng = random.Random(seed)
    top = [HEAP + 0x100]
    log, blocks = [], []

    def w32(a, v):
        u.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))

    def w16(a, v):
        u.mem_write(a, struct.pack('<H', v & 0xFFFF))

    def w8(a, v):
        u.mem_write(a, struct.pack('<B', v & 0xFF))

    def alloc(n):
        a = top[0]
        top[0] += (n + 15) & ~15
        u.mem_write(a, rng.randbytes(n))
        return a

    def read32(a):
        return struct.unpack('<I', u.mem_read(a, 4))[0]

    vtable = alloc(0x200)
    for slot in range(0x80):
        w32(vtable + 4 * slot, VSTUB + slot)
    names = {}
    for ident in range(1, IDS + 1):
        o = alloc(0x100)
        w32(o, vtable)
        w16(o + 8, ident)
        w16(o + 0xC, rng.choice((0x15, rng.randrange(1, 60))))
        w32(OBJECT_TABLE + 4 * ident, o)
        names[o] = ident
    building = alloc(0x100)
    w32(building, vtable)
    w32(building + 0x14, rng.getrandbits(32) | rng.choice((0, 0x200, 0x1000, 0x1200)))
    names[building] = 'building'
    role = alloc(0x300)
    w32(role, vtable)
    w8(role + 4, rng.choice((0, 1, 2, 3, 3, 3, 4)))
    w8(role + 5, rng.randrange(6))
    w16(role + 6, rng.randrange(1, IDS + 1))
    w16(role + 8, rng.randrange(1, IDS + 1))
    w8(role + 0x1D, rng.choice((0, 1, 1, 2)))
    names[role] = 'role'
    entry = alloc(0x600)
    w8(entry + 0x1E0, rng.randrange(6))
    value = alloc(0x40)
    w32(entry + 0x2C4, value)
    w32(role + 0x178, entry)
    for at in (0x17C, 0x17E):
        w16(role + at, rng.randrange(1, IDS + 1))
    w8(role + 0x17C, rng.randrange(1, IDS + 1) if address != 0x444350 else rng.randrange(8))
    for offset in (0x180, 0x184, 0x188):
        if (address, offset) in ((0x444350, 0x184), (0x41D140, 0x184)):
            ids = [rng.randrange(1, IDS + 1) for _ in range(rng.randrange(4))]
            data = alloc(2 * len(ids) + 2)
            for i, ident in enumerate(ids):
                w16(data + 2 * i, ident)
            w32(role + offset, data)
            w32(role + offset + 4, data + 2 * len(ids))
    if address == 0x436690:                              # production: the two lists that 0x436810 and 0x436B40 walk
        for offset in (0x184, 0x194):
            ids = [rng.randrange(1, IDS + 1) for _ in range(rng.randrange(3))]
            data = alloc(2 * len(ids) + 2)
            for i, ident in enumerate(ids):
                w16(data + 2 * i, ident)
            w32(role + offset, data)
            w32(role + offset + 4, data + 2 * len(ids))
    if address == 0x42FFC0:                              # the farm: its table record and the map's cell grid
        record = alloc(0x40)
        for i in range(0x40):
            w8(record + i, rng.randrange(4))
        w32(record, rng.getrandbits(32))
        w32(record + 8, rng.getrandbits(32))
        for n in range(400):
            w32(0x72E154 + 44 * n, record)
        cells = alloc(0x10000)
        w32(0x6829A0, cells + 0x8000)
        w32(0x6829A8, 16)
        w32(role + 0x10, rng.randrange(64) | rng.randrange(64) << 16)
        w8(building + 0x20, rng.randrange(5))          # the race and the type index the table
        w8(entry + 0x1DE, rng.randrange(6))
        for ident in range(1, IDS + 1):
            o = read32(OBJECT_TABLE + 4 * ident)
            w8(o + 0x20, rng.randrange(5))
            w16(o + 0xC, rng.randrange(1, 60))
    predicates = dict(PREDICATES)
    if address == 0x41DB60:                              # the barrack: the cell, its sector and the script manager
        predicates.update(BARRACK_CALLS)
        x, y = rng.randrange(16), rng.randrange(16)
        w32(0x6829A8, 16)
        w32(building + 0x4C, x | y << 16)
        cells = alloc(0x200)
        for i in range(0x100):
            w16(cells + 2 * i, 1 + i % 3)
        w32(0x681DFC, cells)
        sector = alloc(0x600)
        for n in (1, 2, 3):
            w32(0x9040FC + 20 * n, n << 16)
            w32(0x7798A4 + 4 * n, sector)
        w8(building + 0x20, rng.randrange(5) | rng.randrange(1, 3) << 4)
        w32(0x7D2080, 1)
        for kind in range(0x1D, 0x40):
            w8(0x72E0B4 + kind, rng.randrange(6))
        manager = alloc(0x600)
        w32(manager + 0x4E4, rng.choice((0, 1)))
        w32(0x7792A0, manager)
        blocks.append((sector, 0x600))
        for ident in range(1, IDS + 1):                  # the pile's role and task list: 0x41BAC0 and 0x41A5F0 run for real
            o = read32(OBJECT_TABLE + 4 * ident)
            w32(o + 0x58, role)
            w8(o + 0x7C, rng.randrange(7))
    blocks += [(role, 0x300), (building, 0x100)] + [(o, 0x100) for o in names if isinstance(names[o], int)]
    answers = random.Random(seed + 1)

    # the rebuilt registration is reached directly, past the hook's thunk: the thunk is a jmp to it
    thunk = d.HOOKS[REGISTER_AT]
    assert d.dimg[thunk - d.DBASE] == 0xE9
    member = thunk + 5 + struct.unpack_from('<i', d.dimg, thunk - d.DBASE + 1)[0]
    stubbed = [(REGISTER_AT, REGISTER), (member, REGISTER)] + [(a, PREDICATE + i) for i, a in enumerate(predicates)]
    for i, a in enumerate(predicates):
        if a in d.HOOKS:                                 # the thunk and, when it is a plain jmp, the member behind it
            stubbed.append((d.HOOKS[a], PREDICATE + i))
            if a in INLINED:                              # the thunk holds an inlined copy; stub the member's body too
                head = bytes(d.dimg[d.HOOKS[a] - d.DBASE:d.HOOKS[a] - d.DBASE + (0x10 if a == 0x454700 else 0x20)])
                at = d.dimg.find(head)
                while at >= 0:
                    if d.DBASE + at != d.HOOKS[a]:
                        stubbed.append((d.DBASE + at, PREDICATE + i))
                    at = d.dimg.find(head, at + 1)
    for i, a in enumerate(predicates):
        if a in MEMBER_CALLED:                           # rebuilt code calls the member behind the thunk directly
            start = d.HOOKS[a] - d.DBASE
            call = d.dimg.find(b'\xE8', start, start + 0x20)
            assert call >= 0
            stubbed.append((d.DBASE + call + 5 + struct.unpack_from('<i', d.dimg, call + 1)[0], PREDICATE + i))
    for at, stub in stubbed:
        u.mem_write(at, b'\xE9' + struct.pack('<i', stub - at - 5))
    if patched:
        u.mem_write(address, b'\xE9' + struct.pack('<i', d.HOOKS[address] - address - 5))

    def leave(args, result):
        esp = u.reg_read(X.UC_X86_REG_ESP)
        u.reg_write(X.UC_X86_REG_EAX, result & 0xFFFFFFFF)
        u.reg_write(X.UC_X86_REG_EIP, read32(esp))
        u.reg_write(X.UC_X86_REG_ESP, esp + 4 + 4 * args)

    def on_stub(uc, at, size, data):
        ecx = u.reg_read(X.UC_X86_REG_ECX)
        esp = u.reg_read(X.UC_X86_REG_ESP)
        arg = lambda i: read32(esp + 4 + 4 * i)
        who = lambda p: names.get(p, '?')
        if at == REGISTER:
            log.append(('register', arg(0), arg(1)))
            leave(2, seed % 1000)
        elif PREDICATE <= at < PREDICATE + len(predicates):
            target = list(predicates)[at - PREDICATE]
            result = answers.choice((0, 1, 1))
            if target == 0x49B870:
                result = answers.randrange(IDS + 1)
            if address == 0x41DB60:
                this = '-' if target in (0x4F5E80, 0x47DE90) else names.get(ecx, ecx)
                log.append(('predicate', '%X' % target, this, [names.get(arg(i), arg(i)) for i in range(BARRACK_ARGS[target])]))
            else:
                log.append(('predicate', '%X' % target, who(ecx), [who(arg(i)) for i in range(predicates[target])]))
            leave(predicates[target], result)
        elif VSTUB <= at < VSTUB + 0x80:
            slot = at - VSTUB
            count = SLOT_ARGS.get(slot)
            if count is None:
                raise d.Fault('virtual slot %d is not described' % slot)
            what = [who(arg(i)) if i == 0 and slot not in (14, 17, 20, 31) else arg(i) for i in range(count)]
            result = answers.randrange(12)
            if slot == 14 and address == 0x41DB60:
                result = answers.randrange(1, IDS + 1)
            if slot in (20, 31):
                what = struct.unpack('<6I', u.mem_read(arg(0), 24))
            if slot == 30:
                result = answers.choice((0, 1))
            if slot == 22:
                w32(building + 0x14, read32(building + 0x14) ^ answers.choice((0, 0x1000)))
            log.append(('slot', slot, who(ecx), what))
            leave(count, result)

    u.hook_add(UC_HOOK_CODE, on_stub, begin=VSTUB, end=PREDICATE + 0x20)
    esp = STACK + 0xF0000 - 8
    u.mem_write(esp, struct.pack('<II', RET, building))
    u.reg_write(X.UC_X86_REG_ESP, esp)
    u.reg_write(X.UC_X86_REG_ECX, role)
    try:
        u.emu_start(address, RET, count=2_000_000)
    except UcError as e:
        raise d.Fault('%s at eip %08X' % (e, u.reg_read(X.UC_X86_REG_EIP)))
    if u.reg_read(X.UC_X86_REG_EIP) != RET:
        raise d.Fault('did not return')
    if u.reg_read(X.UC_X86_REG_ESP) != esp + 8:
        raise d.Fault('left esp off by %d' % (u.reg_read(X.UC_X86_REG_ESP) - esp - 8))
    return log, [(a, bytes(u.mem_read(a, n))) for a, n in blocks]


def report(counts, ok):
    print('%d identical, %d different, %d not hooked' % (counts['same'], counts['different'], counts['missing']))


def main():
    same = different = missing = 0
    for address, name in FUNCTIONS.items():
        if not parallel.mine():
            continue
        if address not in d.HOOKS:
            print('%06X %s not hooked' % (address, name))
            missing += 1
            continue
        bad = None
        for trial in range(TRIALS):
            seed = address * 1000 + trial
            try:
                log, state = run(address, seed, False)
            except d.Fault as e:
                bad = 'trial %d, fixture: the original faults: %s' % (trial, e)
                break
            try:
                log2, state2 = run(address, seed, True)
            except d.Fault as e:
                bad = 'trial %d, the rebuilt faults: %s' % (trial, e)
                break
            if log != log2:
                i = next((i for i, (a, b) in enumerate(zip(log, log2)) if a != b), min(len(log), len(log2)))
                bad = 'trial %d, call %d: %r / %r' % (trial, i, log[i:i + 1], log2[i:i + 1])
            elif state != state2:
                at = [a + i for (a, x), (_, y) in zip(state, state2) for i, (p, q) in enumerate(zip(x, y)) if p != q]
                bad = 'trial %d, memory differs at %s' % (trial, ' '.join('%X' % x for x in at[:8]))
            if bad:
                break
        if bad:
            print('%06X %s DIFFERENT %s' % (address, name, bad))
            different += 1
        else:
            same += 1
    return collections.Counter(same=same, different=different, missing=missing), not (different)


if __name__ == '__main__':
    parallel.run(main, report)
