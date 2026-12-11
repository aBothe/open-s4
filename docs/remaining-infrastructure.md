# Remaining infrastructure and utility classes: rebuild notes

Group: CTrace, CStringEngine(Ex), CFutureEvents, CMsgStack(s), CClipboard, CEffects, CErrorMessages, CGroupMgr,
CGuiEventHandler, CGameStateEventHandle, CInputProcessor, CEntityEvent, CEntityTask, CWorldManager, CMapCheck,
CMapGeneratorHost, CRandomMaps, CStatisticArchive, CStdCargoCounter, CTutorial, CCDDrive, CUserLogoChunk,
CLogicRingBuffer, CBBObject, CPlayerGameData, CPlayerManager, CFogging, CTiling, CDarkTribe, CDestructor,
CS4MemChunk, CS4ErrorException, CS4InvalidMapException.

Rule of the group: a class is rebuilt only when every vtable slot, every vtable-storing site and the code it
calls are read in the disassembly and can be finished without a C++ EH frame or unverified library behaviour.
Everything else is left original (section d).

## (a) README rows

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CBBObject (`util/CBBObject.hpp`, `.cpp`) | scalar deleting destructor 0x4A3010 (slot 0, the only slot) | rebuilt (hook) | The vtable 0x5D6FE0 has only slot 0. A scan for the vtable value (0x4A2F09, 0x4A3002, 0x4A301B, 0x4A30BB, 0x4A4870, 0x4A48DB, 0x4B27E1, 0x582C23; the scan matches the bytes, not only instructions) finds the stores of the derived classes' constructors and the stack object of winmain's unwinding comment; those stay original. Build: 1973 hooks, checkrets 0 mismatches. Not run in the game. |
| CPlayerGameData (`game/CPlayerGameData.hpp`, `.cpp`) | Load 0x4B89B0 (slot 0), Save 0x4B89F0 (slot 1), counted block helpers LoadBlock 0x4B8930 and SaveBlock 0x4B8980 (only called from these two) | rebuilt (hooks) | Read the disassembly: a version tag (ReadIndex with both bounds 0x76234526 / WriteDword) and two counted blocks (0x70 bytes at +0x08, 8 bytes at +0x78; LoadBlock reads a count between 1 and the maximum and zeroes the rest). The stream calls use the CMemStream slots 0, 1, 4, 5. Its vtable store is in the CPlayerManager constructor (0x4F0FDE, original), so the class has no constructor of its own here. Build and checkrets as above. Not run in the game. |
| CStatisticArchive (`game/CStatisticArchive.hpp`, `.cpp`) | constructor body 0x4BA960 (vtable store, zeroed tables), vtable-only constructor 0x4BAA10, Load 0x4BAA20 (slot 0), Save 0x4BAAE0 (slot 1); the global object at 0x79F3C8 (`Instance()`) | rebuilt (hooks) | The global is used by 0x4B293D, 0x4E5A49 and 0x4E61CC (original). The atexit glue 0x4BA940 and the atexit stub 0x4BA950 (`mov ecx, 0x79F3C8; jmp 0x4BAA10`) stay original; they reach the rebuilt 0x4BAA10. Load and Save were read instruction by instruction (tag, flag 1, five dwords, four blocks). Build and checkrets as above. Not run in the game. |

## (b) BUGS rows

Bugs found in the group's original code. Numbers are left blank for the maintainers to fill in.

| No. | Function and address | Finding | Kept / fixed / not rebuilt |
|---|---|---|---|
| | CClipboard, clipboard read, 0x4E2370 (vtable 0x5DBF30, slot 2) | The text of the clipboard is taken from GetClipboardData(CF_TEXT) and used directly as a char pointer (strlen and copy); the code has no GlobalLock call, although the handle from GetClipboardData is a global memory handle. The copy can read garbage or fault. | not rebuilt (class left out) |
| | CClipboard, clipboard read, 0x4E2370 | On the copy-on-write branch the buffer is released with `_Tidy(true)` (call at 0x4E244F) and only then `strlen` is run on the same pointer (0x4E2455): a read of freed memory when the target string's buffer has its shared marker byte set. | not rebuilt (class left out) |
| | CStatisticArchive, Load 0x4BAA20 | Load reads five dwords after the flag and does not check them; Save writes the constants 9, 0x31, 0x10, 0x10, 0x10. A damaged save is accepted without error. | kept (rebuilt, comment in CStatisticArchive.cpp) |

## (c) Hook names added

In `main\src\dllmain.cpp`, one block at the end of `kHooks` (comment header: "remaining infrastructure"):

- `CBBObject::ScalarDeleting (slot 0)` (0x4A3010)
- `CPlayerGameData::Load (slot 0)` (0x4B89B0)
- `CPlayerGameData::Save (slot 1)` (0x4B89F0)
- `CPlayerGameData::LoadBlock` (0x4B8930)
- `CPlayerGameData::SaveBlock` (0x4B8980)
- `CStatisticArchive::Init (constructor)` (0x4BA960)
- `CStatisticArchive::SetVtableOnly` (0x4BAA10)
- `CStatisticArchive::Load (slot 0)` (0x4BAA20)
- `CStatisticArchive::Save (slot 1)` (0x4BAAE0)

kHooks now has 1973 entries (checkrets: 1973 hooks checked, 0 mismatches). The build does not print the installed count; that count is written to `Exe\S4Rebuild.log` when the game starts, and was not checked (no game run in this session).

## (d) Still original, and why

Already covered under another name (nothing to add here):

