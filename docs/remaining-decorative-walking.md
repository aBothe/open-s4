# Remaining decorative entities and path finding: findings of this run

## Status: what is still open (current, 2026-12-12)

Done and hooked: the decorative destructors and class words (CTree, CPlant, CMushroom, CShadowHerb, CStone, CHive),
CNotifyExceptMushroomfarmer slot 0, the CAStar64 family, CWalkingBase milestones 1 to 4, the kind getters of all four
walker subclasses, the Worker, Catapult and Ship cell and record overrides, and the base slots 8, 9 and 13.

Still original (not rebuilt):

| # | Item | Address(es) | Why open |
|---|------|-------------|----------|
| 1 | Walker scans, slot 4 (base, Catapult, Ship) | 0x524700, 0x525170, 0x5254D0 | next step of the walker family; each is a neighbour scan with its own checks |
| 2 | Search wrappers and searches, slot 17 | 0x523A00 (base), 0x524EE0 (Worker) wrappers; 0x525090 (Catapult), 0x525490 (Ship) searches | the Catapult search has a neighbour loop (BUGS row 131 caller); the Ship search calls 0x526D90, not read yet |
| 3 | Ship helper called by the Ship search | 0x526D90 | not read; needed before 0x525490 can be rebuilt |
| 4 | Dump slot 0 of all walker vtables | 0x525A00 | kept original by decision (stream library) |
| 5 | Decorative classes: constructors, loads, saves, other slots | CTree, CPlant, CMushroom, CShadowHerb, CStone, CHive (ctors and slots 1, 5, 6, 8 ...) | EH frames, stream operators, or not read yet |
| 6 | Caller of CNotifyExceptMushroomfarmer::Filter | 0x42E680 | notify counter at +0x190 of the notifying object; builds the filter on the stack |
| 7 | CAStar64 callers' boundaries | CWalkingBase search callers 0x523A14, 0x524EF4, 0x52512A, 0x5254AF | outside the family, original by design |
| 8 | AStarTiling::FindPath wrapper heaps | 0x51A010, 0x51A060, 0x519F80 | separate non-RTTI class; not in CAStar64 |

Unverified in tests (hooked, but no test showed they run): Worker and Catapult cell and record overrides, the Catapult
CellClosed neighbour test (no catapult test at all), Ship CellFlagClear and CellClosed (only the viking boat test),
base slot 8 PendingNextPos, base slot 9 NextStep, base slot 13 Priority (a mutation of Priority left romans1 identical).
Walk states 1, 2, 4 and 5 have never run in a test.

Test work still to do: a run that destroys a plant, stone or mushroom (exercises the destructor hooks); a counter or
mutation test per hook to confirm it runs; a catapult scenario; covering Walk states 1, 2, 4 and 5.

Details per item: `docs/remaining-walker-classes.md` (walker slots and addresses) and the sections below.

Scope: the decorative family (CTree, CStone, CPlant, CMushroom, CShadowHerb, CHive), CUnique, CNotifyExceptMushroomfarmer,
CWalkingBase and CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult.

