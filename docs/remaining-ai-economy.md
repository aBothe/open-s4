# Remaining AI economy classes (game::ai): status of this run

Group: CAIAgentGardeners, CAIAgentGeologists, CAIAgentMovingHome, CAIAgentPioneers, CAIAgentRecruitment, CAIConfigInt,
CAIConfigIntEx, CAIDarkTribe, CAIEventQueue, CAIGoalCache, CAIScripting, CAIWatchTowers, CAIShaman, CAIEcoSectorAIEx.

Only CAIAgentGardeners is rebuilt. The other classes are left out (see (d)). The in-game tests are still to be done:
the game was not run in this run (other agents share the game folder and Config\).

## (a) README rows

| class | vtable | functions and addresses | status | what was checked |
|---|---|---|---|---|
| CAIAgentGardeners (`game/ai/CAIAgentGardeners.cpp`, `.hpp`) | 0x5F73B4 | deleting destructor 0x512C00 (slot 0, ret 4), body 0x512C20 (jump to the base body 0x5030F0), tick 0x505800 (slot 1, ret 8: stub returning 0). The constructor is inline in the owner's constructor 0x512650 (original; the vtable store is at 0x512861, after the call of the agent base 0x5030A0 with "gardeners"). Load and Save are the base's (slots 3, 4: 0x503110, 0x503160, already rebuilt in CAIAgent.cpp). | rebuilt (the same shape as CAIAgentThieves) | the vtable dump (slots 0 to 4), the 5 hook bytes from pefile, the disassembly of the three functions; the tick stub is `xor eax,eax; ret 8`. Build: build.cmd succeeded and built `build\S4Rebuild.dll`; checkrets: 1967 hooks checked, 0 mismatches. The "installed" count is printed by the DLL at game start, which was not run here, so it is not confirmed. Not run in the game. |

## (b) BUGS rows

| number | function and address | finding | kept / fixed / not rebuilt |
|---|---|---|---|
| (blank) | CAIAgentGardeners::Tick 0x505800 (slot 1) | The tick is a stub: `xor eax, eax; ret 8`, the same as CAIAgentThieves::Tick (BUGS 109). The gardeners agent does nothing in its tick and returns 0. Verified against the disassembly: slot 1 of the vtable 0x5F73B4 is 0x505800. | kept (verified) |

No other bug was found in the rebuilt part.

## (c) Hook names added

- `CAIAgentGardeners deleting destructor` (0x512C00)
- `CAIAgentGardeners destructor body` (0x512C20)
- `CAIAgentGardeners::Tick (slot 1)` (0x505800)

They are in one block at the end of `kHooks` in `main/src/dllmain.cpp`, with the comment header "remaining AI agents, group
remaining-ai-economy (CAIAgentGardeners)".

## (d) Still original, and why

- CAIAgentGeologists (vtable 0x5F73CC): the tick (slot 1, 0x505810) is a large function (the economy logic with many helper
  calls, e.g. 0x5082C0, 0x508940, 0x5055D0, 0x5080F0, 0x514870, 0x514910). Not finished in this run; left out.
- CAIAgentMovingHome (vtable 0x5F739C): the tick (slot 1, 0x506580) is a real function (it reads the owner's fields and the
  sector tables). Left out.
