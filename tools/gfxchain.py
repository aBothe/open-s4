#!/usr/bin/env python
"""gfxchain.py - call chains inside GfxEngine.dll (read-only analysis).

usage: python -I tools\\gfxchain.py <GfxEngine.dll> <from> <to> [--dump] [--max-paths N]

<from> and <to> are addresses (hex) or export names (substring, e.g. InitEngine).
  1. Function extents: recursive descent from the starts (exports, the targets of direct
     calls and of jumps that leave a function). A direct jump counts as a function edge only
     when it leaves the extent of the function (a tail call); jumps inside it stay in it.
  2. Call graph: a function calls another when a direct `call` (E8) in its extent targets it,
     or when it tail-jumps to it. Indirect calls through the import table are reported as
     the IAT slot they use (e.g. DDRAW DirectDrawCreate is the thunk jmp [0x18C31008]).
  3. Enumerates all simple paths from <from> to <to> (at most --max-paths) and prints them.
  --dump prints the full disassembly of each function on the paths (the whole extent).
"""
import argparse
import bisect
import collections
import sys

import capstone
import pefile


def load(path):
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
    tstart = base + text.VirtualAddress
    data = text.get_data()[:text.Misc_VirtualSize]
    exports = {}
    if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
        for s in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            exports[base + s.address] = s.name.decode() if s.name else 'ord%d' % s.ordinal
    imports = {}
    for e in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
        for i in e.imports:
            n = i.name.decode() if i.name else 'ord%d' % i.ordinal
            imports[i.address] = '%s!%s' % (e.dll.decode(), n)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    insns = {}
    for i in md.disasm(data, tstart):
        insns[i.address] = i
    return tstart, tstart + len(data), insns, exports, imports


def is_jump(i):
    return i.mnemonic == 'jmp'


def direct_target(i):
    if i.mnemonic in ('call', 'jmp', 'je', 'jne', 'jb', 'jbe', 'ja', 'jae', 'jl', 'jle', 'jg', 'jge',
                      'js', 'jns', 'jo', 'jno', 'jp', 'jnp', 'jcxz', 'jecxz', 'loop') and i.op_str.startswith('0x'):
        return int(i.op_str, 16)
    return None


def extent(start, insns, lo, hi, known_starts):
    """Instructions of the function at start: follow the flow; a jmp to another known start leaves the function."""
    body = set()
    work = [start]
    while work:
        a = work.pop()
        while a in insns and a not in body and lo <= a < hi:
            i = insns[a]
            body.add(a)
            t = direct_target(i)
            if t is not None and i.mnemonic != 'call':
                if t in known_starts and t != start and not (lo <= t < hi and t in body):
                    # a jump to another function start: tail call, leaves the extent
                    pass
                elif lo <= t < hi:
                    work.append(t)
            if i.mnemonic in ('ret', 'retf', 'int3') or (i.mnemonic == 'jmp' and i.op_str.startswith('dword ptr')):
                break
            if i.mnemonic == 'jmp' and t is not None:
                break
            if i.mnemonic == 'jmp' and i.op_str.startswith('0x'):
                break
            a = a + i.size
    return body


