# Needs the kGfxHooks table, which is gone since GfxEngine.dll is not loaded: use a build of commit ea5cc483 or earlier.
# usage: python -I tools\test\emu\gfx_diff.py [GfxEngine.dll] [build\S4Rebuild.exe] [-n iterations] [-j workers] [-v] [0x18C..... ...]
# Differential test of the GfxEngine.dll hooks in a CPU emulator (no game is started; needs pefile, capstone, unicorn).
# Every kGfxHooks entry runs twice per iteration from the same random state: the original code and the rebuilt trampoline.
# All calls out of the function (GfxEngine helpers, imports) are stubs that record their arguments. Compared: the bytes of
# GfxEngine's writable data and of a scratch arena (object, out pointers), the calls, eax (by return type) and esp.
# The random state is arbitrary, so a run that faults in both is not counted. "covered" = iterations that ran to the
# end in both; a hook with 0 covered iterations is NOT tested. Each hook runs in its own process, -j at once (default 2; -j 1: in this process). A difference can come from the port or from the harness
# (an inlined helper, a cdecl argument count it cannot see): read the listing before changing code.
import concurrent.futures, os, random, re, struct, subprocess, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn import x86_const as X

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(os.path.dirname(here)))
argv = sys.argv[1:]
VERBOSE = '-v' in argv
argv = [a for a in argv if a != '-v']
ITER = 60
if '-n' in argv:
    i = argv.index('-n')
    ITER = int(argv[i + 1])
    del argv[i:i + 2]
JOBS = 2
if '-j' in argv:
    i = argv.index('-j')
    JOBS = int(argv[i + 1])
    del argv[i:i + 2]
ONLY = {int(a, 16) for a in argv if a.lower().startswith('0x')}
paths = [a for a in argv if not a.lower().startswith('0x')]
GFX = paths[0] if paths else os.path.join(repo, '..', '..', 'GfxEngine.dll')
DLL = paths[1] if len(paths) > 1 else os.path.join(repo, 'build', 'S4Rebuild.exe')

gfx, dll = pefile.PE(GFX), pefile.PE(DLL)
gimg, dimg = bytes(gfx.get_memory_mapped_image()), bytes(dll.get_memory_mapped_image())
GBASE, DBASE = gfx.OPTIONAL_HEADER.ImageBase, dll.OPTIONAL_HEADER.ImageBase
md = Cs(CS_ARCH_X86, CS_MODE_32)


def section(name):
    s = next(s for s in gfx.sections if s.Name.rstrip(b'\0') == name)
    return GBASE + s.VirtualAddress, GBASE + s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData)


TEXT = section(b'.text')
WRITABLE = [(GBASE + s.VirtualAddress, GBASE + s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData))
            for s in gfx.sections if s.Characteristics & 0x80000000]

# the two "ret N" walkers of checkrets.py
src = open(os.path.join(repo, 'tools', 'checkrets.py')).read()
walk = {'re': re, 'struct': struct, 'md': md, 'exe': gfx, 'eimg': gimg, 'ebase': GBASE, 'dimg': dimg, 'dbase': DBASE}
exec(src[src.index('def original_rets'):src.index('# find the table')], walk)

HEAP, STACK, STUB = 0x20000000, 0x30000000, 0x40000000
ARENA_SIZE = 0x10000
RET = STUB + 0xFF0
# a fake IDirectDrawSurface7 for the surface wrappers: object -> vtable -> one stub per slot.  COM_ARGS is the stack
# argument count of each slot (this included), from the interface's declaration in ddraw.h.
COM, COM_STUB = 0x50000000, STUB + 0x8000
COM_ARGS = [3, 1, 1, 2, 2, 6, 4, 6, 3, 3, 4, 3, 3, 2, 2, 2, 3, 2, 2, 3, 2, 2, 2, 3, 1, 5, 2, 1, 2, 3, 3, 2, 2]

# imports: name -> stack bytes the callee pops (0 = cdecl). An import not listed ends the run as uncovered.
STDCALL = {'ShowCursor': 4, 'SetCursor': 4, 'IsIconic': 4, 'GetWindowRect': 8, 'GetClientRect': 8, 'ClipCursor': 4,
           'SetCursorPos': 8, 'GetCursorPos': 4, 'ClientToScreen': 8, 'ScreenToClient': 8, 'SelectObject': 8,
           'DeleteObject': 4, 'SetTextColor': 8, 'SetBkMode': 8, 'TextOutA': 20, 'CreateFontA': 56,
           'MessageBoxA': 16, 'Sleep': 4, 'GetTickCount': 0, 'SetRect': 20, 'ShowWindow': 8, 'SetWindowPos': 28}
