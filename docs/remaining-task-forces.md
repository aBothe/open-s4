# Task forces (remaining classes): status

Group: the task forces of game::ai (CAITaskForce and its derived classes, CAITaskForceGroup, CTaskForceWarMachines,
CTaskForceWarShips). Status of this pass: the base class CAITaskForce and the owner CAITaskForceGroup are partly
rebuilt. The derived task forces and most of the vtable slots are still original. The in-game tests are still to
be done (the game was not run in this pass; the build and checkrets are the only checks).

## (a) README rows

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CAITaskForce (vtable 0x5F75FC) | scalar dtor 0x514700 (slot 2), dtor body 0x514720, slot 3 Delete 0x514750, slot 6 RemoveChild 0x5148A0, slot 7 ClearChildren 0x514940, UnlinkPartner 0x5149B0, UnlinkGlobal 0x515530 (cdecl) | partly rebuilt (7 functions) | Disassembly of each function read in full; field offsets pinned with static_assert; callers: all derived dtors call 0x514720 (E8 scan). |
| CAITaskForceGroup (vtable 0x5F762C) | ctor 0x514C90, dtor body 0x514CC0, ClearAll 0x514D00, AddTaskForce 0x514D30, RemoveTaskForce 0x514D80 | partly rebuilt (5 functions) | Disassembly of each function read in full; size 0x8C from the constructor's zeroing range (static_assert). |
| CAITaskForceEx (0x5F6988), CAITaskForceReservoir (0x5F6958), CAITaskForceShamans (0x5F766C), CAITaskForceDarkGardeners (0x5F76A0), CAITaskForceManakopters (0x5F7638), CAITaskForceSquad (0x5F7810), CAITaskForcePriests (0x5F7844), CAITaskForcePriestsMaya (0x5F78BC), CAITaskForcePriestsRoman (0x5F7934), CAITaskForcePriestsTrojan (0x5F7880), CAITaskForcePriestsViking (0x5F78F8), CTaskForceWarMachines (0x5F7708), CTaskForceWarShips (0x5F76D4) | none | original | Vtables and RTTI only. Their constructors and destructors are the 0x50xxxx-0x516Dxx functions that call the base dtor body 0x514720. Not analysed yet, so left out. |
| CAITaskForceGroup slots 0 and 1 | 0x514DE0, 0x514ED0 | original | Not analysed. |

Added later (persistence shared by the eleven derived task force vtables, slots 0 and 1 at 0x515B70 and 0x515BD0; their
class is not named yet, see CAITaskForce.cpp): rebuilt, on top of the base's save and load, which are rebuilt too (README row 189). Hook
names "TaskForceFields::Load (slot 0)" and "TaskForceFields::Save (slot 1)".

Added: CAITaskForceGroup slot 1, the save (0x514ED0), rebuilt. It walks the eight lists from +0x6C; the list at +0x68 is never saved by the binary (the header of the class shows nine lists, ClearAll walks nine). Kept as found; the load (0x514DE0, slot 0) is rebuilt too, and it does not read the list at +0x68 either, so the gap is consistent in both directions. Its helper 0x514CD0 is the bucket getter of the other agents; the group takes the members from it.

Added: CAITaskForce slots 0 and 1, the base save and load (0x514B70 and 0x514A90), rebuilt; README row 189 has the
checks, and the load is not verified at runtime (BUGS 145, 146).