- CS4MemChunk (vtable 0x5C1E90, 16 functions): rebuilt as `io::stream::CMemStream` (`io/stream/CMemStream.hpp`, hooks "stream ..."). The RTTI name is the one the class-coverage list is missing.
- CGameStateEventHandle (vtable 0x5DC640): the same vtable as `game::simulation::CSystemEventHandler` (its constructor 0x4E9F00 is hooked); the two virtual slots 0x4E9F30 and 0x4E9F10 are not hooked.
- CMsgStack / CMsgStacks: the `game::net::CMessageStack` / `CMessageStacks` rebuild covers Clear (0x57D720), ResetPlayer (0x57E440) and SetPlayerFlag (0x57E410). The scalar deleting destructors 0x57D4F0 and 0x57D510 (list walk with the element destructors) and 0x57DD60 and 0x57DD80 are not hooked; they belong to that class and are left to its owner.
- CEntityEvent (vtable 0x5C2524) and CEntityTask (vtable 0x5C3018): their records are used as ad hoc structs in `game/CBuilding.hpp`, `game/CPile.hpp` and `game/animals/CAnimal.hpp`. Their own functions (0x40D8A0, 0x472B90, 0x413EB0, 0x472E00 and the others of the two tables) were not read. A comment in `CCarrierRole.cpp` calls 0x5C2524 "guess: CEntityTask"; RTTI says 0x5C2524 is CEntityEvent. Not changed (those headers are other folders').
- CPlayerManager (vtable 0x5E8D00): the CPlayerInfo Load and Save (slots 3 and 4) and the CPlayerGameData Load and Save (slots 6 and 7) are rebuilt and hooked under their own names; the manager's own functions (0x4F1430, 0x4F14B0, 0x4F1190 is CPlayerInfo::Save) were not rebuilt.
- CDestructor (vtable 0x5D6AE0): slot 0 is the CRT pure-virtual handler (0x5B037A); the vtable is that of a template instance (the TDestructor<CDefineTranslator> vtable is 0x5D6AD8, next to it). `util/StaticRegistry.hpp` mentions the vtable. No code of its own.
- CS4ErrorException (vtable 0x5DC0F0) and CS4InvalidMapException (vtable 0x5C1B88): exception classes. The rebuilt code throws CS4InvalidMapException by storing its vtable and calling the throw helper (as `game/EntityLoad.hpp` does); catch sites match on the type name (`msvc6_exception.h`). No member is called from rebuilt code, so neither class is rebuilt.
- CLogicRingBuffer (vtable 0x5DC3FC): its functions 0x4E72A0, 0x4E7340, 0x4E7360 ... are the CRingBuffer<CEvn_Logic> template members (library class: not rebuilt); its own 0x4E4A30, 0x4E4B20, 0x4E4B90 were not finished.
- CTrace (vtable 0x5F4FE0): the class is an object with a global list (0x7D27EC) and two counters (0x7D27E4, 0x7D27E8). Its constructors 0x4F6900, 0x4F6910 and the list push 0x4F6930 are read, but the vtable has one slot only, and the "twin" 0x4F6970 and the formatting code 0x4F69F0 use iostream (setw, ostream). Left original until the iostream part can be reproduced without guessing.
- CStringEngine (vtable 0x5F4DAC) and CStringEngineEx (vtable 0x5F4DA0): the Ex constructor 0x4F4ED0 has a C++ EH frame (fs:0, handler 0x5B9D88) around the loader 0x4F5250 (the text file `Txt\S4_Texts.dat%d`), and the ctor formats its names with sprintf. The lookup 0x4F5620 (slot 1) is small, but the class was not finished.
- CStdCargoCounter (vtable 0x5D6530): the slots after the first are floating point constants, so the RTTI vtable does not match a code table. Left original.
- CUserLogoChunk (vtable 0x5D9914): Save 0x40CF00 and Load 0x40D1D0 have a C++ EH frame (fs:0, handler 0x5B16CC / 0x5B173C) and a 0x160-byte stack frame. Left original.
- CTutorial (vtable 0x5D7FBC): 0x4BC040 is a large state dispatch on the tutorial step. Not finished.
- CClipboard (vtable 0x5DBF30): the setter (0x4E22D0, slot 1) and the string setter (0x4E2350, slot 0) are simple, but the reader (0x4E2370, slot 2) works on the MSVCP60 string internals (_Grow, _Eos, _Tidy, the shared marker byte) and has the two bugs in (b). Left out as a whole, so the class is not half done.
- CErrorMessages (vtable 0x5DC0E8): shares its slots 2 and 3 with the CS4ErrorException functions (0x4E3B60, 0x4E3B90); the class is a secondary base. Not finished.
- CFutureEvents (vtable 0x5D71A8, slot 0 = 0x4A4C50), CEffects (0x5D6F74, 12 slots), CInputProcessor (0x5D75FC), CGroupMgr (0x5CC298, 11 slots), CGuiEventHandler (0x602040), CWorldManager (0x5C1A54), CMapCheck (0x5E894C), CMapGeneratorHost (0x5E8DF8, 10 slots), CRandomMaps (0x5E8EF8, 12 slots), CFogging (0x5F7DEC, 12 slots), CTiling (0x5F9210, 12 slots), CDarkTribe (0x5D69E0, 8 slots), CCDDrive (0x5DA930): each has several virtual functions with their own state machines or GUI, file or random-map code. None was finished in this session; the functions were not read to the end.

Each left-out class keeps its original code and its RTTI-named vtable; nothing in `src` refers to them yet.