iat = {}
for desc in getattr(gfx, 'DIRECTORY_ENTRY_IMPORT', []):
    for imp in desc.imports:
        name = (imp.name or b'?').decode()
        stub = STUB + 0x1000 + 16 * len(iat)
        cdecl = desc.dll.lower().startswith(b'msvc') or name.startswith('?') or imp.address == 0x18C31000
        iat[stub] = (imp.address, name, 0 if cdecl else STDCALL.get(name))

# the hook table of the DLL: {address, expect[5], rebuilt, tag}
pos = dimg.find(struct.pack('<I', 0x18C04F80) + bytes([0x56, 0x8B, 0xF1, 0x83, 0xC8]))
assert pos >= 0, 'gfx hook table not found'
HOOKS = []
while True:
    orig, = struct.unpack_from('<I', dimg, pos)
    if not TEXT[0] <= orig < TEXT[1]:
        break
    rebuilt, tagp = struct.unpack_from('<II', dimg, pos + 12)
    HOOKS.append((orig, rebuilt, dimg[tagp - DBASE:dimg.index(b'\0', tagp - DBASE)].decode()))
    pos += 20

# return type of each trampoline, from the source (the mask applied to eax)
hsrc = open(os.path.join(repo, 'main', 'src', 'engine', 'gfxengine', 'GfxEngineHooks.cpp'), encoding='utf-8').read()
rtype = {m.group(2): m.group(1).strip() for m in re.finditer(r'(?m)^([\w:]+[ \*]+)CC_\w+ (Hook\w+)\(', hsrc)}
MASK = {}
for m in re.finditer(r'\{0x(18C[0-9A-F]{5}), \{[^}]*\}, \(void \*\)(Hook\w+)', hsrc):
    t = rtype.get(m.group(2), 'void')
    MASK[int(m.group(1), 16)] = {'void': 0, 'bool': 0xFF, 'uint8_t': 0xFF, 'uint16_t': 0xFFFF, 'float': 0}.get(t, 0xFFFFFFFF)

helper_cache = {}


def helper(addr):
    """(stack bytes popped, reads ecx) of a GfxEngine function called by the one under test"""
    if addr not in helper_cache:
        rets = walk['original_rets'](addr)
        pop = next(iter(rets)) if len(rets) == 1 and isinstance(next(iter(rets)), int) else None
        uses = False
        for k, ins in enumerate(md.disasm(gimg[addr - GBASE:addr - GBASE + 64], addr)):
            md_ops = ins.op_str
            if ins.mnemonic in ('mov', 'lea') and md_ops.startswith(('ecx,', 'cl,', 'cx,')) and 'ecx' not in md_ops[3:]:
                break
            if ins.mnemonic == 'xor' and md_ops == 'ecx, ecx':
                break
            if re.search(r'\b(ecx|cl|cx)\b', md_ops):
                uses = True
                break
            if k > 12 or ins.mnemonic in ('call', 'ret', 'jmp'):
                break
        helper_cache[addr] = (pop, uses)
    return helper_cache[addr]


INLINED = {0x18C05120, 0x18C08470}


def value(seed, addr):
    r = random.Random(seed * 1000003 + addr)
    k = r.randrange(20)
    if k < 4:
        return 0
    if k < 7:
        return r.randrange(1, 4)
    if k < 10:
        return r.randrange(4, 64)
    if k < 12:
        return r.randrange(64, 1024)
    if k < 13:
        return (-r.randrange(1, 100)) & 0xFFFFFFFF
    if k < 19:
        return HEAP + 4 * r.randrange(0, 0x2000)
    # zoom sizes are 16.16 fixed point and their setters ignore anything outside 0x20000 .. 0xBE0000
    return r.randrange(0x20000, 0xBE0001) if r.randrange(2) else r.getrandbits(32)


def body(entry):
    """the instruction addresses of the original function: linear disassembly up to the padding behind it"""
    seen, last = [], None
    for i in md.disasm(gimg[entry - GBASE:entry - GBASE + 0x2000], entry):
        if i.mnemonic in ('nop', 'int3') and last in ('ret', 'jmp'):
            break
        seen.append(i.address)
        last = i.mnemonic
    return set(seen)


page = lambda n: (n + 0xFFF) & ~0xFFF