- CAIAgentPioneers (vtable 0x5F5D70): rebuilt on 2026-12-15 (`CAIAgentPioneers.cpp`: the deleting destructor, the body and the tick 0x5061A0). Its A/B and branch results are in README.md.
- CAIEcoSectorAIEx (vtable 0x5F6108): rebuilt on 2026-12-15 (`CAIEcoSectorAIEx.cpp`: the deleting destructor and Execute; the body 0x507BA0 stays original; see README.md).
- CAIWatchTowers (vtable 0x5F7A48): rebuilt on 2026-12-15 (`CAIWatchTowers.cpp`: all eight virtual slots; the hook entries are checked by checkrets, but no test run reached them; see README.md).
- CAIAgentRecruitment (vtable 0x5F5D88): the tick (slot 1, 0x5066F0) is a real function. Left out.
- CAIConfigInt (vtable 0x5C5A14): the constructor is 0x431150 (ret 8; the key and the default; it calls the CConfigVar base
  constructor 0x599320, which is S4R_ConfigVarBase_ctor, with section 0x628DAC and the key; the default is stored at +8). The
  deleting destructor is 0x4312E0 (ret 4) and its body 0x431300 stores the base vtable 0x5C5A40. Slots: 0 0x431290 (returns
  the value at +8), 1 0x4312A0 (`fild [ecx+8]`, a float return on the x87 stack), 2 0x431180 (returns an empty std::string
  through the hidden pointer; the same address as in CAIConfigIntEx), 3 0x431260 and 4 0x431250 (return 0), 5 0x431280 and
  6 0x431270 (ret 4), 7 0x4312C0 (a float argument converted with `_ftol` through the import 0x5B043E, stored at +8), 8
  0x4312B0 (stores the int argument at +8), 9 0x4312E0. Left out: the float slots 1 and 7 need a capstone diff of the x87
  code and a conversion that matches `_ftol`, which was not done; the whole class is left out rather than half done.
  Static initializers that call 0x431150 (e.g. 0x431130, which tail-jumps through 0x431120 to 0x431370) stay original.
- CAIConfigIntEx (vtable 0x5F6F4C): slots 0 0x431310, 1 0x431320 (`fld` of a float constant), 2 0x431180, 3 0x5100A0,
  4 0x510090, 5 0x431280, 6 0x431270, 7 0x431340, 8 0x431330, 9 0x50ED00 (deleting destructor). Its constructor is inside
  the store near 0x50ECE3, not read. Left out with the same x87 questions as CAIConfigInt.
