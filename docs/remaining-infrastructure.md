# Remaining infrastructure and utility classes: rebuild notes

Group: CTrace, CStringEngine(Ex), CFutureEvents, CMsgStack(s), CClipboard, CEffects, CErrorMessages, CGroupMgr,
CGuiEventHandler, CGameStateEventHandle, CInputProcessor, CEntityEvent, CEntityTask, CWorldManager, CMapCheck,
CMapGeneratorHost, CRandomMaps, CStatisticArchive, CStdCargoCounter, CTutorial, CCDDrive, CUserLogoChunk,
CLogicRingBuffer, CBBObject, CPlayerGameData, CPlayerManager, CFogging, CTiling, CDarkTribe, CDestructor,
CS4MemChunk, CS4ErrorException, CS4InvalidMapException.

Rule of the group: a function is rebuilt when its code is read to the end in the disassembly and it needs no
C++ EH frame (fs:[0]), no x87 and no iostream. A class is rebuilt in full only when all its virtual functions
are; partly rebuilt classes are named as such in (a) and (d). Verification in this session: the build, checkrets
and the hook bytes (generated with pefile). No game run was made (the in-game tests are still to be done).

## (a) README rows

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CBBObject (`util/CBBObject.hpp`, `.cpp`) | scalar deleting destructor 0x4A3010 (slot 0, the only virtual function of vtable 0x5D6FE0) | rebuilt (hook) | The dtor stores the vtable and deletes with flag bit 0. A byte scan for the vtable value finds other stores (0x4A2F09, 0x4A3002, 0x4A301B, 0x4A30BB, 0x4A4870, 0x4A48DB, 0x4B27E1, 0x582C23); they belong to other classes' constructors or to winmain's comment and stay original. |
| CPlayerGameData (`game/CPlayerGameData.hpp`, `.cpp`) | Load 0x4B89B0 (slot 0), Save 0x4B89F0 (slot 1); counted block helpers LoadBlock 0x4B8930 and SaveBlock 0x4B8980 (called only from these two, by byte scan) | rebuilt (hooks) | Read in full: a version tag (ReadIndex with both bounds 0x76234526, and WriteDword), then two counted blocks (0x70 bytes at +0x08, 8 bytes at +0x78; LoadBlock reads a count between 1 and the maximum and zeroes the rest). The stream calls use CMemStream's slots 0, 1, 4 and 5. The vtable 0x5E8D18 is stored by the EH-framed constructor 0x4F0F90 (fs:[0] frame): that constructor stays original and sets the flag at +0x80, a list sentinel at +0x84 and the count at +0x88 (named in the header). The record stride in CPlayerManager's loop is 0x90. |
| CStatisticArchive (`game/CStatisticArchive.hpp`, `.cpp`, namespace `game::simulation`) | constructor body 0x4BA960 (vtable store, header values, three zeroed tables), vtable-only constructor 0x4BAA10, Load 0x4BAA20 (slot 0), Save 0x4BAAE0 (slot 1); the global object at 0x79F3C8 (`Instance()`) | rebuilt (hooks) | Read in full. The atexit glue 0x4BA940 stays original; the atexit stub 0x4BA950 (`mov ecx, 0x79F3C8; jmp 0x4BAA10`) stays original and reaches the rebuilt 0x4BAA10. The global is used at 0x4B293D, 0x4E5A49 and 0x4E61CC (byte-scan hits, not checked as code). |
| CMessageStack and CMessageStacks (`game/net/CMessageStack.*`, `game/net/CMessageStacks.*`) | CMessageStack: scalar deleting destructor 0x57D4F0 (slot 0), destructor body 0x57D510; CMessageStacks: scalar deleting destructor 0x57DD60 (slot 0), destructor body 0x57DD80 | extended (hooks) | Read in full. The body of CMessageStack unlinks each node (next read first), calls the payload's slot 2 with flag 0, deletes the node, counts down, then deletes the sentinel. CMessageStacks walks channels x players (rows of 0x20 bytes from +0x14), calls each stack's slot 0 with flag 1 and clears the entry. The original's null test in 0x57D510 is dead (the vtable store faults first) and is not kept. The EH-framed function 0x57DDE0 next to them stays original. Previously hooked: Clear, ResetPlayer, SetPlayerFlag. |
| CSystemEventHandler, the class of CGameStateEventHandle (vtable 0x5DC640) (`game/CSystemEventHandler.*`) | scalar deleting destructor 0x4E9F10 (slot 1), destructor body 0x4EAA00; the constructor 0x4E9F00 was hooked before | partly rebuilt (dtor only) | Read. Slot 0 (0x4E9F30) is an EH-framed function with a 0x1FC-byte frame and stays original; so the class is not complete. |
| CStringEngine / CStringEngineEx | not rebuilt in this session (see (d)) | original | |