class Machine:
    def __init__(self, rebuilt):
        self.rebuilt = rebuilt
        u = self.u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(GBASE, page(len(gimg)))
        u.mem_write(GBASE, gimg)
        u.mem_map(DBASE, page(len(dimg)))
        u.mem_write(DBASE, dimg)
        u.mem_map(HEAP, ARENA_SIZE)
        u.mem_map(STACK, 0x40000)
        u.mem_map(STUB, 0x10000)
        u.mem_write(STUB, b'\x90' * 0x10000)
        for stub, (slot, _, _) in iat.items():
            u.mem_write(slot, struct.pack('<I', stub))
        u.mem_map(COM, 0x1000)
        u.mem_write(COM, struct.pack('<I', COM + 0x100))
        u.mem_write(COM + 0x100, b''.join(struct.pack('<I', COM_STUB + 16 * i) for i in range(len(COM_ARGS))))
        self.com = False
        u.hook_add(UC_HOOK_CODE, self.on_gfx, begin=TEXT[0], end=TEXT[1] - 1)
        u.hook_add(UC_HOOK_CODE, self.on_stub, begin=STUB + 0x1000, end=STUB + 0xFFFF)
        for lo, hi in WRITABLE:
            u.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, self.on_data, begin=lo, end=hi - 1)

    def on_data(self, u, access, addr, size, val, _):
        for a in range(addr & ~3, addr + size, 4):
            if a not in self.touched and not any(s <= a < s + 16 for s, _, _ in iat.values()):
                self.touched.add(a)
                u.mem_write(a, struct.pack('<I', value(self.seed, a)))

    def rd(self, a):
        return struct.unpack('<I', bytes(self.u.mem_read(a, 4)))[0]

    def leave(self, pop, eax):
        esp = self.u.reg_read(X.UC_X86_REG_ESP)
        ret = self.rd(esp)
        self.u.reg_write(X.UC_X86_REG_ESP, esp + 4 + pop)
        self.u.reg_write(X.UC_X86_REG_EAX, eax)
        self.u.reg_write(X.UC_X86_REG_EIP, ret)

    def arg(self, index, v):
        if STACK <= v < STACK + 0x40000:     # an out parameter in the caller's frame: the stub fills it
            self.u.mem_write(v, struct.pack('<I', value(self.seed, 0x700 + 16 * len(self.calls) + index)))
            return 'stack'
        for img, base in ((gimg, GBASE), (dimg, DBASE)):   # a string literal: compare the text, not the address
            if base + 0x1000 <= v < base + len(img):
                text = img[v - base:v - base + 120].split(b'\0')[0]
                if len(text) >= 4 and all(32 <= c < 127 or c in (9, 10, 13) for c in text):
                    return text.decode()
        return v

    def on_stub(self, u, addr, size, _):
        if COM_STUB <= addr < COM_STUB + 16 * len(COM_ARGS):
            self.pending = False
            slot = (addr - COM_STUB) // 16
            esp = u.reg_read(X.UC_X86_REG_ESP)
            args = tuple(self.arg(i, self.rd(esp + 4 + 4 * i)) for i in range(1, COM_ARGS[slot]))
            self.calls.append(('com slot %d' % slot, args))
            self.leave(4 * COM_ARGS[slot], value(self.seed, 0x900 + len(self.calls)) & 1)
            return
        if addr not in iat:
            self.fail = 'bad call'
            u.emu_stop()
            return
        self.pending = False   # the call that led here has been handled
        slot, name, pop = iat[addr]
        if pop is None:
            self.fail = 'import ' + name
            u.emu_stop()
            return
        esp = u.reg_read(X.UC_X86_REG_ESP)
        n = pop // 4 if pop else (0 if slot == 0x18C31000 else 2)
        args = tuple(self.arg(i, self.rd(esp + 4 + 4 * i)) for i in range(n))
        self.calls.append((name, args))
        self.leave(pop, value(self.seed, 0x900 + len(self.calls)) & 1)

    def on_gfx(self, u, addr, size, _):
        # a one-line getter (mov eax, [abs]; ret) runs as it is: the port may read the global itself
        if gimg[addr - GBASE] == 0xA1 and gimg[addr - GBASE + 5] == 0xC3:
            self.pending = False
            return
        if addr + 5 - GBASE < len(gimg) and gimg[addr - GBASE - 5] == 0xA1 and gimg[addr - GBASE] == 0xC3:
            return
        if not self.rebuilt:
            self.seen.add(addr)
        # helpers that the port runs inline (SetCameraMode inside SetTriangleSize) run as they are
        if not self.rebuilt and self.pending and addr in INLINED:
            self.pending = False
            return
        callee = self.rebuilt or self.pending
        if callee:
            self.pending = False
            pop, uses = helper(addr)
            if pop is None:
                self.fail = 'callee %08X: unknown ret' % addr
                u.emu_stop()
                return
            esp = u.reg_read(X.UC_X86_REG_ESP)
            ret = self.rd(esp)
            if pop:
                n = pop // 4
            else:
                if addr not in self.cdecl_args and not self.rebuilt:
                    code = bytes(u.mem_read(ret, 3))
                    self.cdecl_args[addr] = code[2] // 4 if code[:2] == b'\x83\xC4' else 0
                n = self.cdecl_args.get(addr, 0)
            args = tuple(self.arg(i, self.rd(esp + 4 + 4 * i)) for i in range(n))
            if uses:
                args = (('ecx', u.reg_read(X.UC_X86_REG_ECX)),) + args
            self.calls.append(('%08X' % addr, args))
            self.leave(pop, value(self.seed, 0x900 + len(self.calls)) & 1)
            return
        b = bytes(u.mem_read(addr, 2))
        self.pending = b[0] == 0xE8 or (b[0] == 0xFF and (b[1] >> 3) & 7 == 2)

    def run(self, entry, seed, stack_args, ecx, cdecl_args):
        u = self.u
        self.seed, self.calls, self.touched, self.pending, self.fail = seed, [], set(), False, None
        self.cdecl_args = cdecl_args
        for lo, hi in WRITABLE:
            u.mem_write(lo, gimg[lo - GBASE:hi - GBASE].ljust(hi - lo, b'\0'))
        for stub, (slot, _, _) in iat.items():
            u.mem_write(slot, struct.pack('<I', stub))
        u.mem_write(DBASE, dimg)
        u.mem_write(HEAP, b''.join(struct.pack('<I', value(seed, HEAP + i)) for i in range(0, ARENA_SIZE, 4)))
        u.mem_write(STACK, b'\0' * 0x40000)
        if self.com:     # +4 and +8 of this and of every wrapper argument hold the wrapped surface
            for p in [ecx] + list(stack_args):
                if HEAP <= p < HEAP + ARENA_SIZE - 12:
                    u.mem_write(p + 4, struct.pack('<II', COM, COM))
        esp = STACK + 0x30000
        u.mem_write(esp, struct.pack('<I', RET) + b''.join(struct.pack('<I', a) for a in stack_args))
        u.reg_write(X.UC_X86_REG_ESP, esp)
        for reg in (X.UC_X86_REG_EAX, X.UC_X86_REG_EDX, X.UC_X86_REG_EBX, X.UC_X86_REG_ESI, X.UC_X86_REG_EDI,
                    X.UC_X86_REG_EBP):
            u.reg_write(reg, 0)
        u.reg_write(X.UC_X86_REG_ECX, ecx)
        u.reg_write(X.UC_X86_REG_FPCW, 0x27F)
        try:
            u.emu_start(entry, RET, count=100000)
        except UcError as e:
            try:
                back = self.rd(u.reg_read(X.UC_X86_REG_ESP))
            except UcError:
                back = 0
            return ('fault', '%s at %08X from %08X' % (e, u.reg_read(X.UC_X86_REG_EIP), back))
        if self.fail:
            return ('stop', self.fail)
        if u.reg_read(X.UC_X86_REG_EIP) != RET:
            return ('stop', 'instruction limit')
        return ('ok', u.reg_read(X.UC_X86_REG_EAX), u.reg_read(X.UC_X86_REG_ESP) - esp)

    def data(self, addr, seed):
        if addr in self.touched:
            return bytes(self.u.mem_read(addr, 4))
        return struct.pack('<I', value(seed, addr))



