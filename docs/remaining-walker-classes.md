# Walker classes: subclass overrides still to do (TODO)

Status: the base class `CWalkingBase` is rebuilt (Create, Init, Register/Unregister, Detach, AttachTo,
SetFlagsAndAttach, SetPosition, SpreadJob, GoalCheck, Walk with the state machine and HexDirection). The subclasses
keep their original virtual slots except the ones listed as done below.

Vtables (checked with `rets.py tbl:...`, 2026-12-12; slot numbers are the vtable index):
CWalking (abstract) 0x5F933C, CWalkingBase 0x5F937C, CWalkingNormal 0x5F93C8, CWalkingWorker 0x5F9414,
CWalkingCatapult 0x5F9460, CWalkingShip 0x5F94AC. Kinds (`+0x04`): 0 normal, 1 worker, 3 catapult, 4 ship.
Slot 15 is the kind getter in all four subclasses; slot 14 is the deleting destructor.

## Done in this batch (hooked, see README, the CWalkingWorker/Catapult/Ship/Normal rows)

- Kind getters, slot 15: Normal 0x524DC0, Worker 0x524E40, Catapult 0x524F40, Ship 0x525400.
- Worker: CellFlagClear 0x524E80 [5], RecordValue 0x524EC0 [7]; nested getter `CWalking::ArgLowNibble` 0x5239F0.
- Catapult: CellFlagClear 0x524F80 [5], CellClosed 0x524FA0 [6], RecordValue 0x525040 [7], RecordIndex 0x525070 [16].
- Ship: CellFlagClear 0x525440 [5], CellClosed 0x525470 [6].
- Base slot 8 `CWalking::PendingNextPos` 0x524CC0, slot 13 `CWalking::Priority` 0x524BD0 and slot 9 `CWalking::NextStep`
  0x524D00 (all hooked; the Priority mutation test showed romans1 does not reach Priority; NextStep was not shown to run).
- Not yet confirmed to run in a test (see README): the cell and record overrides of Worker and Catapult.

## Still original

| Slot | Method | Original address | Who | Notes |
|------|--------|------------------|-----|-------|
| 4 | scan | (all four done: base 0x524700 in `CWalking_Scan.cpp`, Catapult 0x525170 in `CWalkingCatapult_Scan.cpp`, Ship 0x5254D0 in `CWalkingShip_Scan.cpp`; the ship's candidate, direction and choice branches are not verified by a test) | Ship | |
| 17 | search wrapper | (done: 0x523A00 and 0x524EE0 in `CWalking_Search.cpp`, hooked) | Normal/Worker | forwards to the CAStar64 search 0x5194B0 on 0x81FE00 / 0x81FDF0 |
| 17 | search | 0x525090 (Catapult), 0x525490 (Ship) | | full functions; Ship calls 0x526D90 (not read yet); Catapult neighbour loop, BUGS row 131 |
| 0 | dump | 0x525A00 (done: `CWalking_Dump.cpp`, hooked; not reached by the test saves) | all | debug dump to an ostream |

## Checks needed when each is done

- Build with 0 mismatches in `tools\checkrets.py`.
- `tools\test\seedrun.ps1` with the new hook skipped and on (romans1, vikings1, mayans1).
- Viking boat test (`tools\test\viking-ship-move.ps1`) for ship slots.
- States 1, 2, 4 and 5 of Walk have never run in any test so far; cover them before trusting the states they use.

## Agreed scope for "walking implemented" (user choice, option 2)

Walking counts as implemented when the walker overrides, the base, Normal, Worker and Catapult functions are rebuilt and
hooked, and the Ship scan is rebuilt. Left original, listed as the gap: the ship search 0x525490 and its registry helpers
(0x526D90, 0x526CF0, 0x526580, 0x5265A0, 0x526660, 0x526AE0, 0x526BB0, 0x526260 and the functions they call, on the tables
0x9F8xxx and 0x9F9xxx); the dump 0x525A00 (original by decision).

## Status (latest)

All walker functions are rebuilt and hooked, the dump 0x525A00 included (`CWalking_Dump.cpp`; no test save reaches it). The ship search 0x525490 and
its checks 0x526D90, 0x526CF0 and 0x526DC0 (`CShipSearch::RemoveAndRegister`, the name is a guess) are rebuilt (CShipSearch, CShipSearch.cpp), and the walker registry update 0x526060 (`CWalking::UpdateRegistration`, CWalking.cpp; the name is a guess; 259 calls on a mayans1 save, 61 on the roundtrip load), with the registry (CShipRegistry,
CShipRegistryLeaves, CShipCoastMap, CShipMark, CShipCoast). Decided and kept: 0x5261B0 uses 10 for the empty list, and
0x526BB0 takes its list as empty (a bug of the original: the list count is the caller's saved EBP). The save and load tests reach the walker
registry update 0x526060; the ship search's registry branches are verified by reading only (see docs/ship-registry-map.md).