Added: CAITaskForceGroup::CreateTaskForce (0x514CD0, the name is a guess; the other agents call it as the bucket of a type): the factory 0x515060 (cdecl, called with the group's arg and the type) makes the task force, and a non-null one is added. Hooked; checkrets 0 mismatches. Not yet run in a test. The factory 0x515060 itself is still original.

The slot-5 check 0x5147B0 is hooked as CAITaskForce::AddChild (see the hook list).

## (b) BUGS rows

| No. | Function and address | Finding | Kept / fixed / not rebuilt |
|---|---|---|---|
| (blank) | debug check after UnlinkGlobal, 0x5155A0 (not rebuilt) | The check walks the global list from head 0x807078 and counts it, then compares that with the result of 0x5154E0 (TotalNumberOfTaskForces). It logs "%i task forces." when they agree and "%i task forces, but TotalNumberOfTaskForces() returns %i!" when they differ. Not verified yet whether a caller uses it; the check itself is not rebuilt. | not rebuilt |

No other bug was found in the rebuilt functions.

## (c) Hook names added (dllmain.cpp, block "task forces, group A-C")

- CAITaskForce::ScalarDtor (0x514700)
- CAITaskForce::DtorBody (0x514720)
- CAITaskForce::Delete (0x514750)
- CAITaskForce::RemoveChild (0x5148A0)
- CAITaskForce::ClearChildren (0x514940)
- CAITaskForce::UnlinkPartner (0x5149B0)
- CAITaskForce::UnlinkGlobal (0x515530)
- CAITaskForceGroup::Construct (0x514C90)
- CAITaskForceGroup::DtorBody (0x514CC0)
- CAITaskForceGroup::ClearAll (0x514D00)
- CAITaskForceGroup::AddTaskForce (0x514D30)
- CAITaskForceGroup::RemoveTaskForce (0x514D80)

## (d) Still original, and why

- All derived task forces (CAITaskForceEx and the rest in the table above): their vtables are read, but their own
  functions are not analysed yet. Their destructors call the rebuilt base body 0x514720.
- CAITaskForce slots 4, 5, 10 (0x50CAF0, 0x5147B0, 0x5B037A): slot 5 (0x5147B0) is a search with a mode argument
  that is not analysed yet; slot 10 (0x5B037A) is not a task force function (not yet checked whether it is _purecall).

Shared derived slot 10 (0x516DD0, same five vtables as slot 8): decoded, not ported. Once the retry time at +0x60 has passed it builds a mask of usable bits (0x4B7280 per bit), walks the child list at +0x10 (object id from the word at the child, position from the object's +0x18), calls 0x51D380 to fill a result buffer, then virtual slot 12 (mask) and slot 13 (idx, x, mask, 0). On success it calls 0x5081A0 and sets the next retry time to now + 0x2D + rand(0..31); otherwise now + 0x1E. It always ends with the state machine 0x516260 (rebuilt as `CAITaskForceSquad::RunSubState`, hooked at its address). Update: 0x51D380 is a per-cell search that writes five dwords (20 bytes) to its first argument, the buffer; the size question is settled. Slots 12 and 13 are not shared: per vtable, slot 12 is 0x5B037A (pure, for 0x5F7844), 0x517380 (0x5F78BC), 0x516F40 (0x5F7934), 0x517580 (0x5F7880), 0x5171B0 (0x5F78F8); slot 13 is 0x5B037A (pure, for 0x5F7844), 0x517490, 0x517120, 0x517650, 0x5172B0. So slot 10 needs those ten functions decoded before it can be ported; the pure entries mean that class never reaches the search.

Slot 12 for 0x5F78BC (0x517380, thiscall, one stack argument = mask, ret 8): reads the buffer's counters at +0x0C, +0x10 and +0x14 and makes up to three rolls on the LCG at 0x7D894C (the rolls use thresholds 0x1999 per 10 and the 1/3 table). Each roll sets or clears the bits 0x20, 0x40 and 0x10 of the mask; when bits 0x70 remain set it calls 0x517000 with seven arguments (4, the value at 0x807318, 5, the value at 0x807328, 6, 0x807338, 0x807308, and the mask) and returns its result. Otherwise it returns -1. 0x517000 (partly decoded, the argument mapping is not verified): called with eight stack arguments from slot 12 (4, the value at 0x807318, 5, the value at 0x807338, 6, the value at 0x807308, the value at 0x807328, and the mask). It builds up to four candidate weights, one per bit-index argument, and calls 0x5170A0 (table, weights, count; a cumulative-weight pick that draws one LCG value modulo the total, returns table[pick], or -1 when the total is zero). Re-read of the caller's pushes (eight pushes; the last pushed is the first argument): arg1 = 4, arg2 = the value at 0x807318, arg3 = 5, arg4 = the value at 0x807338, arg5 = 6, arg6 = the value at 0x807308, arg7 = the value at 0x807328, arg8 = the mask (ebx). In 0x517000 the bit tests then read arg5 (6) as a mask and use arg1, arg3 and arg5 as bit indices (4, 5, 6), with values arg2, arg4 and arg6 and arg7 as the fallbacks. This reading is consistent, but it is not yet confirmed by a test. Slot 12 stays blocked until it is.
  Slots 8 (0x50CB00, returns false) and 9 (0x50CB10, returns true) are rebuilt; they are shared stubs of several classes.
- Helpers 0x514870, 0x514910, 0x514A30: they call 0x508400, 0x508230, 0x5082E0, 0x508330 and 0x5082F0, which are not
  analysed (the AI entity lookup of the info records). They stay original.
- CAITaskForceGroup::CreateTaskForce 0x514CD0: calls the factory 0x515060 (not analysed).
- The base task force's member nodes (child list) have no class yet: their links are raw pointers in the header.
- The flag word at +0x38 of CAITaskForce (bit 0x2000 set by 0x514A80, the bits set by 0x514C50 with the global
  0x7D8950 AI tick) is not named; those functions are not rebuilt.

0x515FD0 (derived task force: resolve the current position from the target when the flag 0x2000 at +0x38 is set; uses 0x508160 and 0x509370): ported (hook 0x515FD0). Checkrets 0 mismatches; seed runs identical with it skipped; the specialist run hit it 29 times.
0x515C30 (derived task force: the three targets at +0x54, +0x58, +0x5C set to -1; thiscall, no arguments, plain ret) is ported (hook 0x515C30): checkrets 0 mismatches, seed runs identical with it skipped, specialist run 95 hits.
0x515C60 (derived slot 8 path scan, ported as CAITaskForceDerived::ScanPath, hook S4R_CAITaskForceDerived_ScanPath_515C60; self-tested: 400 trials, 0 mismatches on the null-member, start-on-goal and FindPath-failure exits; the positive-count loop and the true exit are NOT exercised, because FindPath returned 0 for all 144 sweep inputs and 350 probe inputs in the romans1 self-test, for both the rebuilt and the original FindPath, so the test cannot reach them yet): sub 0x68 frame, thiscall, no arguments, returns a bool. It calls vtable slot 11 with -1, reads the first member at +0x10 (its word is the object id, goal = ObjectPackedPosition), then calls FindPath (0x518730, ported) with start +0x3C and flags (+0x38 & 0xF) | 0xA0. The result is read at +0x0C (count, must be positive), +0x10 (index) and +0x14 (a 16-entry ring of packed cells, walked backwards, one cell per pass). A pass adds MapCellDistance (0x5080A0) of the coordinate differences to an accumulator, then tests the nibble of MapCellRecordNibble (0x5080D0) against the mask word 0x807724[flags & 0xF] (read at E+0x18 and used as a mask, so it is read): a set bit continues; the first unmasked cell only sets a flag byte; a later unmasked cell with the accumulator above 0x2D stops. Slot 11 is called again with the stopping cell, and the result is true, when the accumulator is positive.

0x518730 (ported as AStarTiling::FindPath, hook S4R_AStarTiling_FindPath; the analysis below predates the port): a placement search with a frame of 0x81050 bytes (its first instruction calls the stack probe 0x5B0250). Arguments as read: [esp+4] (the output struct, written at +0x08 count, +0x0C a total, +0x10 a 4-bit index, +0x14.. four dwords, +0x54 a flag), [esp+8] the packed start position (x low word, y high word), [esp+C] the packed target position, [esp+10] the flags (bits 0x700 choose a cell table: 0x200 selects the second entry of 0x9A4124). It reads the map width at 0x6829A8, the cell-id words at 0x9A4124, and tests cell records through a callback at 0x518F20 in a search loop. Its later branches (0x518845 onward, the callbacks and the 0x518EE6 exit) are not decoded. Porting needs the whole loop and the frame layout decoded first.