SUMMARY_FORMAT = '%d hooks: %d with differences, %d not tested, %d under 70%% of instructions'
SUMMARY = re.compile(r'(\d+) hooks: (\d+) with differences, (\d+) not tested, (\d+) under')


LOW_PRIORITY = getattr(subprocess, 'IDLE_PRIORITY_CLASS', 0)  # Windows "Low": the machine stays usable


def run_parallel():
    """One child process per hook, JOBS at a time; prints their lines as they finish and sums their summaries."""
    def one(address):
        cmd = [sys.executable, '-I', os.path.abspath(__file__), GFX, DLL, '%#x' % address, '-n', str(ITER), '-j', '1']
        return subprocess.run(cmd + (['-v'] if VERBOSE else []), capture_output=True, text=True, creationflags=LOW_PRIORITY)

    addresses = [h[0] for h in HOOKS if not ONLY or h[0] in ONLY]
    totals = [0, 0, 0, 0]
    with concurrent.futures.ThreadPoolExecutor(JOBS) as pool:
        for done in concurrent.futures.as_completed([pool.submit(one, a) for a in addresses]):
            r = done.result()
            for line in r.stdout.splitlines():
                m = SUMMARY.match(line)
                if m:
                    totals = [t + int(v) for t, v in zip(totals, m.groups())]
                else:
                    print(line, flush=True)
            if not any(SUMMARY.match(line) for line in r.stdout.splitlines()):
                print('CRASHED', ' '.join(r.args[-3:]), r.stderr[-500:], flush=True)
                totals[1] += 1
    print(SUMMARY_FORMAT % tuple(totals))
    sys.exit(1 if totals[1] or totals[0] != len(addresses) else 0)


