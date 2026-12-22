# CEcoSector constructor (0x4975A0): helper semantics

Binary: `S4_Main.exe` (The Settlers IV Gold, V2.50.1516), image base 0x400000.
Constructor vtable: 0x5D6BBC (`CEcoSector`, from `tools/rtti.py`); the constructor first stores 0x5C2224 (`CPersistence`) and later 0x5D6BBC.

Method: `tools/disasm.py` for the bodies, `tools/rets.py` for the return forms, `tools/findptr.py` and a small capstone scan for the table xrefs. Nothing was run; no game, no test script.

## Calling convention and vector layout

Constructor parameters (from the stack, `E` = entry esp):
- `E+4` (byte): stored to `this+0x188` and used as the table index `kind` (`kind*48 + 0x7D19B4`).
- `E+8` (word/dword): stored as `word [this+0x10]` (`dx` at 0x497751); its low byte is the flag passed to 0x4A0080.

The vector at `this+0x188` is laid out as (the helpers use `ecx = this+0x188`):

| offset | field |
|---|---|
| +0x188 | byte (ctor param 1), not part of the vector data |
| +0x18C | begin (`[ecx+4]`) |
| +0x190 | end (`[ecx+8]`) |
| +0x194 | capacity end (`[ecx+0xC]`) |

Other sub-vectors in the constructor use the same shape (1-byte element vectors at `this+0x398`, `0x388`, `0x3A8`).

## Vector element size at this+0x188: 48 bytes (high confidence)

Evidence:
- Size computation `(end - begin) / N` is done as `mov eax,0x2AAAAAAB; imul; sar edx,3` (magic multiply, shift 35). `0x2AAAAAAB = ceil(2^35 / 48)`, so this is division by **48**, not 12. Seen in 0x476FA0 (size), 0x476FD0, 0x423B60 (bytes, different vector), 0x4775A0, and in the constructor at 0x497843..0x49785C.
- Allocation of `n` elements is `lea ecx,[eax+eax*2]; shl ecx,4` = `n*48` (0x477054, 0x477126).
- Element-walking loops in 0x476FD0 and 0x4775A0 step `add esi,0x30` / `add ebx,0x30`.
- The constructor's limit `0x2B` (43) elements times 48 = 0x810 = 2064, which matches the `add ecx,0x810` at 0x4978A8 (`begin + 43*48`).

Confidence: high, from the arithmetic and the three independent stride uses. I found no code that indexes this vector with stride 12.

## Helpers

### 0x476FA0: vector size()
- Convention: thiscall (`ecx = this+0x188`), no stack args, `ret` (rets.py: 0).
- Semantics: returns `(end - begin) / 48` in `eax`, or 0 if `begin == 0`.
- Reads: begin (+4), end (+8). Writes: nothing.
- Throws: no.
- Confidence: **verified** (whole body is 12 instructions).
- Evidence: the body at 0x476FA0; the ctor calls it at 0x497898 and compares the result with 0x2B.

### 0x476FD0: vector insert(pos, n, value) (fill with copies)
- Convention: thiscall, 3 stack args `(pos, n, const T* value)`, `ret 0xC`.
- Semantics: `_Insert_n`-style. If `n <= (cap - end)/48`, insert in place (path at 0x477170). Otherwise reallocate: new count = `oldsize + max(oldsize, n)` (`likely`, MSVC6 growth), `operator new` of `count*48`, copy the prefix, construct `n` copies of `*value` (via 0x478290, copy-construct of 48 bytes, `likely`), copy the suffix, delete the old buffer (0x5AFEF6), then set begin/end/cap. Returns nothing used by the ctor.
- Constructor usage (0x49788F): `insert(end, 43 - size, &local)`. So the ctor fills the vector to 43 default elements.
- Reads/writes: begin, end, cap, and the element data.
- Throws: yes, through `operator new` (0x5B0242) on reallocation; element copy may throw (unknown).
- Confidence: **likely** (structure is clear; growth formula and 0x478290 copy semantics not verified in depth).