def build(path):
    lo, hi, insns, exports, imports = load(path)
    # starts: exports, direct call targets, jump targets outside the current extent (found iteratively)
    starts = set(exports)
    for i in insns.values():
        if i.mnemonic == 'call':
            t = direct_target(i)
            if t is not None and lo <= t < hi:
                starts.add(t)
    extents = {}
    for _ in range(3):
        for s in sorted(starts):
            if s not in extents:
                extents[s] = extent(s, insns, lo, hi, starts)
        # tail-call targets: a jmp from an extent to an address outside it
        for s, body in list(extents.items()):
            for a in body:
                i = insns[a]
                if i.mnemonic == 'jmp':
                    t = direct_target(i)
                    if t is not None and lo <= t < hi and t not in extents and t not in body:
                        starts.add(t)
    owner = {}
    for s, body in extents.items():
        for a in body:
            owner.setdefault(a, s)
    edges = collections.defaultdict(set)   # caller start -> set of (callee start or IAT name, site)
    for s, body in extents.items():
        for a in body:
            i = insns[a]
            t = direct_target(i)
            if i.mnemonic == 'call':
                if t is not None and lo <= t < hi:
                    edges[s].add((t, a))
                elif t is not None:
                    edges[s].add(('extern:%X' % t, a))
                elif i.op_str.startswith('dword ptr [0x') or i.op_str.startswith('[0x'):
                    slot = int(i.op_str.split('0x')[1].rstrip(']'), 16)
                    edges[s].add(('iat:' + imports.get(slot, '%X' % slot), a))
            elif i.mnemonic == 'jmp' and t is not None and lo <= t < hi and t in starts and t not in body:
                edges[s].add((t, a))
            elif i.mnemonic == 'jmp' and i.op_str.startswith('dword ptr [0x'):
                slot = int(i.op_str.split('0x')[1].rstrip(']'), 16)
                if slot in imports:
                    edges[s].add(('iat:' + imports[slot], a))
    # thunks: a function whose extent is just one `jmp [IAT]` is an import stub; calls to the stub are
    # calls to the import
    stub = {}
    for s, body in extents.items():
        if len(body) == 1:
            i = insns[s]
            if i.mnemonic == 'jmp' and i.op_str.startswith('dword ptr [0x'):
                slot = int(i.op_str.split('0x')[1].rstrip(']'), 16)
                if slot in imports:
                    stub[s] = 'iat:' + imports[slot]
    return lo, hi, insns, exports, imports, extents, owner, edges, stub


def name_of(a, exports):
    return exports.get(a, '')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dll')
    ap.add_argument('frm')
    ap.add_argument('to')
    ap.add_argument('--dump', action='store_true')
    ap.add_argument('--max-paths', type=int, default=20)
    args = ap.parse_args()
    lo, hi, insns, exports, imports, extents, owner, edges, stub = build(args.dll)

    def resolve(x):
        if x.lower().startswith('0x'):
            return int(x, 16)
        if all(c in '0123456789abcdefABCDEF' for c in x) and len(x) >= 6:
            return int(x, 16)
        for a, n in exports.items():
            if x in n:
                return a
        raise SystemExit('no such function: ' + x)

    frm = resolve(args.frm)
    to = resolve(args.to)
    print('extents: %d functions, %d exports' % (len(extents), len(exports)))
    print('from %08X %s' % (frm, name_of(frm, exports)))
    print('to   %08X %s' % (to, name_of(to, exports)))
    # simple paths from frm to `to` over call edges (stubs: a call into the stub is an edge to the import)
    paths = []
    graph = {}
    for s, es in edges.items():
        graph[s] = [(t, site) for (t, site) in es]

    def dfs(cur, path, seen):
        if len(paths) >= args.max_paths:
            return
        if cur == to:
            paths.append(list(path))
            return
        for t, site in graph.get(cur, ()):
            if isinstance(t, str):  # import uses are listed separately below, not paths
                continue
            if t in seen:
                continue
            seen.add(t)
            path.append((cur, site, t))
            dfs(t, path, seen)
            path.pop()
            seen.discard(t)

    dfs(frm, [], {frm})
    if not paths:
        print('no path')
    for n, p in enumerate(paths):
        print('path %d:' % (n + 1))
        for caller, site, callee in p:
            print('  %08X %-40s -> call at %08X -> %08X %s' % (caller, name_of(caller, exports), site, callee, name_of(callee, exports)))
    # DirectDraw / IAT users in this extent graph
    iat_users = collections.defaultdict(list)
    for s, es in edges.items():
        for t, site in es:
            if isinstance(t, str) and t.startswith('iat:'):
                iat_users[t].append((s, site))
    print('import uses (function, site):')
    for k in sorted(iat_users):
        if 'DDRAW' in k.upper() or 'DirectDraw' in k or 'BB_Support' in k:
            print(' ', k, [('%08X' % s, '%08X' % a) for s, a in iat_users[k]])
    if args.dump:
        for s in sorted({c for p in paths for c, _, _ in p} | {to}):
            print('=== function %08X %s (%d bytes, %d insns)' % (s, name_of(s, exports), max(extents.get(s, {s})) - s, len(extents.get(s, ()))))
            for a in sorted(extents.get(s, ())):
                i = insns[a]
                print('%08X  %-22s %s %s' % (a, i.bytes.hex(), i.mnemonic, i.op_str))


if __name__ == '__main__':
    sys.exit(main())