if JOBS > 1:
    run_parallel()

orig_m, new_m = Machine(False), Machine(True)
orig_m.seen = set()
total_bad, untested, shallow = 0, [], 0
for address, rebuilt, tag in HOOKS:
    if ONLY and address not in ONLY:
        continue
    orig_m.com = new_m.com = tag.split('::')[0] in ('GfxSurface', 'GfxSurfaceNonNt4')
    rets = walk['original_rets'](address)
    pop = next(iter(rets)) if len(rets) == 1 else 0
    rng = random.Random(address)
    # an SEH function links its frame at fs:[0], which is address 0 here: page 0 is mapped for it only, so that
    # a null pointer in any other function still faults
    seh = gimg[address - GBASE] == 0x64
    for m in (orig_m, new_m):
        if seh:
            m.u.mem_map(0, 0x1000)
    covered, bad, reasons = 0, None, {}
    orig_m.seen.clear()
    for it in range(ITER):
        seed = address + it * 7919
        this = HEAP + 0x8000
        args = []
        for k in range(max(pop // 4, 3)):
            args.append(rng.choice([rng.randrange(0, 4), rng.randrange(0, 14), rng.randrange(0, 600),
                                    rng.randrange(0x20000, 0xBE0001),
                                    HEAP + 0x9000 + 0x100 * k, HEAP + 0x9000 + 0x100 * k]))
        # stdcall and thiscall-with-object exports: the first stack argument or ecx is the engine object
        if pop and it % 8:
            args[0] = this
        cdecl_args = {}
        a = orig_m.run(address, seed, args, this, cdecl_args)
        if a[0] != 'ok':
            reasons[a[1]] = reasons.get(a[1], 0) + 1
            continue
        b = new_m.run(rebuilt, seed, args, this, cdecl_args)
        diff = []
        if b[0] != 'ok':
            diff.append('rebuilt did not finish: %s' % b[1])
        else:
            covered += 1
            mask = MASK.get(address, 0)
            if a[1] & mask != b[1] & mask:
                diff.append('eax %X / %X' % (a[1] & mask, b[1] & mask))
            if a[2] != b[2]:
                diff.append('esp %d / %d' % (a[2], b[2]))
            for w in sorted(orig_m.touched | new_m.touched):
                x, y = orig_m.data(w, seed), new_m.data(w, seed)
                if x != y:
                    diff.append('data %08X %s / %s' % (w, x.hex(), y.hex()))
            x, y = bytes(orig_m.u.mem_read(HEAP, ARENA_SIZE)), bytes(new_m.u.mem_read(HEAP, ARENA_SIZE))
            if x != y:
                i = next(i for i in range(ARENA_SIZE) if x[i] != y[i])
                diff.append('arena +%X %s / %s' % (i, x[i & ~3:(i & ~3) + 4].hex(), y[i & ~3:(i & ~3) + 4].hex()))
            if orig_m.calls != new_m.calls:
                diff.append('calls %s / %s' % (orig_m.calls[:6], new_m.calls[:6]))
        if diff and not bad:
            bad = (it, args, diff[:4])
    for m in (orig_m, new_m):
        if seh:
            m.u.mem_unmap(0, 0x1000)
    if bad:
        total_bad += 1
        print('DIFF %08X %-34s iteration %d: %s' % (address, tag, bad[0], '; '.join(bad[2])[:600]))
    if not covered:
        untested.append(tag)
        print('NOT TESTED %08X %-28s %s' % (address, tag, sorted(reasons.items(), key=lambda r: -r[1])[:2]))
    else:
        ins = body(address)
        ran = len(ins & orig_m.seen) * 100 // max(len(ins), 1)
        if ran < 70:
            shallow += 1
            print('PARTLY     %08X %-28s %d%% of the original instructions ran' % (address, tag, ran))
        if VERBOSE:
            print('%08X %-34s covered %d/%d, %d%% of instructions' % (address, tag, covered, ITER, ran))
n = len([h for h in HOOKS if not ONLY or h[0] in ONLY])
print(SUMMARY_FORMAT % (n, total_bad, len(untested), shallow))
sys.exit(1 if total_bad else 0)
