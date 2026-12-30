# usage: python -I tools\test\emu\panel_diff.py [S4_Main.exe] [build\S4Rebuild-checks.exe] [-j workers]
# Differential test of the building roles' slot 22 (they fill the selection panel's info record and send its event) in a CPU
# emulator (no game is started; needs pefile and unicorn). Each runs on a fake building and role with random fields, once as
# the original and once with its kHooks entry patched in. The runs are compared by the virtual calls, the sent event and
# every byte of the info records (0x793000-0x795000).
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
SEND, RECORD_SIZE = STUB + 0x200, STUB + 0x201
TRIALS = 200
RECORDS_AT, RECORDS_LEN = 0x793000, 0x2000
RECORDS = (0x793F20, 0x794230, 0x794250, 0x794598, 0x794648, 0x794660, 0x794698, 0x794AB8, 0x794AF0)
OBJECT_TABLE, PEAK_ID, ENGINE_POINTER = 0x738A4C, 0x778A54, 0xA32A10
SEND_IAT, EVENT_VTABLE_IAT = 0x5C10A4, 0x5C10A8
FTOL_IAT, FTOL = 0x5C1790, STUB + 0x300              # MSVCRT _ftol: truncate st0 into edx:eax
IDS = 12

# address -> (name, offset of the role's id vector or None)
FUNCTIONS = {
    0x430310: ('farm', None), 0x430AA0: ('gather', None), 0x437970: ('residence', None), 0x41E220: ('barrack', 0x184),
    0x41EA20: ('big temple', None), 0x430F80: ('lookout tower', None), 0x43A480: ('storage', 0x1B0),
    0x43D800: ('trading', 0x264), 0x434300: ('military', 0x1AC), 0x435CA0: ('mine', 0x18C), 0x443BA0: ('workshop', 0x188),
    0x444790: ('workup', 0x184), 0x437120: ('production', None), 0x439140: ('simple', None), 0x439AB0: ('small temple', None),
    0x42FB40: ('eye catcher', None), 0x42D4F0: ('building site', None),
}
RETURNS_AL = (0x41E220, 0x41EA20, 0x430F80)