### 0x4775A0: vector erase of a tail (first, last)
- Convention: thiscall, 2 stack args `(first, last)`, `ret 8`.
- Semantics: called by the ctor as `erase(begin + 43*48, end)` when `size > 43` (0x4978A2..0x4978B2). Early-out when `last == end` (0x4775CB). Then moves/destroys the elements with 48-byte steps, calling 0x478AD0 (5 sites, element assign, `ret 4`), 0x478120 (`ret 0`), 0x4781C0 (`ret 8`), and 0x478A40/0x478AF0/0x478B80/0x4781F0.
- Body is 991 lines and also calls `operator new` 6 times and `operator delete` 4 times. The allocations mean it is not a plain tail erase; it may be a deque-style erase with node management.
- Reads: first/last, the element data. Writes: the element data and `end`.
- Throws: yes (allocations).
- Confidence: **likely** for "erase range with 48-byte element moves, used to truncate to 43"; **unknown** for the exact node handling. Not fully traced.

### 0x4780A0: MSVC-deque-style iterator step on a local (node advance)
- Convention: thiscall, no stack args, `ret` (rets.py: 0).
- Semantics: `this` is a local iterator (in the ctor, `lea ecx,[esp+0x30]`). `this+0x10` is a cursor into a slot array of node pointers, `this+0x2C` is a remaining count. The function pops the current slot (`eax=[this+0x10]; this+0x10 += 4; delete [eax]`, 0x5AFEF6), then:
  - if `this+0x2C != 0`: sets `this+4 = node`, `this+8 = node+0x1000`, `this+0xC = slot` (advance to the next node, node size 0x1000);
  - if `this+0x2C == 0`: resets the two (begin,end,cap) triples at `this+4` and `this+0x14` to zero, then deletes the map at `this+0x24`.
