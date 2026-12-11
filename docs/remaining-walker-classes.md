# Walker classes: subclass overrides still to do (TODO)

Status after `feature/walker-classes` (commits 2b7299e, 360d86b, 14c00a8, 3938f42): the base class `CWalkingBase`
is rebuilt (Create, Init, Register/Unregister, Detach, AttachTo, SetFlagsAndAttach, SetPosition, SpreadJob,
GoalCheck, Walk with the state machine and HexDirection). The subclasses keep their original virtual slots.
This file lists those slots so the work can be picked up later. Nothing here is started.

Walker kinds (`+0x04`): 0 normal, 1 worker, 3 catapult, 4 ship. Vtables: normal 0x5F937C, worker 0x5F93C8,
catapult 0x5F9414 (kind 3), ship 0x5F9460 (kind 4), and the fifth one 0x5F94AC (kind not checked yet).

## Worker (kind 1)

| Slot | Method | Original address | Notes |
|------|--------|------------------|-------|
| 5 | CellFlagClear | 0x524E80 | base is 0x523940 |
| 7 | RecordValue | 0x524EC0 | base is 0x5239A0 |
| 17 | search wrapper | 0x524EE0 | wrapper, ecx 0x81FDF0; calls CAStar64 search 0x5194B0 |
| 14 | kind getter | 0x524E40 | returns 1 |

## Catapult (kind 3)

| Slot | Method | Original address | Notes |
|------|--------|------------------|-------|
| 4 | scan | 0x525170 | ret 8; base is 0x524700 |
| 5 | CellFlagClear | 0x524F80 | |
| 6 | CellClosed | 0x524FA0 | base is 0x523960 |
| 7 | RecordValue | 0x525040 | |
| 14 | kind getter | 0x524F40 | |
| 17 | search | 0x525090 | full function, not a wrapper; neighbour loop; BUGS row 131 caller at 0x52512A |

## Ship (kind 4)

| Slot | Method | Original address | Notes |
|------|--------|------------------|-------|
| 4 | scan | 0x5254D0 | ret 8 |
| 5 | CellFlagClear | 0x525440 | |
| 6 | CellClosed | 0x525470 | |
| 15 | kind getter | 0x525400 | |
| 17 | search | 0x525490 | full function; calls 0x526D90 (not read yet) |

Ship branch of Walk (state 6, kind 4) is already rebuilt in `CWalking_Walk.cpp` and ran 8 times in the viking boat test.

## Base class slots not yet rebuilt

| Slot | Method | Original address | Notes |
|------|--------|------------------|-------|
| 8 | unknown | 0x524CC0 | |
| 9 | unknown | 0x524D00 | calls FindPath 0x518730 |
| 13 | unknown | 0x524BD0 | base; ret 4 |
| 0 | dump | 0x525A00 | kept original by decision |

## Checks needed when each is done

- Build with 0 mismatches in `tools\checkrets.py`.
- `tools\test\seedrun.ps1` with the new hook skipped and on (romans1, vikings1, mayans1).
- Viking boat test (`tools\test\viking-ship-move.ps1`) for ship slots.
- States 1, 2, 4 and 5 of Walk have never run in any test so far; cover them before trusting the states they use.