- CAIDarkTribe (vtable 0x5F5790): a large owner object (its constructor 0x4FEED0 and the ticks are big). Left out.
  Decoded in the 2026-12-15 round (not all ported):
  - Slot 0 (0x4FEED0) is a stdcall delete wrapper (one argument; if non-null: body 0x4FECF0 with the object as this, then delete). The body 0x4FECF0 is 98 instructions with 5 calls; not ported.
  - Slot 1 (0x4FEEF0) is a stdcall teardown that calls 0x5014D0, 0x500700 and 0x500F30 in that order. 0x5014D0 (79 instructions) is an event post: it has an SEH frame, reads the EventEngine vtables (0x5C10A8, 0x5C10AC), the global 0xA32A10 and 0xA32A38, and calls 0x428AE0 and 0x57C980. Its event path cannot be checked with the seed or specialist runs, so it is left out. 0x500700 (311 instructions, 10 calls) and 0x500F30 (308 instructions, 6 calls) are not decoded.
  - Slot 6 (0x4FEF10) needs 0x4FFA10 (large), 0x500310 and 0x4FFC90, which are not decoded.
  - 0x500700 (slot 1 teardown helper, the object's pieces at +0x2058 (vector: begin +0x205C, end +0x2060, cursor +0x1C, counter +0x20), +0x2068 (list), flag +0x24): SEH frame; early exit when +0x24 is clear; returns when the count at +0x2070 is 0x14 or more; otherwise it calls 0x500910 (a search of the vector at +0x2058 with HexDistance 0x51BCA0, rebuilt; 0x417DE0 gives the vector size), 0x501380 (flag sum), 0x500AA0 (a scan over 16 x 16 map blocks calling 0x5013A0, 0x42F6E0, 0x5019D0 and 0x417E10, all not decoded), 0x500600 (list index search), 0x501A00 (a store through an out pointer, 7 instructions), 0x5004D0 (erase at an index from the vector, 45 instructions) and allocates a node with 0x5B0242.
  - Ported (helpers for that chain): 0x5019D0 (dword range copy, cdecl; hit 0 times in the specialist run), 0x417E10 (empty vector stub, ret 8; hit 5 times), 0x5013A0 (count of the six neighbours with cell flag bit 4; not hit). Seed runs romans1 and dark-test identical with the three skipped.
  - Ported: 0x42F6E0 is the fill insert of a dword vector (the same algorithm as 0x410860, the generic msvc6::Vector InsertN); it is hooked as S4R_DwordVector_InsertN_42F6E0 and is hit 1755 times in the specialist run. Seed runs identical with it skipped.
  - Ported: 0x500AA0 (the 16 x 16 block scan of the 0x500700 chain, stdcall with five stack arguments, ret 0x14; hooked as S4R_CAIDarkTribe_ScanBlockCells_500AA0). Not hit in the 20 s specialist run (the teardown path is not reached); seed runs identical with it skipped. Its behaviour is checked by reading only.
  - Ported: 0x501380 (entry byte sum), 0x500600 (index of an id in the list), 0x500910 (the nearest-entry cursor search). Not hit in the 20 s specialist run; seed runs identical with them skipped; read-only check.
  - Ported: 0x501A00 (cdecl, if dst: *dst = *src) and 0x5004D0 (stdcall, unordered erase: last entry moved into index, last shrunk by one). Not hit in the 20 s specialist run; seed runs identical with them skipped; read-only check.
  - 0x500700 itself is not ported. Frame findings (stdcall, ret 4, arg1 = self in esi): the arg1 low byte is stored once at E-0x1C (`mov [esp+0xC], al` at 0x50071D) and never read as a byte; later `mov eax,[esp+0x1C]` at 0x50079E reads that slot as a dword, so three of its bytes are never written. A port would need values for them, so it would be invented, not a rebuild. Next step for this function: find out whether that dword read is reached on any path, or whether the compiler reused the slot for a different local.
  - 0x51C3E0 is game::map::BlockList::Collect (BlockList.cpp, rebuilt earlier). The duplicate AIMapCell::BlockRing port made in e329fed was removed in the commit that ported 0x51D1E0: it had the same logic and a second hook on the same address.
  - Ported (CAIDarkTribe list helpers, the teardown 0x4FECF0's callees): 0x501720 (empty stub, ret 8), 0x501730 (unlink a node from a list object, count at +8, free the node, store the old next in *outNext), 0x501770 (pop the front of a list through its head slot). Checkrets 0 mismatches; seed runs identical with them skipped; not reached in the 20 s specialist run (teardown code). The teardown 0x4FECF0 itself is still not ported: it calls the base body 0x4FF920 (a compaction of 0x800 dwords and several vectors, not decoded), and it runs under an SEH frame that a C++ port would drop.
  - Ported: 0x4FF920 (CAIDarkTribe base reset, stdcall ret 4, called by the teardown 0x4FECF0): zeroes 0x800 dwords at +0x28 and at +0x2084, and sets last = first for four vectors (+0x202C/+0x2030, +0x204C/+0x2050, +0x203C/+0x2040, +0x2078/+0x207C). The copy loops in the binary start at their own end pointer, so they never run; the port keeps only the stores. Checkrets 0 mismatches; seed runs identical with it skipped; not reached in the 20 s specialist run. The teardown 0x4FECF0 is now the only blocker for CAIDarkTribe slot 0 (its SEH frame is not modelled).
  - Ported: the CAIDarkTribe teardown 0x4FECF0 (thiscall, ret 0) and slot 0 0x4FEED0 (stdcall ret 4, deleting destructor: teardown, then free). The teardown runs the base reset, frees the list (+0x2068, sentinel at +0x206C), then the vectors at +0x2078, +0x205C, +0x204C, +0x203C and +0x202C, clearing each slot; ListStub 0x501720 is called with the object at +0x2028. The original's SEH frame is not modelled (nothing in the path throws). Checkrets 0 mismatches; seed runs identical with both skipped. NOT reached in the 20 s specialist run or the seed runs, so this is verified by reading the disassembly only; it needs a run that destroys a Dark Tribe to confirm.
  - Ported: three helpers of CAIDarkTribe slot 2 (0x4FF040): 0x5005D0 (stdcall ret 8: id of the list node at an index, 0 when out of range), 0x5016E0 (thiscall ret 8: copy the dwords from begin up to the end pointer into dest, then set the end pointer; the binary's store into its own stack argument is dead and is omitted), 0x501410 (stdcall ret 0x14: is (tx, ty) one of the six neighbour offsets of (x, y)). Checkrets 0 mismatches; seed runs identical with them skipped; not reached in the 20 s specialist run. Slot 2 itself still needs 0x5016E0's callers' frame and the SEH frame (not modelled).
  - CAIDarkTribe slot 2 (0x4FF040, stdcall ret 8: arg1 self at E+4, arg2 a flag byte at E+8; SEH frame) is decoded but NOT ported. Its callees are all ported (0x500460, 0x501380, 0x500AA0, 0x5005D0, 0x5016E0, 0x501410). Flow: a temporary buffer (the vector at esp+0x2C..0x30) is filled by 0x5016E0 from the list at +0x206C (via 0x5016E0 on the vector at +0x203C); a first pass over the cells of the block of the given position (block x = arg>>4, block y = arg>>16 shifted by 4) checks 0x501380 and 0x500AA0 and then 0x501410 for each candidate; a second pass walks the list at +0x203C with 0x501410; the result is returned from [esp+0x18] through the epilogue at 0x4FF2F9 (which frees the temporary buffer with game_delete). Open: the exact value packed into [esp+0x18] on each exit (the block coordinate of the first hit or the list id), and the flag byte's role (it sets [esp+0x13] and the list count). Port only after both are read from the disassembly.
  - Ported: 0x51D1E0 (CAIShaman candidate search, cdecl with five arguments: x, y, radius, mask, best pointer; returns the candidate count and writes the best packed position to *best when non-null). It uses BlockList::Collect for the window and walks the sector and object chains. Checkrets 0 mismatches; seed runs identical with it skipped; not reached in the 20 s specialist run (verified by reading the disassembly only).
  - Ported: 0x509370 (cdecl, two pointer arguments: the search for an unflagged cell near (*x, *y) over the signed offset pairs at 0x66E6EC; the first on-map cell with flag bit 0 clear is written back to *x, *y and its hex distance is returned, -1 when none). Checkrets 0 mismatches; seed runs identical with it skipped; the specialist run hit it once.
  - Ported (wrappers around the cell search 0x51CAE0, which stays original): 0x51D150 (mask = dword at 0x807724 + 4*a4), 0x51D180 (mask = (1 << a4) >> 1) and 0x51D1B0 (mask = dword at 0x807700 + 4*a4); each passes the radius 0x3C. Checkrets 0 mismatches; seed runs identical with them skipped; not reached by the 20 s specialist run, so they are verified by disassembly and checkrets only. They are the callees of the slot 12/13 dispatchers 0x5172B0, 0x517650, 0x517490 and 0x517120, which are next.
  - Ported: 0x517120 (derived task force kind search, thiscall ret 0x10; type 4 runs the original 0x51CAE0 with radius 0x24 and falls back to 0x51D180; types 5 and 6 use 0x51D150; other types return -1). Checkrets 0 mismatches; seed runs identical with it skipped; not reached by the 20 s specialist run.
  - Still blocked: 0x517490 (its type-5 branch calls 0x51D0F0, not decoded); 0x517650 (type 6 calls 0x51D150; its type-4 and default branches are not read yet).
  - Ported: 0x51DA40 (cdecl, plain ret; nearest object of the origin cell's kind over the sector chains at 0x9A4698, which is a different field from 0x51D1E0's 0x9A4690; position at +0x4C; out[0] = id, out[1] = distance; returns id > 0). Checkrets 0 mismatches; seed runs identical with it skipped. NOT verified in game: the 20 s specialist run does not reach it. Its direct callers are 0x503EAF, 0x505C25, 0x506ADE, 0x513D85, 0x51732B and 0x5176A4 (0x517650). A differential check against the original would need a trampoline copy of the original code, which the DLL does not keep, so none was done.
  - Ported: 0x517650 (derived task force nearest object, thiscall ret 0x10; type 4 runs 0x51DA40 and returns the object's packed position or -1; type 6 uses 0x51D150; others -1). Checkrets 0 mismatches; seed runs identical with it skipped; not reached by the 20 s specialist run.
  - Ported: 0x51D0F0 and 0x51D120 (the 0x51D150 wrapper with radius 8 and 4; mask from 0x807724 + 4*a4).
  - Differential harness (test build only, `build.cmd test`, main/test/ai/AIDifferentialSelfTest.cpp): with S4REBUILD_SELFTEST=aidiff it runs once from the rebuilt 0x515C30 and compares the rebuilt and the original code on random inputs of the live map. The original's five hooked bytes are written back only for its own call. In-game result: 0x509370 300 trials, 0 mismatches; 0x51DA40 300 trials (25 found), 0 mismatches. Not yet covered: 0x517490, 0x517120, 0x517650, 0x5172B0 and the wrappers (they need an extra check of the AI random state and the table at 0x807724).
  - Ported: 0x508AB0 (object +0x4C dword when the type byte at +0xA is 8, else -1; specialist run hit it 168 times). Ported: 0x5172B0 (derived task force type search, thiscall ret 0x10; types 4 and 6 use 0x51D150, type 5 uses 0x51D180, type 7 runs 0x51DA40 with mask 0x807724[flags] and returns 0x508AB0 of the found id; others -1). Checkrets 0 mismatches; seed runs identical with both skipped; 0x5172B0 not reached by the 20 s specialist run.
  - Ported: 0x517490 (derived task force spot search, thiscall ret 0x10; type 4 draws up to five points from the AI generator (CRandom::Step, span = 0x7D8948 - 0x20, +0x10 each), calls 0x509370 on each and returns (y << 16) + x, or -1; types 5 and 6 use the 0x51D0F0 and 0x51D180 wrappers). Checkrets 0 mismatches; seed runs identical with the three hooks skipped (dark-test reports 15 trace lines and compares 13, as before, with 0 different); not reached by the 20 s specialist run.
  - 0x51D1E0 (CAIShaman FUN macro, cdecl, five arguments, 17 returns): the entry reads the cell word at (arg2, arg1) through 0x681DFC, the record at 0x9040FC (stride 20) and the count word from it; then it calls 0x51C3E0 (not decoded; fills a vector at ecx+0x... with the candidates); then it walks candidates through the table 0x9A4690 (word per cell, stride 0x14 x 4 index) and the object table 0x738A4C, testing the object flags at +0x14 (mask 0x2000100 with 0xF low nibble clear), the sub-kind bit from the cell word at +0x20 (shift 4, the bit at arg5), the packed position at +0x18 and the record word at +0x20. Not ported: 0x51C3E0 and the candidate loop must be decoded first.
  - Checked this round: the arguments are arg1 x, arg2 y, arg3 radius, arg4 mask (the bit test in the loop, read as [esp+0x114] after the push of ebp), arg5 pointer to the best candidate (its packed position y<<16 | x, or -1; written at 0x51D36F after pop ebp, only when non-null); the return value is the candidate count (mov eax, esi at the end). The body runs from 0x51D1E0 to the ret at 0x51D37C, about 110 instructions; the earlier 1,300-instruction count included the wrapper 0x51D380, which is a different function. Not ported yet: the loop bounds (the out[1] and cursor slots) and the object-chain walk need a verified emulation harness first. An emulation attempt failed on an unmapped write, so no comparison result exists yet.
  - Sizes: 0x417DE0 (vector size, 4 instructions after the first load), 0x501A00 (7), 0x5004D0 (45), 0x500AA0 (131), 0x500910 (about 100), 0x500700 (311). Nothing of these has been ported yet.
  - Ported leaves of slot 6: 0x500460, 0x501350, 0x501730 (see README.md).
- CAIEventQueue (vtable 0x5F6470): partly rebuilt on 2026-12-15 (Front, Save and Load; see README.md).
- CAIDarkTribeSectorAI (vtable 0x5F7178): Load (slot 5) and Save (slot 6) rebuilt on 2026-12-15 (`CAIDarkTribeSectorAI.cpp`; slots 0 to 4 and 7 to 10 stay original; not run in game).
- CAINormalSectorAI (vtable 0x5F7324): Load (slot 5) and Save (slot 6) rebuilt on 2026-12-15 (`CAINormalSectorAI.cpp`; slots 0 to 4 and 7 to 10 stay original; not run in game).
- CAISectorAI (vtable 0x5F7060): Load (slot 5) and Save (slot 6) rebuilt on 2026-12-15 (`CAISectorAI.cpp`; slots 0, 2, 3 and 4 stay original; not run in game).
- CAIDarkTribePlayerAI (vtable 0x5F6A90): Load and Save rebuilt on 2026-12-15 (`CAIDarkTribePlayerAI.cpp`; the base's code and the list object stay original; not run in game).
- CAINormalPlayerAI (vtable 0x5F6B80): Load and Save rebuilt on 2026-12-15 (`CAINormalPlayerAI.cpp`; the base CAIPlayerAI's code and the list objects stay original; not run in game).
- CAIPlayerAI (vtable 0x5F6924): Load and Save rebuilt on 2026-12-15 (`CAIPlayerAI.cpp`; the eight sub-objects stay original; not run in game).
- CAIGoalCache (vtable 0x5F73FC): rebuilt on 2026-12-15 (both slots, Load and Save; not run in game, see README.md). Earlier note: its slots 0 and 1 are 0x50B720 and 0x50B770, which take
  stack arguments; the vtable stores are inside the owner's code at 0x512688 to 0x5126CC), CAIScripting (vtable 0x5F6F78),
  CAIShaman (vtable 0x5F74DC): slots 1 (the search by mask, 0x514360) and 2 (the nearest object, 0x5143C0) rebuilt in game/ai/CAIShaman.cpp, the block score helper 0x514000 and the chain scan helper 0x514070; slot 3 (0x5144C0, FindNearby) rebuilt too; slot 0 (0x514100, the search for a kind, `S4R_CAIShaman_Slot0`) rebuilt as well.
  - Slot 0 (0x514100) is rebuilt (CAIShaman.cpp). It calls 0x431AF0 on the sub-object at +0x58 of the first building object (its owner class is not identified yet). Decoded: a = [0x72C368] - self+0x180, b = [0x72C378] - self+0x184; the result is (max(a, b) > 0) ? ((a <= b) ? 0x14 : 7) : 0 (thiscall, no stack arguments). Slot 0 then sets kind 2 for 0x14, kind 1 for 7, or samples the LCG at 0x7D894C. (CAIEcoSectorAIEx is rebuilt, see above.)
- Pioneers (vtable 0x5F5D70, stores at 0x505F21) and Recruitment (vtable 0x5F5D88, stores at 0x5066B1) have their own
  constructors, which are not analysed here.

The vtable slots that are the base's (0x501B50, 0x503110, 0x503160) are the CAIAgent functions already rebuilt in
`CAIAgent.cpp`, so they are not hooked again.