- Reads: `this+0x10`, `this+0x24`, `this+0x2C`, and the slot value. Writes: the triples, `this+0x10`, and `this+0x0C`.
- Throws: no (only `operator delete`).
- Confidence: **likely** (the arithmetic with 0x1000 and the ctor's use of `esp+0x30..0x5C` as this+0 ... `this+0x2C` support it).

### 0x423B50: no-op (destroy range, trivial element)
- Convention: thiscall, 2 stack args `(first, last)`, `ret 8`.
- Semantics: the body is only `ret 8`. Trivial destructor of the byte-element vector.
- Reads/writes: none. Throws: no.
- Confidence: **verified** (the entry is `ret 8`).
- Evidence: 0x423B50 disassembly; the ctor calls it at 0x497B16 after the byte copy.

### 0x423B60: vector<BYTE> insert(pos, n, const BYTE* value)
- Convention: thiscall, 3 stack args `(pos, n, const BYTE* value)`, `ret 0xC`.
- Semantics: 1-byte element `_Insert_n`. If `n <= cap - end`, shift and fill in place. Otherwise `operator new` of the new size (`[esp+0x14]` computed as `size + max(size, n)`, `likely`), copy prefix, fill `n` bytes from `*value`, copy suffix, delete old buffer, set begin/end/cap. Returns the position after the inserted run (`likely`).
- Constructor usage: `insert(end, 1, &byte)` on `this+0x398`, `this+0x388`, `this+0x3A8`, `this+0x22C`-range vectors (0x497961, 0x49797E, 0x49799B).
- Reads/writes: begin, end, cap, data. Throws: yes (`operator new`).
- Confidence: **likely**.

### 0x476D10: deque-style pop of a 0x800-node chunk (destructor helper)
- Convention: thiscall, no stack args, `ret` (rets.py: 0).
- Semantics: walks a deque-like structure (`this+4` begin, `this+8` end). For the current front node it pops an element (`[esi+0x20]` count, `[esi]` cursor advanced by 2), or when the node is empty it allocates a new chunk with `push 0x800; call 0x476F90` (ret 8), and rebuilds `this+4`. It calls 0x476EF0 (ret 0), 0x478120, 0x4781C0 (ret 8).
- Reads/writes: the deque cursor fields. Throws: possibly (`0x476F90` may allocate; not verified).
- Confidence: **unknown** beyond "deque-style front pop with 2 KB (0x800) node chunks". The exact element destruction was not traced.

### 0x49E210: free a vector of 16-byte entries (destroy helper)
- Convention: thiscall, no stack args, `ret`.
- Semantics: for each 16-byte entry in `[this+4, this+8)`, deletes its `+4` pointer (0x5AFEF6) and zeroes its `+4,+8,+0xC`. Then deletes the buffer at `[this+4]` and zeroes `this+4,+8,+0xC`. The `+0` dword of each entry is kept.
- Reads: begin/end. Writes: the entries and the three vector fields. Throws: no.
- Confidence: **verified** (the body is explicit, 28 lines).

### 0x49E120: clear a std::list-style container (destroy helper)
- Convention: thiscall, no stack args, `ret`.
- Semantics: walks the node list from `[this+4]` until it reaches the sentinel stored at `0x77985C`. For each node it calls 0x48D8D0 (ret 4) and 0x48ED60 (ret 4) on the node payload, then deletes the node (0x5AFEF6), then resets the list (`this+4` points to the sentinel).
- Reads: the list head and nodes. Writes: node links, the sentinel. Throws: no (only deletes).
- Confidence: **likely** (the sentinel at 0x77985C is an MSVC list head; the payload helpers 0x48D8D0 and 0x48ED60 were not traced).

### 0x49E760, 0x49E770, 0x49E780: no-op stubs
- Convention: stdcall (`ret 8`), no stack cleanup beyond the two args.
- Semantics: the entry point is `ret 8`. They do nothing.
- Reads/writes: none. Throws: no.
- Confidence: **verified** (each entry is a single `ret 8`).

### 0x49E800: byte copy `[first, last) -> dst`
- Convention: stdcall, 3 args `(first, last, dst)`, `ret 0xC`. `ecx` is not used (the ctor sets it, but it is ignored).
- Semantics: copies bytes from `first` up to `last` into `dst`, returns the advanced `dst` in `eax`. A null `dst` skips writes but still advances.
- Reads: source bytes. Writes: destination bytes. Throws: no.
- Confidence: **verified** (body is 12 instructions).

### 0x49E830: byte fill/copy `(dst, n, src)`
- Convention: stdcall, 3 args `(dst, n, src)`, `ret 0xC`. `ecx` ignored.
- Semantics: copies `n` bytes from `src` to `dst`, returns `dst+n` (or `0` when `n == 0`). A null `dst` skips the write.
- Reads: `src`. Writes: `dst`. Throws: no.
- Confidence: **verified**.

### 0x4A0080: registry set (ctor's final call)
- Convention: thiscall, ECX = `0x779890` (registry object), 3 stack args `(index, ptr, flag)`, `ret 0xC`.
- Call site: 0x497D61..0x497D6E. The ctor pushes `1`, `esi` (this), and the ctor's second parameter (`[esp+0x74]`, dword). So: index = 1, ptr = this, flag = low byte of ctor param 2. Note: this is ctor param 2, not the byte stored at +0x188 (ctor param 1). The brief said "(b, this, 1)", which matches the push order.
- Semantics: `slot[index] = ptr` (slots are at `registry+0x14`, 4 bytes each). Updates `registry+8` (highest index) and `registry+0xC` (max). If `flag` is nonzero, it writes `ptr->+0xC = registry+0x10` (a serial number) and increments `registry+0x10`.
- Companion 0x4A00C0 (`ret 4`): clears a slot, calls 0x497EA0 (ret 0) and deletes the pointer, and shrinks `registry+8`.
- Reads/writes: registry fields and `ptr+0xC`. Throws: no.
- Confidence: **likely** (semantics of +0x8, +0xC, +0x10 inferred from the code shape; not verified against a caller that reads the registry).

### 0x476D10 and 0x4780A0: the two deque-style helpers. See above.

### 0x5B0242: game_new (`operator new`)
- Convention: cdecl (callers do `push size; call; add esp,4`).
- Semantics: a `jmp` thunk to `MSVCRT.dll!??2@YAPAXI@Z` (`operator new(size_t)`). Returns the pointer in `eax`.
- Throws: yes in the MSVC6 runtime (`std::bad_alloc`), `likely`; not verified in the msvcrt binary itself.
- Confidence: **verified** for the thunk target; throw behaviour **likely**.

### 0x5AFEF6: game_delete (`operator delete`)
- Convention: cdecl, 1 arg (pointer); callers do `push ptr; call; add esp,4`.
- Semantics: `push [esp+4]; call 0x5B062E; pop ecx; ret`. A wrapper around the free routine at 0x5B062E (not traced).
- Throws: no.
- Confidence: **verified** for the wrapper; the inner free not traced.

## Table at 0x7D19B4 (stride 0x30, selector = kind)

- Section: `.data` (RVA 0x3D19B4). The file image is zero in the first six entries, so the table is filled at run time.
- Writes: a scan of the image for the disp32 0x7D19B4 found ~48 references. All are loads (`mov reg, [reg+0x7D19B4]`) or `lea`/`add` address computations. No direct store `mov [reg+0x7D19B4], ...` exists.
- Reads in the ctor: `kind*48` at 0x49766A..0x497675 (`mov eax,[edx+0x7D19B4]`, `lea edi,[edx+0x7D19B4]`); the first dword is passed to 0x488090 (`ret 4`, 1 arg) and then `[edi]` to 0x4A5A60 (`ret 4`).
- Writer: **unknown**. Either an indirect store through a computed base, or a copy routine that was not found. Not traced further, per the brief.

## Confidence summary

| helper | convention | semantics | confidence |
|---|---|---|---|
| 0x476FA0 | thiscall, 0 args, ret 0 | vector size() | verified |
| 0x476FD0 | thiscall, 3 args, ret 0xC | vector insert(pos,n,val), 48-byte | likely |
| 0x4775A0 | thiscall, 2 args, ret 8 | erase(first,last) for tail truncation | likely (partly) |
| 0x4780A0 | thiscall, 0 args, ret 0 | deque node advance | likely |
| 0x423B50 | thiscall, 2 args, ret 8 | no-op (trivial destroy) | verified |
| 0x423B60 | thiscall, 3 args, ret 0xC | vector<BYTE> insert(pos,n,val) | likely |
| 0x49E800 | stdcall, 3 args, ret 0xC | byte copy [first,last) -> dst, returns dst end | verified |
| 0x49E830 | stdcall, 3 args, ret 0xC | byte copy (dst, n, src) | verified |
| 0x4A0080 | thiscall, 3 args, ret 0xC | registry slot set (+serial if flag) | likely |
| 0x476D10 | thiscall, 0 args, ret 0 | deque front pop, 0x800 nodes | unknown (structure only) |
| 0x49E210 | thiscall, 0 args, ret 0 | free vector of 16-byte entries | verified |
| 0x49E120 | thiscall, 0 args, ret 0 | clear std::list with sentinel 0x77985C | likely |
| 0x49E780 | stdcall, 2 args, ret 8 | no-op stub | verified |
| 0x49E770 | stdcall, 2 args, ret 8 | no-op stub | verified |
| 0x49E760 | stdcall, 2 args, ret 8 | no-op stub | verified |
| 0x5B0242 | cdecl, 1 arg | operator new (thunk to MSVCRT) | verified (target); throw likely |
| 0x5AFEF6 | cdecl, 1 arg | operator delete wrapper | verified (wrapper) |

## Remaining unknown

- 0x4775A0 and 0x476D10: the node/deque handling and which element helpers (0x478120, 0x4781C0, 0x478AD0) do what exactly. The brief did not ask for them in depth; they are the main gap.
- 0x478290 (copy-construct of a 48-byte element, `likely`), 0x476F90, 0x476EF0, 0x478120, 0x478AD0, 0x4781C0, 0x48D8D0, 0x48ED60, 0x497EA0, 0x488090, 0x4A5A60, 0x5B062E: callees not traced.
- Whether `operator new` in the game's msvcrt throws or returns null on failure.
- Exact writer of the 0x7D19B4 table.
- Meaning of the registry object at 0x779890 beyond the slot/serial pattern (no caller traced).
- The ctor's own parameter names/types (the brief calls the flag `b`; the disassembly shows it as ctor param 2, not param 1).