## (b) BUGS rows

Bugs found in the group's original code; numbers are left blank for the maintainers to fill in.

| No. | Function and address | Finding | Kept / fixed / not rebuilt |
|---|---|---|---|
| | CClipboard, clipboard read, 0x4E2370 (vtable 0x5DBF30, slot 2) | The text from GetClipboardData(CF_TEXT) is used directly as a char pointer (strlen and copy). The disassembly has no GlobalLock call, although the handle returned for CF_TEXT is a global memory handle. Not run: the fault is expected from the code, not seen in a test. | not rebuilt (the class is not rebuilt) |
| | CStdCargoCounter, Count 0x46ABF0 and Reset 0x46AC80 | Count adds 1 to +4 on every call, and Reset passes +4 to operator delete (0x5AFEF6). After one counted call, Reset frees a small integer. | kept (the original does this; the rebuild matches it) |
| | CStatisticArchive, Load 0x4BAA20 | After the flag, Load reads five dwords and does not check them against the values that Save writes (9, 0x31, 0x10, 0x10, 0x10). | kept (marked in CStatisticArchive.cpp) |

## (c) Hook names added

In `main\src\dllmain.cpp`, one block at the end of `kHooks` (comment header "remaining infrastructure"):

- `CBBObject::ScalarDeleting (slot 0)` (0x4A3010)
- `CPlayerGameData::Load (slot 0)` (0x4B89B0), `CPlayerGameData::Save (slot 1)` (0x4B89F0)
- `CPlayerGameData::LoadBlock` (0x4B8930), `CPlayerGameData::SaveBlock` (0x4B8980)
- `CStatisticArchive::Init (constructor)` (0x4BA960), `CStatisticArchive::SetVtableOnly` (0x4BAA10)
- `CStatisticArchive::Load (slot 0)` (0x4BAA20), `CStatisticArchive::Save (slot 1)` (0x4BAAE0)
- `CMessageStack::ScalarDeleting (slot 0)` (0x57D4F0), `CMessageStack::DestructBody` (0x57D510)
- `CMessageStacks::ScalarDeleting (slot 0)` (0x57DD60), `CMessageStacks::DestructBody` (0x57DD80)
- `CSystemEventHandler::ScalarDeleting (slot 1)` (0x4E9F10), `CSystemEventHandler::DestructBody` (0x4EAA00)

kHooks has 1979 entries (1964 before this session); checkrets: 1979 hooks checked, 0 mismatches. The build does not print
"N of N installed": that line is written to `Exe\S4Rebuild.log` when the game starts. It was not checked here, since the
game was not run.

## (d) Still original, and why

Covered by another name, nothing to add:

- CS4MemChunk (vtable 0x5C1E90, 16 functions): rebuilt as `io::stream::CMemStream` (`io/stream/CMemStream.hpp`, hooks "stream ..."). The RTTI name is missing from the class-coverage list.

Left original, with the reason found in the disassembly:

- CPlayerManager (vtable 0x5E8D00, slots 0 and 1 = Load 0x4F1430 and Save 0x4F14B0; the object's global at 0x7D19AC is named in the CPlayerInfo header, not checked here): both functions are read. Load calls 0x4B8A30 (the CPlayerGameData setter, which unlinks the object's list at +0x84 and then registers it through 0x4A1F60 / 0x4A1FA0 in the global object at 0x779890). Those are in another class's area and were not read, so the manager is not finished. The manager's globals are the record count at 0x7D207C (used by more than 100 functions) and the second header dword at 0x7D2080; the record arrays are CPlayerGameData (0x7D1BF0, stride 0x90) and CPlayerInfo (0x7D19E0, stride 0x30).
- CTrace (vtable 0x5F4FE0, one virtual function, the scalar deleting destructor 0x4F68E0): its constructor and list functions are small and read (0x4F6900, 0x4F6910, 0x4F6930, 0x4F6950, 0x4F6960). The printing twin 0x4F6970 and 0x4F69F0 (uses setw and ostream through the IAT) are not rebuilt; CTrace is not finished.
- CStringEngine (vtable 0x5F4DAC; its only code is the destructor 0x4F4FF0 and the pure virtual 0x5B037A) and CStringEngineEx (vtable 0x5F4DA0): the Ex constructor 0x4F4ED0 is EH-framed (fs:[0], handler 0x5B9D88) around the loader 0x4F5250 (text file `Txt\S4_Texts.dat%d`). The destructors 0x4F5010 and 0x4F5030 and the lookup 0x4F5620 (slot 1: index below 0xEFC, otherwise the empty string at 0x7D20B4) are small and read; not rebuilt in this session.
- CStdCargoCounter (vtable 0x5D6530; `util/CStdCargoCounter.*`): the counter 0x46ABF0 is rebuilt as `CStdCargoCounter::Count` (hook; its jump table at 0x46AC64 and the byte table at 0x72E0FC are read) and the reset 0x46AC80 as `CStdCargoCounter::Reset`. The vtable store in a function at 0x4810DE was not read, so the class has no constructor here. Not reached by the test runs; checked by reading only.
- CMapCheck (vtable 0x5E894C; `game/CMapCheck.*`; the instance is at 0x7B93F0/0x7B93F4): the key hash 0x4F0510, slot 0 (0x4F04E0), slot 1 (0x4F0570, `CMapCheck::Lookup`) and the name matcher 0x4F05D0 (`CMapCheck::Match`) are rebuilt (checkrets 0 mismatches; romans1 seed identical with the new names skipped; the 1-walk-test load and a mayans1 roundtrip pass, but none of these runs reaches the new code, so it is verified by reading only). The table at 0x65D520 is read as 16-byte records {text, key1, key2, value}; the record fields are as the loop uses them, and the record at 0x65D520 was not written by the filler. The table filler 0x4F0470 stays original. Match copies the name and lowercases it, but the needle is used as it is: the table texts must already be lowercase, which was not checked.
- CErrorMessages (vtable 0x5DC0E8): rebuilt as `CErrorMessages::Text` (`game/CErrorMessages.*`, hook "CErrorMessages::Text (vtable slot 0; 0x4E3AF0)"): a stdcall that reads the code through its pointer argument (0x4E3AE0) and returns entry 1 (missing CD) for code 1, else entry 0 ("Unknown Error") of the table at 0x654544. Checked: checkrets (0 mismatches), romans1 seed (hook skipped) 130 of 130 compared IDENTICAL, 1-walk-test load (0 access violations, normal exit; the function is not reached in this load), mayans1 save and roundtrip load (loads, normal exit). The message is shown only on error paths, so only an error dialog would call it.
- CS4ErrorException (vtable 0x5DC0F0) and CS4InvalidMapException (vtable 0x5C1B88): exception classes. Rebuilt code throws CS4InvalidMapException by storing its vtable and calling the throw helper (as `game/EntityLoad.hpp` does); catch sites match on the type name (`msvc6_exception.h`). No member is called from rebuilt code. Neither class is rebuilt.
- CLogicRingBuffer (vtable 0x5DC3FC): the functions 0x4E72A0, 0x4E7340, 0x4E7360 ... are the CRingBuffer<CEvn_Logic> members (library template, not rebuilt); its own 0x4E4A30, 0x4E4B20 and 0x4E4B90 were not read.
- CUserLogoChunk (vtable 0x5D9914): Save 0x40CF00 and Load 0x40D1D0 have C++ EH frames (fs:[0]) and a 0x160-byte frame. Left original.
- CTutorial (vtable 0x5D7FBC): 0x4BC040 is 1670 bytes, a state dispatch with x87 code (fcmovnb). Left original.
- CGuiEventHandler (vtable 0x602040): 0x55F860 is EH-framed (fs:[0]) and large. CGroupMgr (vtable 0x5CC298): slots 0, 1, 2, 3, 4, 5, 6, 7, 8 and 9 (0x474E90, 0x474F60, 0x474610, 0x474650, 0x474680, 0x4746B0, 0x4747E0, 0x474900, 0x474970, 0x4749D0: the entry table of 204-byte entries from +0x68 and the flag bytes from +4, index 11*a+b) are rebuilt as `game/CGroupMgr.*`; the walk-test load reaches ClearEntries (3 times) and ProcessTable (2 times) but not the others (checkrets and the romans1 seed only for those). DrainEntry (slot 8) calls slot 6 (0x4747E0, not rebuilt). 0x474C70 (slot 10) is EH-framed; slot 10 (0x474C70) is EH-framed and not rebuilt. CRandomMaps (vtable 0x5E8EF8): 0x4F1E00 and 0x4F1DC0 are EH-framed. CDarkTribe (vtable 0x5D69E0): 0x48F0C0 and 0x48F1F0 are EH-framed. CFutureEvents (vtable 0x5D71A8): 0x4A4C50, 0x4A4A00 and 0x4A4A90 throw (CS4InvalidMapException through the same helper as CS4MemChunk); not read further. CMapGeneratorHost (vtable 0x5E8DF8), CWorldManager (0x5C1A54), CInputProcessor (0x5D75FC), CEffects (0x5D6F74): slots 3 (ReleaseMember, 0x4A33A0; the walk-test reaches it once), 8 (PlaceEntry), 9 (ReleaseEntry, 0x4A39E0) and 12 (0x4A3B40) and slot 3 (ReleaseMember, 0x4A33A0) are rebuilt as `game/CEffects.*`, with FreeEntry (0x4A3540, called by ReleaseEntry); the romans1 seed is identical with the two new hooks on and off, the walk-test and the mayans roundtrip reach FreeEntry (4 and 58 times), and ReleaseEntry is not reached by any gate (checked by reading). Slots 0, 1, 2, 4 to 7, 10, 11 and 13 (0x4A30D0, 0x4A3180, 0x4A32D0, 0x4A3750, 0x4A3960, 0x4A3800, 0x4A3870, 0x4A3A50, 0x4A3AB0, 0x4A3B50) are not rebuilt yet, CFogging (0x5F7DEC, 12 slots), CTiling (0x5F9210, 12 slots; slots 1 ResetTables, 0x522660, and 2 Tick, 0x5226A0, are rebuilt as `game/map/CTiling.*`; the walk-test reaches them 2 and 41 times, romans1 identical; Tick keeps its tail jump into the fog object's slot 5; 0x51F4F0 (ClearGlobalWords, the tail target of ResetTables) is rebuilt too, reached once). 0x520270 (SetBorderFlags, bit 0 on the border of the grid; walk-test reaches it once) is rebuilt too. 0x51F520 (UpdateEdgeFlag, cdecl x, y: the flag 0x80 of a cell from its six neighbours; reached 26624 times by the walk-test, romans1 identical) is rebuilt too. 0x51F620 (UpdateEdgeFlagsForBlocks: UpdateEdgeFlag over the 16x16 cells of each non-zero block at 0x832828; the walk-test reaches it once) is rebuilt too. 0x51F420 (Setup: width, the three grid pointers, the neighbour offsets and the tables; reached once by the walk-test) is rebuilt too; its fourth pointer (0x9A4144) is not named yet. 0x51F6E0 (ResetBlockTable, fastcall, the block in ecx) is rebuilt too. Slot 0 (0x5225B0, Init-like: calls 0x520B30 and 0x520AB0 after Setup; 0x51E500 is a jump stub into 0x51C100) is not rebuilt yet., CCDDrive (vtable 0x5DA930): ProbeDrive (slot 0, 0x4DFE50), SetDriveLetter (slot 1, 0x4DFEF0), DriveType (0x4DFE10) and FileExists (0x4DFDC0) are rebuilt as `game/CCDDrive.*` (hooks; the 1-walk-test load reaches ProbeDrive 4 times and FileExists once; the romans1 seed is identical with the hooks skipped). The table at 0x5DA904 holds eight name pointers. Other CCDDrive slots (slot 2 at 0x4E0050 and later): not read.
- CEntityEvent (vtable 0x5C2524) and CEntityTask (vtable 0x5C3018): their records are used as ad hoc structs in `game/objects/CBuilding.hpp`, `game/objects/CPile.hpp` and `game/animals/CAnimal.hpp`; their virtual functions were not read. A comment in `CCarrierRole.cpp` calls 0x5C2524 "guess: CEntityTask"; RTTI says 0x5C2524 is CEntityEvent. Not changed (those headers are other folders').
- CDestructor (vtable 0x5D6AE0): slot 0 is the CRT pure-virtual handler 0x5B037A. The vtable belongs to a template instance next to TDestructor<CDefineTranslator> (0x5D6AD8). `util/StaticRegistry.hpp` mentions it. No code of its own.

Tooling note: `tools\ghidra.ps1` cannot run from this worktree (the project path contains `.claude`, which the headless analyzer rejects), so the function listing was done with the disassembly (capstone) only.

Each class left original keeps its original code and its RTTI-named vtable; nothing in `src` refers to them yet.