## (a) README rows and status

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CTree (`game/objects/CTree.cpp`, namespace `game::simulation`) | ClassWord 0x412C30, ScalarDeleting 0x412C40, Destruct 0x412C60 | rebuilt and hooked, partial class | from the earlier run; not verified in game |
| CPlant, CMushroom, CShadowHerb, CStone, CHive (`game/<Class>.cpp`, `game::simulation`) | ClassWord 0x411AF0 / 0x4114A0 / 0x4121B0 / 0x412730 / 0x410C50; ScalarDeleting 0x411B00 / 0x4114B0 / 0x4121C0 / 0x412740 / 0x410C60; Destruct 0x411BC0 / 0x411560 / 0x4121E0 / 0x4127E0 / 0x410CE0 | rebuilt and hooked, partial classes | build 2012 of 2012 installed, checkrets 0 mismatches, romans1 seed trace identical with the 15 hooks skipped (7 of 7 lines). Not exercised in game: no test destroyed one of these objects. |
| CTree, CPlant, CMushroom, CShadowHerb, CStone, CHive: still original | constructors, loads, saves (slot 1), the other slots (5, 6, 8, ...) | original | not rebuilt: EH frames, stream operators, or not yet read |
| CUnique (vtable 0x5C2218) | slot 0 0x40C510 (ObjectBase::StampValue, the shared stub), slot 1 0x5B037A (_purecall); the rest is data | nothing to rebuild | the only own slot is the shared stub, already rebuilt in ObjectBase; the same vtable as CPersistence's base part (CPersistence.hpp). The data words after slot 1 are not code. |
| CNotifyExceptMushroomfarmer (`game/CNotifyExceptMushroomfarmer.cpp`, namespace `game::simulation`, vtable 0x5C5318) | slot 0 Filter 0x42E700 (hooked); the notifying caller 0x42E680 and the other slots (data) | rebuilt and hooked, slot 0 only | build 2013 of 2013 hooks checked, checkrets 0 mismatches, romans1 seed trace identical with the hook skipped (7 of 7 lines). Not exercised in game: the filter's caller was not triggered in the run. The word at +0x0C (compared with 0x35) is not named (not the role id 0xF). |
| CAStar64Normal, CAStar64Worker, CAStar64Catapult, CAStar64Ship (vtables 0x5F7CCC to 0x5F7CE4) | constructors 0x5186C0, 0x5186E0, 0x518700, 0x518720; setups 0x519C80, 0x519D50, 0x519E80, 0x519F20; callbacks 0x519CA0 to 0x519F60; search 0x5194B0; window 0x519920; visited 0x519B70; back-step 0x519B10; heap 0x51A0D0 and 0x51A120; distance 0x51BCA0 (util::HexDistance) | rebuilt and hooked (game/movement/CAStar64*) | 2036 hooks, checkrets 0 mismatches; romans1 seed trace identical with the family's hooks on and off; the search runs in romans1; self-test 18 of 18 (`S4REBUILD_SELFTEST=astar`). Boundaries: 0x402D70 (object table, original); the CRT thunks 0x5186B0, 0x5186D0, 0x5186F0, 0x518710 (jumps to the constructors) stay original. Not part of CAStar64: AStarTiling::FindPath 0x518730 and its wrapper 0x519F80 with their heaps 0x51A010 and 0x51A060 (a separate non-RTTI class, called from 0x43CDCE, 0x43CE9D, 0x4409E5, 0x440A05, 0x440E6F, 0x465DC7, 0x467ACC); 0x51BCD0 is a float variant of the distance with no caller in the binary (left original). |
| CWalkingBase and its subclass overrides | see the walking section | partly rebuilt: the kind getters and the Worker, Catapult and Ship cell and record overrides are hooked (this batch); the base slots 8, 9, 13, the scans and the searches are still original | `docs/remaining-walker-classes.md` lists them with their addresses |

The decorative family shares one shape, verified on all six classes: slot 0 returns a class word from a game global,
slot 2 is the scalar deleting destructor (`Destruct`, then the pool free when bit 0 is set), and the destructor helper
is the vtable store followed by a jump to the shared interface destructor `CDecoObject::DestructInterface` (0x40D800).
The pool free copies (0x411DE0, 0x411750, 0x4123D0, 0x412960, 0x410F00) are the same instructions as DecoPoolFree
(0x40DD40). The exception is CStone's helper: when the stone cannot be built over (buildOver TooBig) it clears the
terrain byte of its cell (table 0x681E0C) through ObjectBase::CellIndex (0x472930) before the shared destructor.

## (b) BUGS rows

No new bug was found in the decorative classes. Nothing to add.

## (c) Hook names added in this run