def run(address, seed, patched, lists):
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    page = lambda n: (n + 0xFFF) & ~0xFFF
    u.mem_map(d.EBASE, page(len(d.eimg)))
    u.mem_write(d.EBASE, d.eimg)
    u.mem_map(d.DBASE, page(len(d.dimg)))
    u.mem_write(d.DBASE, d.dimg)
    for base, size in ((HEAP, 0x100000), (STACK, 0x100000), (STUB, 0x1000)):
        u.mem_map(base, size)
    rng = random.Random(seed)
    top = [HEAP + 0x100]
    log = []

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
    record_vtable = alloc(0x20)
    for slot in range(8):
        w32(record_vtable + 4 * slot, RECORD_SIZE)

    u.mem_write(RECORDS_AT, rng.randbytes(RECORDS_LEN))
    for at in RECORDS:
        w32(at, record_vtable)
    u.mem_write(0x6E5000, rng.randbytes(0x6000))        # the building lists' counts
    u.mem_write(0x72E000, rng.randbytes(0x4000))        # the health table of the military panel
    w32(PEAK_ID, rng.randrange(1, IDS + 1))
    engine = alloc(0x40)
    w32(engine + 0x18, 0)
    w32(ENGINE_POINTER, engine)
    w32(SEND_IAT, SEND)
    w32(FTOL_IAT, FTOL)
    u.mem_write(FTOL, bytes.fromhex('83EC08DD0C24585AC3'))   # sub esp 8; fisttp qword [esp]; pop eax; pop edx; ret
    w32(EVENT_VTABLE_IAT, 0x11223344)

    objects = {}
    names = {}
    for ident in range(1, IDS + 1):
        o = alloc(0x200)
        w32(o, vtable)
        w16(o + 8, ident)
        w16(o + 0xC, rng.randrange(1, 60))
        w8(o + 0x20, rng.randrange(5) | rng.randrange(8) << 4)
        w32(OBJECT_TABLE + 4 * ident, o)
        objects[ident] = o
        names[o] = ident

    building = alloc(0x100)
    w32(building, vtable)
    w16(building + 0xC, rng.choice((0x20, 0x21, rng.randrange(1, 60))))
    w8(building + 0x20, rng.randrange(5) | rng.randrange(8) << 4)
    names[building] = 'building'

    role = alloc(0x300)
    w32(role, vtable)
    names[role] = 'role'
    entry = alloc(0x600)
    w32(role + 0x178, entry)
    w8(role + 0x1D, rng.choice((0, 1, 2)))
    for at in (0x17C, 0x17E):
        w16(role + at, rng.randrange(1, IDS + 1))
    if address == 0x434300:
        for at in (0x17C, 0x17D, 0x17E, 0x17F, 0x180, 0x181):
            w8(role + at, rng.randrange(4))
    offsets = [lists[address]] if address in lists else []
    if address == 0x437120:                              # the production role has two panel lists
        offsets = [0x184, 0x194]
    for offset in offsets:
        ids = [rng.randrange(1, IDS + 1) for _ in range(rng.randrange(6))]
        data = alloc(2 * len(ids) + 2)
        for i, ident in enumerate(ids):
            w16(data + 2 * i, ident)
        w32(role + offset, data)
        w32(role + offset + 4, data + 2 * len(ids))
    if address == 0x42D4F0:                              # the building site: its cell's sector and the piles' ids
        cells = alloc(0x20000)
        u.mem_write(cells, b''.join(struct.pack('<H', rng.randrange(1, 4)) for _ in range(0x10000)))
        w32(0x681DFC, cells)
        w32(0x6829A8, 16)
        for n in range(1, 4):
            w32(0x9040FC + 20 * n, n << 16)
            sector = alloc(0x800) + 0x200                # 0x49A900 reads words at +0x24 + 2k, 0x49A960 walks +0x130 + 2k
            u.mem_write(sector - 0x200, bytes(0x800))
            for k in range(-128, 128):
                w16(sector + 0x24 + 2 * k, rng.choice((0, 0, rng.randrange(1, 9))))
            for k in range(0, 128):
                w16(sector + 0x130 + 2 * k, rng.choice((0, 0, rng.randrange(1, IDS + 1))))
            w32(0x7798A4 + 4 * n, sector)
        for at in (0x1B0, 0x1B2, 0x1B4):             # the three material piles (0 = none)
            w16(role + at, rng.choice((0, rng.randrange(1, IDS + 1))))
        for at in range(0x193, 0x199):
            w8(role + at, rng.choice((0, rng.randrange(9))))
        for o in objects.values():
            w16(o + 0x2A, 0)                             # the end of the sector's list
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
        if at == SEND:
            ev = read32(esp + 8)
            fields = struct.unpack('<5I', u.mem_read(ev, 20))
            log.append(('send', fields, u.mem_read(ev + 0x14, 1)[0]))
            leave(2, seed & 1)
        elif at == RECORD_SIZE:
            leave(0, 0x60)
        elif VSTUB <= at < VSTUB + 0x80:
            slot = at - VSTUB
            who = names.get(ecx, ecx)
            log.append(('slot', slot, who))
            number = who if isinstance(who, int) else 0
            leave(0, (seed + number * 37 + slot) % 251 if (seed + number) % 5 else 0)

    u.hook_add(UC_HOOK_CODE, on_stub, begin=VSTUB, end=RECORD_SIZE)
    esp = STACK + 0xF0000 - 12
    u.mem_write(esp, struct.pack('<III', RET, building, rng.choice((0, 1, 0x100))))
    u.reg_write(X.UC_X86_REG_ESP, esp)
    u.reg_write(X.UC_X86_REG_ECX, role)
    u.reg_write(X.UC_X86_REG_EDX, 0)
    # fs:[0] of the original's exception frame: the emulator's flat segment, so map page 0
    u.mem_map(0, 0x1000)
    try:
        u.emu_start(address, RET, count=2_000_000)
    except UcError as e:
        raise d.Fault('%s at eip %08X' % (e, u.reg_read(X.UC_X86_REG_EIP)))
    if u.reg_read(X.UC_X86_REG_EIP) != RET:
        raise d.Fault('did not return')
    if u.reg_read(X.UC_X86_REG_ESP) != esp + 12:
        raise d.Fault('left esp off by %d' % (u.reg_read(X.UC_X86_REG_ESP) - esp - 12))
    state = bytes(u.mem_read(RECORDS_AT, RECORDS_LEN))
    al = u.reg_read(X.UC_X86_REG_EAX) & 0xFF if address in RETURNS_AL else 0
    return log, state, al


def report(counts, ok):
    print('%d identical, %d different, %d not hooked' % (counts['same'], counts['different'], counts['missing']))


def main():
    lists = {a: at for a, (_, at) in FUNCTIONS.items() if at is not None}
    same = different = missing = 0
    for address, (name, _) in FUNCTIONS.items():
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
                log, state, al = run(address, seed, False, lists)
            except d.Fault as e:
                bad = 'trial %d, fixture: the original faults: %s' % (trial, e)
                break
            try:
                log2, state2, al2 = run(address, seed, True, lists)
            except d.Fault as e:
                bad = 'trial %d, the rebuilt faults: %s' % (trial, e)
                break
            if log != log2:
                i = next((i for i, (a, b) in enumerate(zip(log, log2)) if a != b), min(len(log), len(log2)))
                bad = 'trial %d, call %d: %r / %r' % (trial, i, log[i:i + 1], log2[i:i + 1])
            elif state != state2:
                at = [RECORDS_AT + i for i, (a, b) in enumerate(zip(state, state2)) if a != b]
                bad = 'trial %d, memory differs at %s' % (trial, ' '.join('%06X' % x for x in at[:8]))
            elif al != al2:
                bad = 'trial %d, returns %d / %d' % (trial, al, al2)
            if bad:
                break
        if bad:
            print('%06X %s DIFFERENT %s' % (address, name, bad))
            different += 1
        else:
            same += 1
    return collections.Counter(same=same, different=different, missing=missing), not (different or missing)


if __name__ == '__main__':
    parallel.run(main, report)
