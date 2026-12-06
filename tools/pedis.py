"""Recursive-descent PE disassembler (capstone + pefile) producing an IDA-like .asm listing.

usage: python pedis.py <input.dll|exe> <output.asm>
"""
import sys, re, hashlib, datetime, collections
import pefile
from capstone import (Cs, CS_ARCH_X86, CS_MODE_32, CS_MODE_64,
                      CS_GRP_JUMP, CS_GRP_CALL, CS_GRP_RET, CS_GRP_IRET)
from capstone.x86 import (X86_OP_IMM, X86_OP_MEM, X86_INS_JMP, X86_INS_INT3,
                          X86_INS_HLT, X86_INS_UD2, X86_REG_RIP, X86_REG_INVALID)

NORETURN = {"ExitProcess", "ExitThread", "_exit", "exit", "abort", "_CxxThrowException",
            "FatalAppExitA", "FatalExit", "_amsg_exit", "TerminateProcess", "RtlExitUserThread"}
PROLOGUES = [b"\x55\x8b\xec", b"\x55\x89\xe5", b"\x83\xec", b"\x81\xec", b"\x64\xa1\x00\x00\x00\x00",
             b"\x6a\xff\x68", b"\x8b\x44\x24", b"\x8b\x4c\x24", b"\x8b\x54\x24", b"\x51", b"\x53",
             b"\x56", b"\x57", b"\x55", b"\xb8", b"\x8b\xc1", b"\x8b\x81", b"\x8b\x41",
             b"\x8b\x49", b"\x8b\x01", b"\x33\xc0", b"\xa1", b"\xc7\x01", b"\x8a\x44\x24", b"\x66\x8b\x44\x24"]

MARK_NONE, MARK_START, MARK_CONT, MARK_DATA = 0, 1, 2, 3


class Sect:
    def __init__(self, s, base):
        self.name = s.Name.rstrip(b"\0").decode("latin1")
        self.rva = s.VirtualAddress
        self.start = base + s.VirtualAddress
        self.vsize = s.Misc_VirtualSize or s.SizeOfRawData
        self.end = self.start + max(self.vsize, 1)
        self.init_end = self.start + min(s.SizeOfRawData, self.vsize)
        self.flags = s.Characteristics
        self.execu = bool(s.Characteristics & 0x20000000)
        self.mark = bytearray(self.end - self.start) if self.execu else None