CPlant::ClassWord, CPlant::ScalarDeleting, CPlant::Destruct, CMushroom::ClassWord, CMushroom::ScalarDeleting,
CMushroom::Destruct, CShadowHerb::ClassWord, CShadowHerb::ScalarDeleting, CShadowHerb::Destruct, CStone::ClassWord,
CStone::ScalarDeleting, CStone::Destruct, CHive::ClassWord, CHive::ScalarDeleting, CHive::Destruct. They follow the
CTree block at the end of `kHooks` in `main\src\dllmain.cpp`.

## (d) What is still open, and why

- CUnique: nothing of its own to rebuild (see (a)). CNotifyExceptMushroomfarmer: slot 0 is rebuilt; its caller 0x42E680
  (a notify counter at +0x190 of the notifying object, which builds the filter object on the stack) is still original.
- CAStar64 bullet below is an earlier pass's note: the family is rebuilt now (see (a)); kept for the history of the search.
- CWalkingBase (vtable 0x5F937C) is not a decorative class: it is the base of the walking objects, already rebuilt
  in `game/movement/` (README, CWalking.cpp; CWalkingNormal/Worker/Catapult/Ship). The 11 hooks mentioned in the earlier
  notes are the milestone 1 and 2 hooks listed there. Its remaining functions (slot 3 the state machine, slot 4 the scan,
  slot 2 SetPosition) are the next step of that subsystem, not this one.
- CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult (vtables 0x5F7CCC, 0x5F7CD4, 0x5F7CDC, 0x5F7CE4): not
  rebuilt. Found so far: the four vtables overlap in one table (each class's slots are the next ones of the same array,
  with data words between the functions: 0x519C80, 0x519D50, 0x519E80, 0x519F20 are the four functions, and 0x60BBA0,
  0x60BBF0, 0x60BC40 are data); the classes do not dispatch through their vtables as a plain C++ class would. Their
  constructors (around 0x5186C6-0x518726) write the vtables and two callback globals 0x81FE3C and 0x81FE40 (the function
  pointers the search calls), and the search uses the cell tables 0x681CF0 and 0x681DFC and the cell width 0x6829A8. The
  next step is to read the search loop that calls through 0x81FE3C/0x81FE40 (around 0x519735 and 0x51958A) before writing
  any class header.

  Progress in the second run: the constructors store the vtable address into globals (0x81FE00 for Normal at 0x5186C0,
  0x81FDF0 for Worker at 0x5186E0, and so on), so the four "vtables" are not objects with their own slots: they are the
  values the search keeps. The search loop (0x519530-0x51963A) is a Dijkstra-like expansion on a grid: the cell index
  of a neighbour is `(packed >> 7)` times the row width (0x6829A8) plus `(packed & 0x3F)` plus the grid base 0x81F9EC
  (the packed position of the neighbour is the current one plus a delta from the table at 0x5F7C40; this is read from the listing), the
  predicate 0x81FE3C is called with the cell index (al = passable), the callback 0x81FE40 with the cell, the visited
  bit is set in the bitmap at 0x81F9F0, the cell's record (cost and direction) goes to 0x8179E8, and the cell is pushed on
  the open list 0x8079E0 (a min-heap, rebuilt: util::MinHeap, SiftUp 0x51A0D0 and SiftDown 0x51A120). The goal cell is
  0x81F9E8 and the grid base is 0x81F9EC. The delta table at 0x5F7C40 gives the neighbour offsets. Not yet read: the
  full expansion (0x519640-0x519800), the cell callbacks (0x519CA0 etc. read the blocked table 0x681CF0), the two
  neighbour helpers 0x51BCA0 and 0x51A120's callers. Ghidra has no functions in this range (Decomp.java finds none), so
  the listing of dis.py is the source.

  Third pass (the expansion, read from the listing; not rebuilt yet; the meanings marked "inferred" are guesses to check
  in the next batch):
  - The step function is 0x5196C0 (ret 0xC, three arguments; its loop starts at 0x51954D inside the entry code that
    fills the eight neighbour deltas: the table at 0x5F7C40, the cost table at 0x5F7CB0 indexed by the direction).
  - Pop: when the open list 0x8079E0 is not empty, the top item is taken (key at 0x8079EC, value at 0x8079F0 are the
    last two popped), the last item is moved to the top and SiftDown(1) runs (0x51A120, rebuilt).
  - The popped cell's record at 0x8179E8 (indexed by the cell) gets bit 0x80 set (closed); its low 7 bits are the
    direction (0..7) and the 8 neighbours are visited starting at direction-dependent offsets (the `and/sbb/neg` code at
    0x5196D6-0x5196E9 computes the first of six, the loop wraps at 6).
  - Each candidate: its packed position is the current one plus the delta (table 0x5F7C40), it must have no bits in
    0xFFFFE040 (the grid bounds), it must not be the goal (0x81F9E8), the predicate 0x81FE3C is called with the cell index
    (must be nonzero), then the callback 0x81FE40 gives the cost (added to the table entry at 0x5F7CB0 for the direction).
  - Visited test (0x519B70, rebuilt later): a cell is in the visited bitmap (0x81F9F0, bit = cell & 0x1F in word
    cell >> 5); when it is set, the record at 0x8179E8 is compared with the new cost (the high bits of the record hold the
    cost: `shr 8`); when the existing entry is closed (bit 0x80) or the new cost is not lower, the candidate is dropped.
    Otherwise a linear scan of the open list (0x8079E4 and up, 8-byte items) finds the item with the same position and
    the new key is written there.
  - Accept (inferred): the bitmap bit is set, the record gets (cost << 8 | direction), the distance from the cell to the
    goal is computed with 0x51BCA0 (inferred: a distance of the x and y differences, the sign tests of both differences
    select the form) and the cell is pushed with SiftUp.
  - Helper 0x5b043e (called from 0x51BCD0, a float helper) and the float code at 0x51BCD0 are not read yet.
  - The class entries (0x5186C0-0x518730 store the vtable globals) differ in the direction table they use; the search
    loop itself is one code path for all four.
  Correction (fourth pass): 0x5196C0 is not a function start. The expansion is the loop body of the search function that
  starts at 0x5194B0 (thiscall with esi = the object, `ret 0xC`). Facts from that function:
  - It calls the object's virtual slot 0 (`call dword ptr [edx]` with edx = [esi]), which is the class's own setup: for
    Normal that is 0x519C80 (sets the callbacks 0x81FE3C = 0x519CA0 and 0x81FE40 = 0x519CB0 and returns true). So the
    four classes differ in their slot 0, and the search runs the same code for all of them.
  - It calls 0x519920 (cdecl, two arguments: the start and the goal, each a packed position with x in the low word and
    y in the high word; it computes the x and y distances and returns al, nonzero when the search may run). When it
    returns 0 the search returns 0 at once (0x519912).
  - The open list is reset and the start cell is pushed (0x8079E0, 0x8079E4 are cleared at 0x5194A0 before the call),
    then the loop body (0x5194EC to 0x51965C) pops and expands as described above.
  - The "vtables" 0x5F7CCC, 0x5F7CD4, 0x5F7CDC, 0x5F7CE4 therefore are the real vtables of the four classes, whose
    slot 0 is the setup and whose slots 2, 4, 6 are the classes' other virtual functions; the odd slots are data.
  Fifth pass (the setup 0x519920 and the visited test 0x519B70, read in full; not rebuilt):
  - Setup (0x519920, cdecl, args start and goal, each packed as x in the low word, y in the high word): the distances
    dx and dy of start and goal are taken; when `(|dx| | |dy|) >= 0x40` it returns 0 (the search is only on a 64x64
    window). Otherwise the window origin is (min x, min y) of the two and the window base index is `row * width +
    col` (width at 0x6829A8, base stored at 0x81F9EC); the goal in window coordinates goes to 0x81F9E8; the visited
    bitmap at 0x81F9F0 is cleared (0x100 dwords, `rep stosd`); the start cell is marked visited and its record at
    0x8179E4/0x8179E8 is set to direction 8 (no direction, cost 0); the open list is reset (count 0) and the start is
    pushed with the key from 0x51BCA0 (the distance to the goal). Returns 1.
  - Packed cell: row = packed >> 7, column = packed & 0x3F; a position is inside the window when `packed & 0xFFFFE040`
    is zero.
  - Visited test (0x519B70, cdecl-like with the candidate on the stack, returns al): if the bit of the cell is clear,
    return 1 (new cell). Otherwise let old = record >> 8 and new = the candidate's cost: when new >= old return 0; when
    the record's bit 0x80 (closed) is set, return 1 without changing the open list; otherwise (open, cheaper) find the
    item of the open list whose value is the cell (linear scan from the top, 0x519BCC) and move it to the new key
    (the sift up at 0x519C24, inline), then return 1.
  - Back-step (0x519B10, a helper that follows the record's direction from the goal back to the start): reads the
    direction (low 7 bits) of the goal's record, appends it to the output buffer (count byte at [ecx], a 4-bit ring
    index at [ecx+1], the direction bytes at [ecx+2+index]), and moves to the cell `packed + delta[dir]` from the table
    at 0x5F7C4C, until the direction is 6 or more (the start has 8).
  - Still not read: the step's tail (0x5197F8-0x519912: the record write and the open-list push after 0x51BCA0), the goal
    branch (0x5198C0-0x5198E9, which calls the back-step) and the failure path (0x519882). The item layout of the open list
    (which half of the item is the key and which the value) is confirmed only for the pushes at 0x519A8F and 0x519BEE.
  Sixth pass (the step tail, the goal branch and the failure path, read in full; not rebuilt):
  - Step tail (0x5197F8-0x51987E): when the visited test accepts the candidate, the open list gets the new item (count
    +1, the key from the cost at 0x5197F8-0x51980A, the value `(direction << 24) | cell` at 0x519801-0x519817), then
    it is sifted up inline (0x519823-0x519877, the same loop as SiftUp). The candidate's record (cost << 8 | direction)
    was written before the visited test's bit set.
  - Neighbour loop: each popped cell is expanded in three directions, starting at the one before its own direction
    (`ebp = (dir - 1) mod 6`, then `ebp + 1` each time, wrapping at 5); the counter at [esp+0x34] counts the three
    candidates (0x519882-0x519899). When the three are done and the open list is not empty the next cell is popped
    (0x519677, the counter is reset to 3); when it is empty the search fails and returns 0 (0x5198B4).
  - Goal: a candidate equal to the goal (0x81F9E8, checked at 0x519702) is written with `(cost << 8) | direction` and the
    back-step (0x519B10) is called with the output buffer; the search returns 1 (0x5198E9). The same branch at 0x5198C0
    handles the case where the start cell itself is the goal (cost in the record from the setup).
  - Key fact for the rebuild: the item's key is the cost plus the heuristic (0x51BCA0 distance) and its value is
    `(direction << 24) | cell`, so the heap orders by key and the value holds the cell (low 24 bits) and direction.
  Next batch (not started): the loop body from 0x5194EC
  to 0x51965C as one function with the step, the visited test (0x519B70) and the distance (0x51BCA0), then the four
  classes as their vtables. Each step is hooked and checked with a romans1 seed trace.
- The in-game tests of the new hooks are still to be done with a run that destroys a plant, a stone or a mushroom, so
  that the three destructor hooks actually run. The seed comparison only shows that the game with and without them
  behaves the same in romans1.
- The random map test (`tools\test\random-map.ps1`) ran to the end; its check screenshot shows the Game Settings screen
  and not the in-game map, so it does not confirm that the map renders.