def main(path, outpath):
    raw = open(path, "rb").read()
    pe = pefile.PE(data=raw)
    is64 = pe.FILE_HEADER.Machine == 0x8664
    md = Cs(CS_ARCH_X86, CS_MODE_64 if is64 else CS_MODE_32)
    md.detail = True
    psz = 8 if is64 else 4
    base = pe.OPTIONAL_HEADER.ImageBase
    img = bytearray(pe.get_memory_mapped_image())
    if len(img) < pe.OPTIONAL_HEADER.SizeOfImage:
        img += bytes(pe.OPTIONAL_HEADER.SizeOfImage - len(img))
    sects = [Sect(s, base) for s in pe.sections]

    def sect_of(va):
        for s in sects:
            if s.start <= va < s.end:
                return s
        return None

    def in_exec(va):
        s = sect_of(va)
        return s is not None and s.execu and va < s.init_end

    def rd(va, n):
        r = va - base
        return bytes(img[r:r + n])

    def rdptr(va):
        return int.from_bytes(rd(va, psz), "little")

    # ---- relocations
    relocs = set()
    for blk in getattr(pe, "DIRECTORY_ENTRY_BASERELOC", []):
        for e in blk.entries:
            if e.type != 0:
                relocs.add(base + e.rva)
    reloc_sorted = sorted(relocs)

    import bisect
    def reloc_in(lo, hi):
        i = bisect.bisect_left(reloc_sorted, lo)
        return i < len(reloc_sorted) and reloc_sorted[i] < hi

    # ---- names
    names = {}          # va -> name
    imports = collections.OrderedDict()   # dll -> [(va, name)]
    imp_names = {}
    for ent in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        dll = ent.dll.decode("latin1")
        lst = imports.setdefault(dll, [])
        for imp in ent.imports:
            nm = imp.name.decode("latin1") if imp.name else f"{dll.split('.')[0]}_Ord{imp.ordinal}"
            lst.append((imp.address, nm))
            names[imp.address] = "__imp_" + nm
            imp_names[imp.address] = nm
    exports = []
    if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
        for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if sym.forwarder:
                exports.append((None, sym.ordinal, (sym.name or b"").decode("latin1"), sym.forwarder.decode("latin1")))
                continue
            nm = sym.name.decode("latin1") if sym.name else f"ord_{sym.ordinal}"
            va = base + sym.address
            exports.append((va, sym.ordinal, nm, None))
            names.setdefault(va, nm)
    entry = base + pe.OPTIONAL_HEADER.AddressOfEntryPoint if pe.OPTIONAL_HEADER.AddressOfEntryPoint else None
    if entry:
        names.setdefault(entry, "EntryPoint" if pe.is_dll() else "start")

    # ---- disassembly state
    insns = {}          # va -> (size, mnem, ops, bytes, targets_for_symbolization)
    func_starts = set()
    code_labels = set()
    data_refs = {}      # va -> access size (0 unknown)
    switch_tables = []  # (va, count)

    def mark_of(va):
        s = sect_of(va)
        return s.mark[va - s.start] if s and s.mark is not None else None

    def set_mark(va, n, kind):
        s = sect_of(va)
        off = va - s.start
        s.mark[off] = kind
        cont = MARK_CONT if kind == MARK_START else kind
        for i in range(1, n):
            if off + i < len(s.mark):
                s.mark[off + i] = cont

    def free(va, n):
        s = sect_of(va)
        if not s or s.mark is None or va + n > s.init_end:
            return False
        off = va - s.start
        return not any(s.mark[off:off + n])

    def decode(va):
        data = rd(va, 16)
        for i in md.disasm(data, va, 1):
            return i
        return None

    def mem_addr(i, op):
        m = op.mem
        if m.base == X86_REG_RIP:
            return i.address + i.size + m.disp
        if m.base == X86_REG_INVALID and m.index == X86_REG_INVALID:
            return m.disp & ((1 << (8 * psz)) - 1)
        return m.disp & ((1 << (8 * psz)) - 1)

    func_q = collections.deque()

    def add_func(va):
        if va not in func_starts and in_exec(va):
            func_starts.add(va)
            func_q.append(va)

    def explore(start):
        stack = [start]
        while stack:
            va = stack.pop()
            while True:
                if not in_exec(va):
                    break
                m = mark_of(va)
                if m:
                    break
                i = decode(va)
                if i is None or not free(va, i.size):
                    break
                set_mark(va, i.size, MARK_START)
                relocated = reloc_in(va, va + i.size) or is64
                refs = []
                isbranch = (CS_GRP_JUMP in i.groups) or (CS_GRP_CALL in i.groups)
                stop = False
                for op in i.operands:
                    if op.type == X86_OP_IMM:
                        v = op.imm & ((1 << (8 * psz)) - 1)
                        if isbranch:
                            refs.append(v)
                            if CS_GRP_CALL in i.groups:
                                add_func(v)
                            else:
                                code_labels.add(v)
                                stack.append(v)
                        elif relocated and sect_of(v):
                            refs.append(v)
                            if in_exec(v):
                                add_func(v)
                            else:
                                data_refs.setdefault(v, 0)
                    elif op.type == X86_OP_MEM:
                        v = mem_addr(i, op)
                        rip = op.mem.base == X86_REG_RIP
                        if (relocated or rip) and sect_of(v):
                            refs.append(v)
                            if v not in imp_names:
                                data_refs[v] = max(data_refs.get(v, 0), op.size)
                            # jump table
                            if i.id == X86_INS_JMP and op.mem.index != X86_REG_INVALID and op.mem.scale == psz:
                                n = 0
                                t = v
                                while reloc_in(t, t + 1) or (n == 0 and False):
                                    tgt = rdptr(t)
                                    if not in_exec(tgt):
                                        break
                                    if n > 0 and t in data_refs and t != v:
                                        break
                                    code_labels.add(tgt)
                                    stack.append(tgt)
                                    n += 1
                                    t += psz
                                if n:
                                    switch_tables.append((v, n))
                                    if in_exec(v):
                                        for k in range(n):
                                            if free(v + k * psz, psz):
                                                set_mark(v + k * psz, psz, MARK_DATA)
                            if CS_GRP_CALL in i.groups and v in imp_names and imp_names[v] in NORETURN:
                                stop = True
                            if i.id == X86_INS_JMP and v in imp_names:
                                stop = True
                insns[va] = (i.size, i.mnemonic, i.op_str, bytes(i.bytes), refs)
                if (CS_GRP_RET in i.groups or CS_GRP_IRET in i.groups or i.id in (X86_INS_INT3, X86_INS_HLT, X86_INS_UD2)
                        or i.id == X86_INS_JMP or stop):
                    break
                if CS_GRP_CALL in i.groups and i.operands and i.operands[0].type == X86_OP_IMM:
                    tgt = i.operands[0].imm & ((1 << (8 * psz)) - 1)
                    # call to a thunk "jmp [__imp_ExitProcess]"
                    ti = decode(tgt) if in_exec(tgt) else None
                    if ti is not None and ti.id == X86_INS_JMP and ti.operands and ti.operands[0].type == X86_OP_MEM:
                        tv = mem_addr(ti, ti.operands[0])
                        if imp_names.get(tv) in NORETURN:
                            break
                va += i.size

    def run_queue():
        while func_q:
            explore(func_q.popleft())

    # seeds: entry, exports, code pointers in data (vtables, callbacks), TLS callbacks
    if entry:
        add_func(entry)
    for va, _, _, fwd in exports:
        if va is not None:
            add_func(va)
    for r in reloc_sorted:
        s = sect_of(r)
        if s and not s.execu:
            v = rdptr(r)
            if in_exec(v):
                add_func(v)
            elif sect_of(v):
                data_refs.setdefault(v, 0)
    run_queue()

    # code pointers stored inside code sections but not covered by instructions
    for r in reloc_sorted:
        s = sect_of(r)
        if s and s.execu and mark_of(r) == MARK_NONE:
            v = rdptr(r)
            if in_exec(v) and mark_of(v) == MARK_NONE:
                add_func(v)
    run_queue()

    # ---- gap heuristic: functions not reached by any reference
    def trial(va):
        """linear decode; ok if every insn is valid & free until a terminator"""
        start = va
        for _ in range(4000):
            if not in_exec(va):
                return False
            i = decode(va)
            if i is None or not free(va, i.size):
                return False
            if i.id in (X86_INS_INT3, X86_INS_HLT):
                return va > start
            if CS_GRP_RET in i.groups or i.id == X86_INS_JMP:
                return True
            va += i.size
        return False

    changed = True
    while changed:
        changed = False
        for s in sects:
            if not s.execu:
                continue
            off = 0
            n = s.init_end - s.start
            while off < n:
                if s.mark[off]:
                    off += 1
                    continue
                va = s.start + off
                b = img[va - base]
                if b in (0xCC, 0x90, 0x00):
                    off += 1
                    continue
                if va in data_refs or reloc_in(va, va + 1):
                    off += 1
                    continue
                if trial(va):
                    add_func(va)
                    run_queue()
                    changed = True
                # skip to end of this gap
                while off < n and not s.mark[off]:
                    off += 1

    # ---- data labels and strings
    def cstring_at(va, maxlen=4096):
        s = sect_of(va)
        if not s or va >= s.init_end:
            return None
        out = bytearray()
        p = va
        while p < s.init_end and len(out) < maxlen:
            c = img[p - base]
            if c == 0:
                break
            if not (0x20 <= c < 0x7f or c in (9, 10, 13)):
                return None
            out.append(c)
            p += 1
        else:
            return None
        if len(out) < 4 and not (len(out) >= 1 and va in data_refs):
            return None
        return out.decode("latin1")

    used_names = set(names.values())

    def uniq(nm):
        n, k = nm, 1
        while n in used_names:
            n = f"{nm}_{k}"
            k += 1
        used_names.add(n)
        return n

    str_cache = {}
    for v, sz in sorted(data_refs.items()):
        if v in names:
            continue
        st = cstring_at(v) if mark_of(v) in (None, MARK_NONE) else None
        if st is not None and len(st) >= 1:
            str_cache[v] = st
            w = re.findall(r"[A-Za-z0-9]+", st)
            nm = "a" + "".join(x[:1].upper() + x[1:] for x in w)[:24] if w else f"asc_{v:X}"
            names[v] = uniq(nm)
        elif reloc_in(v, v + 1):
            names[v] = f"off_{v:X}"
        else:
            names[v] = {1: "byte", 2: "word", 4: "dword", 8: "qword", 10: "tbyte", 16: "xmmword"}.get(sz, "unk") + f"_{v:X}"
    for v in func_starts:
        names.setdefault(v, f"sub_{v:X}")
    for v in code_labels:
        names.setdefault(v, f"loc_{v:X}")
    for v, n in switch_tables:
        if names.get(v, "").startswith(("unk_", "dword_", "off_")) or v not in names:
            names[v] = f"jpt_{v:X}"

    # strings referenced via data relocs too (comments)
    def str_comment(v):
        st = str_cache.get(v)
        if st is None:
            return None
        st = st.replace("\r", "\\r").replace("\n", "\\n").replace("\t", "\\t")
        return '"' + (st[:80] + "..." if len(st) > 80 else st) + '"'

    hexre = re.compile(r"0x[0-9a-f]+")

    def symbolize(ops, refs):
        if not refs:
            return ops, ""
        rs = set(refs)
        cm = []
        def rep(m):
            v = int(m.group(0), 16)
            if v in rs and v in names:
                c = str_comment(v)
                if c:
                    cm.append(c)
                return names[v]
            return m.group(0)
        o = hexre.sub(rep, ops)
        return o, ("  ; " + " ".join(cm)) if cm else ""

    label_set = set(names)

    def emit_data(w, va, end, s):
        buf = []
        bstart = va

        def flush():
            nonlocal buf
            if buf:
                for k in range(0, len(buf), 16):
                    chunk = buf[k:k + 16]
                    w(f"{bstart + k:08X}  db " + ", ".join(f"{b:02X}h" for b in chunk))
                buf = []

        p = va
        while p < end:
            if p >= s.init_end:
                flush()
                q = p
                while q < end and (q == p or q not in label_set):
                    q += 1
                if p in label_set:
                    w(f"{names[p]}:")
                w(f"{p:08X}  db {q - p:X}h dup(?)")
                p = q
                continue
            special = p in label_set or p in relocs
            if special:
                flush()
                bstart = p
                if p in label_set:
                    w(f"{names[p]}:")
            if p in relocs and p + psz <= end:
                flush()
                v = rdptr(p)
                tgt = names.get(v, f"{v:X}h")
                c = str_comment(v)
                w(f"{p:08X}  {'dq' if psz == 8 else 'dd'} offset {tgt}" + (f"  ; {c}" if c else ""))
                p += psz
                bstart = p
                continue
            if special or not buf or img[p - 1 - base] == 0:
                st = cstring_at(p)
                if st is not None and len(st) >= 4 and not reloc_in(p, p + len(st) + 1) and \
                        not any(x in label_set for x in range(p + 1, p + len(st) + 1)) and p + len(st) < end:
                    flush()
                    w(f"{p:08X}  db {_render_str(st)}")
                    p += len(st) + 1
                    bstart = p
                    continue
            if not buf:
                bstart = p
            buf.append(img[p - base])
            p += 1
            # start a new line when a label/reloc follows or 16 bytes collected
            if p in label_set or p in relocs or len(buf) == 16:
                flush()
                bstart = p
        flush()

    # ---- output
    out = []
    w = out.append
    w(";")
    w("; Disassembly listing generated with capstone %s / pefile (recursive descent)" % __import__("capstone").__version__)
    w(";")
    w(f"; File Name   : {path}")
    w(f"; Input MD5   : {hashlib.md5(raw).hexdigest().upper()}")
    w(f"; Input SHA256: {hashlib.sha256(raw).hexdigest().upper()}")
    w(f"; Format      : PE {'x64' if is64 else 'x86'} {'DLL' if pe.is_dll() else 'EXE'}")
    w(f"; Imagebase   : {base:X}")
    ts = pe.FILE_HEADER.TimeDateStamp
    w(f"; Timestamp   : {ts:08X} ({datetime.datetime.utcfromtimestamp(ts):%Y-%m-%d %H:%M:%S} UTC)")
    w(f"; Entry point : {entry:X}" if entry else "; Entry point : none")
    if hasattr(pe, "DIRECTORY_ENTRY_DEBUG"):
        for d in pe.DIRECTORY_ENTRY_DEBUG:
            e = getattr(d, "entry", None)
            if e is not None and hasattr(e, "PdbFileName"):
                pdb = e.PdbFileName.rstrip(bytes(1)).decode('latin1')
                w(f"; PDB File    : {pdb}")
    w(";")
    w("; Sections:")
    for s in sects:
        w(f";   {s.name:<8} VA {s.start:08X}-{s.end:08X}  VSize {s.vsize:08X}  Init {s.init_end - s.start:08X}  Flags {s.flags:08X}{'  CODE' if s.execu else ''}")
    w(";")
    w(f"; Functions found: {len(func_starts)}   Instructions: {len(insns)}   Relocations: {len(relocs)}")
    w(";")
    if exports:
        w("; Exports:")
        for va, ordn, nm, fwd in sorted(exports, key=lambda x: x[1]):
            w(f";   {ordn:5d}  {va:08X}  {nm}" if va else f";   {ordn:5d}  --------  {nm} -> {fwd}")
        w(";")
    if imports:
        w("; Imports:")
        for dll, lst in imports.items():
            w(f";   {dll}")
            for va, nm in lst:
                w(f";     {va:08X}  {nm}")
        w(";")
    w("")
    w(".686p\n.mmx\n.model flat\n" if not is64 else "")

    for s in sects:
        w("")
        w(f"; {'=' * 77}")
        w(f"; Segment {s.name}  {s.start:08X}-{s.end:08X}  {'code' if s.execu else 'data'}")
        w(f"; {'=' * 77}")
        w(f"{s.name.lstrip('.').replace('$', '_') or 'seg'}_seg segment")
        va = s.start
        while va < s.end:
            m = mark_of(va) if s.execu else None
            if m == MARK_START and va in insns:
                size, mn, ops, bts, refs = insns[va]
                if va in names:
                    nm = names[va]
                    if va in func_starts or va == entry or any(e[0] == va for e in exports):
                        w("")
                        w(f"; {'-' * 20} S U B R O U T I N E {'-' * 20}")
                        w("")
                    w(f"{nm}:")
                o, cm = symbolize(ops, refs)
                hb = bts.hex(" ").upper()
                w(f"{va:08X}  {hb:<30} {mn:<8}{' ' + o if o else ''}{cm}")
                va += size
            else:
                # data run until next instruction start
                end = va + 1
                if s.execu:
                    while end < s.end and not (mark_of(end) == MARK_START and end in insns):
                        end += 1
                else:
                    end = s.end
                emit_data(w, va, end, s)
                va = end
        w(f"{s.name.lstrip('.').replace('$', '_') or 'seg'}_seg ends")
    w("\nend")

    with open(outpath, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
        f.write("\n")
    print(f"{path}: {len(func_starts)} functions, {len(insns)} insns -> {outpath}")

    # (closure helpers referenced above)
    return


def _render_str(st):
    parts, cur = [], ""
    for ch in st:
        if ch in "\r\n\t":
            if cur:
                parts.append("'" + cur.replace("'", "''") + "'")
                cur = ""
            parts.append(f"{ord(ch):02X}h")
        else:
            cur += ch
    if cur:
        parts.append("'" + cur.replace("'", "''") + "'")
    parts.append("0")
    return ",".join(parts)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
