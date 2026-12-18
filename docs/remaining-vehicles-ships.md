# Vehicles, ships and catapults: survey and status

Status of the group of this round (IEntity, IMovingEntity, IFlyingEntity, IAnimatedEntity, IDecoObject, CVehicle,
CVehicleInfoMgr, the catapults, ships, ferries, Manakopter, Wheeler, CCart, CWarriorBehavior, CTowerSoldier).

No class of the group is rebuilt in this round. This file records the survey that a later round needs: the
RTTI vtables, the vtable slots, the shared stubs that are already hooked by ObjectBase, and the reason each class
is left out. Every address below comes from `tools\rtti.py` and `tools\rets.py tbl:`; the constructor locations
are the instructions that store the vtable pointer (`tools\findptr.py`), not verified constructor functions.

## (a) Rows for README (class, vtable, status, what was checked)

| Class | RTTI vtable (primary) | Other vtables | Status | Checked |
|-------|----------------------|---------------|--------|---------|
| IEntity | 0x5CBEE0 | - | left out (interface) | slots: 0 StampValue 0x40C510 (hooked, ObjectBase), 1 0x472720, 2 0x472550, 3 0x472840, 4 0x40D6D0, 5 0x5B037A |
| IMovingEntity | 0x5CC494 | - | left out (interface; MovingEntity side hooked) | slots 1 0x479EC0, 2 0x479CB0 (hooked), 3 0x472840, 4 0x40D6D0, 5 0x5B037A, 8 0x4728D0; MovingEntity::WalkerSlot6 (0x47A040, the walker's slot 6 with one argument; hooked, 230 hits on the mayans1 save) |
| IFlyingEntity | 0x5CB9BC | - | left out (interface) | slots 1 0x46EB10, 2 0x46E970, 4 0x46EC80 |
| IAnimatedEntity | 0x5C2530 | - | left out (interface) | slots 1 0x470B10, 2 0x40D8F0, 4 0x40D6D0 |
| IDecoObject | 0x5C24AC | - | left out (interface; CDecoObject side hooked) | slots 1 0x40D9A0, 2 0x40D750 |
| CVehicle | 0x5CA9AC | - | left out (see below) | slots 1 0x469610, 2 0x469230, 3 0x469980, 4 0x469C70, 5 0x5B037A, 16 0x46AA40; slots 43 and 44 (0x4637C0 and 0x4637D0, SetField14Bit2000 and ClearField14Bit2000, hooked; the names are guesses; no hit in the allowed tests); slots 41 and 42 (0x46AA20 and 0x46AA60, AppendOwnIdNode and NotifyListSlot20, hooked; the names are guesses; no hit in the allowed tests); slot 46 (0x469DC0, DrawSprite, hooked) and slot 52 (0x469E30, ReadByte6B, hooked, the +0x6B field is unnamed); slot 51 (0x469E20, HasByte6B, hooked; 173 hits on the walk-test load) and slot 53 (0x469E40, DecrementByte6B, hooked; no hit); slot 35 (0x4674B0, GetPositionPacked, hooked; no hit); slots 30 (0x469D80, NoOpSlot30), 31 (0x469D90, NoOpSlot31) and 32 (0x469D70, NoOpSlot32), empty bodies, hooked; no hit (the slot numbers were checked against the vtable bytes); slots 33 (0x469DA0) and 34 (0x469DB0), NoOpSlot33 and NoOpSlot34, empty bodies, hooked; no hit; slot 39 (0x469E50, AddByte6B, adds to the byte at +0x6B capped by the type data at +0x54; hooked; no hit); slot 37 (0x469220, NoOpSlot37, empty body, hooked; no hit); the names are guesses |
| CVehicleInfoMgr | 0x5CB158 | - | left out (see below) | slot 0 0x46C790 (the manager's init, clears 0x2B2 dwords at 0x7320C8); slots 1-7 are constants (1, 1, 1, 8, 16, 16, 16) |
| CCart | 0x5C9B78 | - | partly rebuilt: slot 30 CreditGarrisonPlan (0x462480), slot 33 AddGarrisonPlanRequest (0x4624E0), slot 34 TakeGarrisonPlanAmount (0x462560), HasGarrisonSlotKind2F (0x461F50), HasGarrisonSlotKind1 (0x461FA0), HasRemovableGarrisonSlot (0x4620D0), ReleaseGarrisonSlot (0x462010), LockGarrisonSlot (0x461DF0), MoveTo (0x462C20) and TestKindAndNoDirectDamage (0x462C50) (no slot; 0x469D90 and 0x469D70 are ret 4 stubs called by address), slot 0 ReadGlobal62C114 (0x45FA50; it reads the global 0x62C114, which is still unnamed), slot 2 DeletingDestructor (0x45FA60, the body 0x45FA90 stays original), slot 26 ClearEvents (0x471340, on MovingEntity's events, shared by the vehicle vtables), slot 27 HandleEvent (0x4611C0), slot 36 Step (0x460DF0), slot 43 UpdateStateFlags (0x462B60), slot 44 ClearStateFlags (0x462C00), CountersWithinLimits (0x4615C0), ReleaseGarrisonSlotAndNotify (0x461FF0), ApplyCurrentRecord (slot 47, 0x460A30), NotifyObjectReleased (0x46AA40), DrawSprite (slot 46, 0x460D70; the name is a guess; it draws through GfxGetImage30 and has no hit in the allowed tests, as no cart is on screen); ServeGarrisonPlans (0x4623A0) is called by Step | 58 slots (0 to 57), 0x40D6E0 .. 0x472A60; slot 37 (0x460EE0) has an SEH frame and is not rebuilt |
| CCatapult | 0x5C9D58 | 0x5C9D40 (offset 176) | left out (see below) | base of the catapults |
| CRomanCatapult | 0x5C9E5C | 0x5C9E44 (offset 176) | left out | |
| CVikingCatapult | 0x5C9F60 | 0x5C9F48 (offset 176) | left out | |
| CTrojanCatapult | 0x5CA168 | 0x5CA150 (offset 176) | left out | |
| CMayaCatapult | 0x5CA064 | 0x5CA04C (offset 176) | left out | |
| CShip | 0x5CA4E4 | - | left out (see below) | 12 slots: 1 0x4675A0, 2 0x4674E0, 3 0x469980, 5 0x467600, 8 0x46AAD0 |
| CWarShip | 0x5CB250 | 0x5CB238 (offset 168) | left out | |
| CRomanWarShip | 0x5CB34C | 0x5CB334 (offset 168) | left out | |
| CVikingWarShip | 0x5CB448 | 0x5CB430 (offset 168) | left out | |
| CTrojanWarShip | 0x5CB640 | 0x5CB628 (offset 168) | left out | |
| CMayaWarShip | 0x5CB544 | 0x5CB52C (offset 168) | left out | |
| CFerryShip | 0x5CA328 | - | left out | |
| CTransportShip | 0x5CA698 | - | left out | 4 slots: 0 0x467ED0, 1 0x4682C0, 2 0x467EE0, 3 0x469980 |
| CManakopter | 0x5CBBE4 | - | left out (see below) | 20 slots, 0x46F830 .. |
| CWheeler | 0x5CB800 | rebuilt: StepAndDraw (5), DeletingDestructor (2), Write (1), ConstructForLoad (0x46DF80) | slot 4 0x46E0D0 hooked; base loader 0x469300 and base writer 0x469610 by address | 12 slots: 1 0x46E030, 2 0x46DF60, 4 0x46E0D0, 5 0x46E5E0 |
| CWarriorBehavior | 0x5CC704 | - | left out (see below) | slot 0 0x47B350 (shared stub), slots 1-4 0x5B037A, slot 5 constant 1 |
| CTowerSoldier | 0x5C9A1C | - | left out (see below) | 12 slots: 0 0x45E870, 1 0x45E990, 2 0x45E880, 3 0x45EA60, 4 0x458F20 (settler-role base step), 5 0x45EA90 |

Checked for every row: the RTTI entry and the vtable slots listed above. The shared stubs (0x472890, 0x472910,
0x40D6E0, 0x472A60, 0x472A50, 0x472950, 0x472960, 0x4729B0, 0x40D6F0, 0x472A10, 0x472A20, 0x472A70, 0x40C510)
are already hooked in `dllmain.cpp` as ObjectBase functions and are not hooked again.

## Why each class is left out

- All of them: the functions of each class (constructor, loader, saver, tick, the 12 to 20 vtable slots and
  their helpers) were not read in this round. A class needs every one of them rebuilt or named as an external
  boundary before it counts as done; the time of this round went into the survey.
- The interfaces (IEntity, IMovingEntity, IFlyingEntity, IAnimatedEntity, IDecoObject): their slots are shared
  stubs (0x40C510, 0x472840, 0x40D6D0, 0x5B037A) that are either hooked as ObjectBase or are the pure-virtual
  stub 0x5B037A (the `_purecall` path). Their boundary is the vtable list above; no code of their own was rebuilt.
- The catapults, warships and CWarriorBehavior: checked in the constructors (this round, 2026-12-13). The catapult
  constructor 0x463700 stores its own vtable 0x5C9D58 at `[esi]`, then `lea edi, [esi+0xB0]` and stores the mixin vtable
  0x5C9D40 at `[edi]`, then calls the base init 0x47B350 on `edi`. The warship constructor (0x46CEC0 region) does the same
  with `[esi]` = 0x5CB250 and `[edi]` = 0x5CB238, where `edi = esi+0xA8`. So the mixin is a sub-object at +0xB0 / +0xA8.
  Correction to the survey above: the mixin vtables are NOT CWarriorBehavior's 0x5CC704. Each owner has its own mixin
  vtable with real overrides in slots 1-4 (catapult: 0x4641E0, 0x464190, 0x464210, 0x464250; warship: 0x46D4F0,
  0x46D4C0, 0x46D520, 0x46D560), not 0x5B037A. Slot 0 is 0x47B350 in both (shared, called from the constructors),
  slot 6 is 0x40C510 (ObjectBase, hooked), slot 7 is 0x463940 (catapult) / 0x46D060 (warship). Slot 5 points to
  0x6070C8 (catapult) / 0x607528 (warship), where the bytes are zero: not code. Either the vtable is shorter, or the
  slot is data; check it before counting it. The mixin's helpers are the functions the slots call: 0x46A310, 0x46A280,
  0x46A250, 0x46A420, 0x470C70, 0x449050, 0x446730, 0x46E030 (the owner-side calls use `[esi-0x5C]`, `[esi-0x98]`,
  `[edi+0x1C]`, `[esi+0x64]` with the owner at `this-0xB0`). None of these is rebuilt yet, so every mixin slot is still
  original and no CWarriorBehavior function was written in this round.
- CTowerSoldier: its loader (around 0x45E8B0) reads its fields from a `std::istream` through MSVCP60 imports and
  has an EH frame (`0x5B3C28`, `0x5B0280` throw). Slot 4 is the settler-role base step 0x458F20, so it belongs with
  the settler roles, not with the vehicles; check the role round before taking it.
- CCart, CManakopter, CVehicle, CVehicleInfoMgr: the constructors and loaders use the same EH-frame pattern and
  large field sets; CVehicleInfoMgr 0x46C790 clears a table of 0x2B2 dwords and iterates the list at 0x5CB060
  (0x0C-byte entries), which needs the table layout first.

## (b) Bugs found

None in this round.

## (c) Hook names added

None. `kHooks` was not changed in this round.

## (d) Still original

Every function of the group listed above. The reason for each class is in the section "Why each class is left out".

Suggested order for the next round: CWarriorBehavior (the mixin layout, verified in the catapult and warship
constructors), CVehicle (base of the carts, Manakopter and Wheeler), then CVehicleInfoMgr, then the derived ones.

## Read-only notes, 2026-12-13 (no game run, no code change)

The owner-side helpers the catapult mixin calls (the owner is ObjectBase at offset 0 of the catapult, `this-0xB0` from the mixin):

- 0x46A420 (thiscall, ret 0): walks a list of 0x18-byte records between `[+0x8C]` (begin) and `[+0x90]` (end); the count is
  `(end-begin)/24` (the `0x2AAAAAAB` multiply and `sar 2`). If `[+0x6C]` (a byte) is below the count it returns through
  0x46A4FF; otherwise it copies the first record's fields into the list's head: byte +4, bytes +5..+9, words +0xA..+0x12,
  byte +0x14, +0x15 (the record layout is fixed by these moves). Callers: the mixin slot 1 and the owner helper 0x46A310.
- 0x46A250 (thiscall, ret 4; the owner): stores the word argument at `+0x26`, clears the bytes `+0x24` and `+0x68`, then
  `+0x69 = 0x586100(manager 0xA32A1C, (+0x20 & 0xF))` (0x586100 is ret 8, original). Called from the mixin slot 3 (0x464210).
- 0x46A280 (thiscall, ret 4): the owner's position-to-cell helper: the table entry at `0x738A4C[arg]` gives a rectangle, the
  difference of its corners goes to 0x51BBE0 (ret 0), then 0x46A0E0 (ret 4) and a call through `0xA32A28`'s slot at +0x20.
- 0x470C70 (SetTaskByManager, hooked) and 0x470CA0 (ClearTaskByManager, hooked, see README): the task helpers of ObjectBase.

Status: none of these four owner helpers is rebuilt. Each needs a test that reaches it (the catapult fight, see the map the
user is building), so they are not started without one.

Status of the catapult mixin (2026-12-17): slots 1, 2 and 3 (0x4641E0, 0x464190, 0x464210) are rebuilt as
`game::simulation::CCatapultMixin` (`main/src/game/objects/CCatapultMixin.cpp`). Slot 4 (0x464250) is not. The class name
is a guess: the mixin is shared by all five catapult classes. The hooks install (3289 of 3289) and pass checkrets with 0
mismatches. The romans1 batch test does not reach them (the S4REBUILD_COUNT log has no hits), so they are not exercised
in play yet. Their owner helpers (0x46A310, 0x46A280, 0x46A250, 0x470C70) are already hooked and are called by these slots.

Status of the warship mixin (2026-12-17): slots 1, 2 and 3 (0x46D4F0, 0x46D4C0, 0x46D520) are rebuilt as
`game::simulation::CWarShipMixin` (`main/src/game/objects/CWarShipMixin.cpp`, owner at this-0xA8). Slot 4 (0x46D560) is not:
it calls 0x46A420 on owner+0x50, not on the owner. The hooks install (3292 of 3292 with the catapult ones) and pass checkrets
with 0 mismatches. In the romans1 batch test slot 2 is exercised (260 hits); slots 1 and 3 get no hits, so they are not
exercised yet. The batch log also has about 100 `CRASH exception 0xE06D7363` lines (C++ throws, first-chance). The control
run with the three warship hooks skipped has the same 100, so they do not come from these hooks.

Status after the next batch (2026-12-17, install 3295 of 3295, checkrets 0 mismatches):
- Catapult mixin slot 4 (0x464250) is rebuilt. It calls the donkey helper 0x449050 (not rebuilt, called by its address) for
  role id 0x14, and CCarrierRole::SetSettlerTarget (0x446730, rebuilt) for role id 1. Then it steps the owner's record ring.
  The helper 0x449050 belongs to CDonkeyRole (a call-site gate on role id 0x14); it is rebuilt below.
- CCatapult (the base, primary vtable 0x5C9D58, new header game/objects/CCatapult.hpp) has three rebuilt slots: 31 (0x463DD0)
  and 34 (0x463DE0), both store 0 at +0xCC (the target index the mixin reads), and 57 (0x463800), which returns the constant 4
  (slot 33, not rebuilt, reads it). Slot 2 (0x463810, the deleting destructor) is rebuilt too: it stores the catapult vtable
  0x5C9D58 and the mixin vtable 0x5C9D40 at +0xB0, calls CVehicle::DestroyBase (0x469250), then frees on bit 0 of the flags.
  It is built and checkrets-clean (3302 hooks, 0 mismatches) but not yet run in a test; the next romans1 run covers it.
  The rest of the class is not rebuilt. In the romans1 test (install 3301 of 3301, checkrets
  0 mismatches) they are not exercised: no hits.
- CVehicle::FindOwnedNeighbour (0x4640D0, the neighbour search by owner reference, a helper of the catapult slot 36 chain)
  is rebuilt: 0 when the low nibble of +0x20 is 1; else the first of 91 neighbour cells whose object (via the hooked
  0x402DB0) matches the owner reference at [+0x60]+0x50 and has a positive virtual slot 10. Built, checkrets 3303 hooks,
  0 mismatches. Not yet exercised in a test run.
  Batch test of 2026-12-18 (log b340, romans1): install 3304 of 3304, checkrets 0 mismatches, normal exit, the same 100 CRASH
  lines, only warship slot 2 gets hits (259). The catapult destructor (0x463810), FindOwnedNeighbour (0x4640D0) and
  CPile::TakeAmount (0x41A560, the house worker's take of one item, the reverse of AddAmount, rebuilt in CPile.cpp) are built
  and checkrets-clean but not exercised on this map.
  CCatapult::LoadFromNeighbourPile (0x463B30, thiscall, ret 0; the catapult takes a load from the owner's pile): rebuilt.
  It returns when the flag byte at +0xC8 is 0 or when the load at +0x6B is at capacity (the block's +0x54); else it finds
  the neighbour pile with FindOwnedNeighbour, takes count = (constant * free) / constant, capped by the room left, calls
  CPile::TakeAmount on it, and adds scale * count to +0x6B. Built, checkrets 3305 hooks, 0 mismatches. Run on
  1-walk-catapult-test (loadsave.ps1, S4REBUILD_COUNT=1): 12 hits, no access violation, normal exit, 100 CRASH lines
  as before.
  CCatapult::FindNeighbourCell (slot 35, 0x4643B0, thiscall, ret 8; the two arguments are not read): rebuilt. It walks six
  cells of the 0x66E6EC ring from the byte at +0x44 modulo 6 around the position at +0x18 and returns the packed (y << 16) + x
  of the first cell that is empty or holds an object of a non-zero kind (grid 0x681E08, width 0x6829A8); else 0. Built,
  checkrets 3305 hooks, 0 mismatches. Both catapult saves load with a normal exit; neither reaches the function, so it is
  verified by reading only.
  CCatapult::Slot3 (slot 3, 0x463910, thiscall, ret 0): rebuilt. It calls the mixin's slot 0 (mixin at +0xB0 as ecx; arguments
  this, the dword at +0xBC and the dword at +0xC0; the callee pops them) and then CVehicle::SetTypeRecordAndRegister (0x469980).
  Checkrets 3306 hooks, 0 mismatches. Batch romans1 (install and random map with hit counts): no access violation, normal
  exit, 100 CRASH lines (the baseline first-chance exceptions). Slot3 gets hits in both catapult saves.
  CCatapult::Slot47 (slot 47, 0x463FE0, thiscall, ret 0): rebuilt. It calls CVehicle::ApplyRecord(null) (0x46A3B0), then picks
  the mixin's slot 0 call from the 24-byte entry before +0x8C (index count-1, byte +0x6C) by the entry's kind byte (6, 7, 8 or
  other), and ends with the virtual slot 36 (0x463F60, not rebuilt). Checkrets 3307 hooks, 0 mismatches. Both catapult saves
  load with a normal exit and no access violation; neither reaches it (no hits), so it is verified by reading only.
  Helpers for the open slot 5 (0x463B00, calls 0x46E5E0 and 0x463AA0/0x4639F0): CCatapult::RatioTableEntry (0x463AA0) and
  CCatapult::LevelTableEntry (0x4639F0, which calls 0x4B72F0 at its original address, not rebuilt) are rebuilt; names are guesses.
  Batch (3 additions, checkrets 3309 hooks, 0 mismatches): both catapult saves and romans1 exit normally with no access
  violation (romans1 100 CRASH lines, the baseline); the random map passes. None of the three new functions gets hits in these
  saves, so they are verified by reading only.
  CCatapult::Slot5 (slot 5, 0x463B00, thiscall, ret 0): rebuilt. It calls CWheeler::StepAndDraw (0x46E5E0) on this, then when
  bit 0x200 of +0x14 is set stores the two helper bytes at 0x732CAC and 0x732CAD, and returns 0x732C98. Checkrets 3310 hooks,
  0 mismatches. It runs in the saves: 242 hits in 4-cataship-attac and 480 in 1-walk-catapult-test, both with a normal exit
  and no access violation.
  CCatapult::AccumulateStep (0x46E780, thiscall, ret 4, one unused argument; name a guess): rebuilt. It calls the virtual slot 10 of this;
  when the result is below the dword at +0x30 of the record at +0x60, it adds the byte at 0x732BB0 to the byte at +0x21. Checkrets 3312 hooks.
  CVehicle::FindNearbyWord0C17 (0x46E6F0, thiscall, ret 0; name a guess): rebuilt. It scans the 465 neighbour pairs of the table at 0x5F8130 over the grid
  0x681E08 (width 0x6829A8), calls the cdecl helper 0x402D90 on a non-zero cell word, and returns the first id whose word +0x0C is 0x17. The meaning of
  that word (0x17) is not established; it may be a building kind or a settler role. Batch: both catapult saves and romans1 exit normally with no access violation; random map passes.
  CCatapult::Slot36 (slot 36, 0x463F60, thiscall, ret 0; name a guess): rebuilt. It is the per-tick routine: the gate on the counter at 0xA32A04 calls LoadFromNeighbourPile, FindNearbyWord0C17 and AccumulateStep(id); then slot 51 and the mixin call 0x47BC10 (ret 0xC, not rebuilt) with (this, edi, flags). Checkrets ok; 80 hits in 4-cataship-attac, 230 in 1-walk-catapult-test, normal exits.
  CCatapult::Slot33 (slot 33, 0x463DF0, thiscall, ret 8; name a guess): rebuilt; no hits in the two catapult saves or romans1. CWarShip::ClassConstant (slot 55 of CWarShip 0x5CB250, 0x46CF30, returns 4): rebuilt in the new CWarShip.hpp; no hits in these runs. Catapult slot 4 (0x4639E0) is a jmp to the hooked NotifyOwnerObject (0x46E0D0), so it is not rebuilt separately. Warship (CWarShip 0x5CB250, new CWarShip.hpp): slot 0 (0x46CF20, CWarShip::GlobalWord62C50C, returns the dword at 0x62C50C; the global is not referenced elsewhere yet); slot 5 (0x46D290, CWarShip::Slot5, the shape of the catapult Slot5, with raw calls to 0x467600, 0x467D30 and 0x46D1F0); slot 27 (0x46D1B0, CWarShip::Slot27, an object check that calls 0x46D570 and 0x46A8F0 by address); slot 36 (0x46D2C0, CWarShip::Slot36, the warship per-tick routine: the catapult Slot36 shape with the threshold at +0xA4 and the constant at 0x5CA4DC, calling 0x46D630 and 0x47BC10 by address, and the rebuilt 0x467C70 and 0x467D00); slot 2 (0x46CF40, CWarShip::DeletingDestructor, which calls the new CWarShip::DtorBody (0x46CF60: stores the warship vtable and the mixin vtable at +0xA8, then the CShip dtor 0x467500) and the pool push 0x46D170 by address). Slot 63 (0x46D850, CWarShip::GlobalWord62C510 returns the dword at 0x62C510; the name is a guess, the second such getter after 0x62C50C) is rebuilt too; no hits in the cataship save. Catapult slot 27 (0x463E20, CCatapult::ConvertEventIntoGoal, one stack argument, the entity event, ret 4) is rebuilt: the position test 0x4642F0, the object at +0xCC with kind 1 (word 0x3C calls 0x449050; word 1 sends a slot-20 event built from the cell record), then the base handler 0x46E230; the SEH frame is not reproduced (its only unwind action is a no-op for this function) and the eax from 0x46E230 is not returned. Object kind 1 and the words 0x3C and 1 are guesses from the uses. Checkrets 3323 hooks, 0 mismatches; no hits in the cataship save (checked with S4REBUILD_COUNT=1). Catapult slot 56 (0x464460, CCatapult::Slot56, one stack argument, ret 4) is rebuilt: it calls CCart::HandleObjectReached (0x46E100) first, then does the same object-and-cell event as slot 27 when the dword +0xA8 is above zero; the name is a guess, the meaning of +0xA8 is not established, and the SEH frame is not reproduced. Checkrets 3324 hooks, 0 mismatches; no hits in the cataship save. Checkrets 3318 hooks, 0 mismatches; the batch (both catapult saves, romans1, random map) exits normally; these warship hooks were checked by bytes and return convention, not by hit counts. 
  CSettler::HealthCap (0x454810, CSettler vtable 0x5C8238 slot 11, thiscall, ret 0): rebuilt and HOOKED (prologue checked by checkrets). Not reached in the cataship or romans1 runs (S4REBUILD_COUNT). Reads the byte at 0x72E14A + 4*(11*word0C + 770*(byte20 & 0xF)); no calls. The name comes from the comment in CreateAndPlace. Safe to hook from the disassembly; not yet exercised in game.
  CCart::SearchFreeCellSecondRing (0x45FC90, CCart vtable 0x5C9B78 slot 57, thiscall, ret 8): rebuilt and HOOKED (prologue checked). Not reached in the cataship or romans1 runs. It is the ring search of SearchFreeCell (0x45FBD0) with no gate on bit 0x2000000 and the offset index 2*((q+3)%6)+0x11. Its caller is not identified; check that the slot is reached at runtime before hooking.
  Catapult vtable scan: slot 4 (0x4639E0) is a 5-byte `jmp` to NotifyOwnerObject (0x46E0D0, already rebuilt and hooked), so it is covered. Slot 1 is the debug print above. The warship vtable (0x5CB250) has only its debug-print slot 1 left open. The next work is on other classes.
  The catapult virtual slot 36 (0x463F60) is rebuilt (see above). Slot 1 (0x463940) is a debug print through MSVC6 ostream calls with no game logic; it is deliberately not rebuilt,
  like the warship slot 1 debug print. The constructor CCatapult::Construct (0x463700) is rebuilt but NOT hooked: its SEH unwind cleanup is not reproduced, and the base 0x46DEA0 is the CWheeler constructor (vtable 0x5CB800; CWheeler adds no fields to CVehicle, so the layout is the same). The C++ base should be CWheeler; that change is not made yet.
- Donkey slots and helpers rebuilt in the batch of 2026-12-17 (install 3298 of 3298, checkrets 0 mismatches): the deleting
  destructor (slot 2, 0x4480E0; stores the ISettlerRole vtable 0x5C67A8, then frees when bit 0 is set) and the table check
  0x448D00 (CDonkeyRole::HasTableEntry, true when one of the two 12-byte entries at +0x54 is non-zero). romans1 gives no hits
  for them, so they are not exercised. Still open: slot 17 (0x4485E0) needs 0x4742F0 and the object's slot 28; slot 33
  (0x4493D0) has an SEH frame and copies a block to a global; the load constructor 0x448110 reads through an MSVCP istream;
  slot 9 (0x448A90) needs 0x449370 and the job manager at +0x58.
- Donkey helper 0x449050 is rebuilt as CDonkeyRole::SetTargetPos (a member, not in a vtable). The +0x4C word and the +0x2F
  byte are the fields Construct zeroes; the walk calls MovingEntity::WalkTo (0x479FD0, rebuilt) and the slot 4 call is
  BaseStepBody (0x458F20, rebuilt). The catapult slot 4 now calls the member instead of the raw address. Not exercised yet.
- Sweep for the misread immediate (Slot4 type): every kHooks entry (3106 entries, 3102 distinct addresses) was disassembled at its first instruction. Only three start with an ecx adjustment: 0x46D560 (fixed, -0xA8), 0x5193D0 (`sub ecx, 0`, a no-op, fine) and 0x58A6B0 (CFileEx::Delete, `add ecx, -0x50`, the adjustor for the sub-object; FX subtracts 0x50, so the rebuild matches). No other mismatch was found. checkrets reports 3325 hooks, about 220 more than the kHooks table holds; the source of the extra checks is not yet identified.
- CWarShip::Slot47 (0x46D340, slot 47, ret 0): rebuilt as a member and HOOKED. Trace check on 4-cataship-attac: 12 tick lines, identical with and without the hook (S4REBUILD_SKIP); the function ran once in that save, so the check is thin. vikings1 never reaches it. The jump table at +0x8C routes kinds 6, 7, 8, 10 and 36 to
  mixin slot 0 and the slot-36 call; the default path calls mixin slot 0 with (this, -1, 0). Kind 36 calls 0x46C350 on the table at 0x731EF8 and
  returns. Names of the record fields and of 0x46C350 are guesses. Kinds 6 to 10 and 36 are not exercised by the test save yet.
- Warship mixin slot 4 (0x46D560): rebuilt and hooked again. The earlier crash in the cataship save came from a misread immediate: the original
  `add ecx, 0xFFFFFF58` is -0xA8 (the owner offset), but the rebuild used -0x58, so it stepped owner+0x50, which is not an object. The body now
  steps the owner (OwnerOf). With the hook: 4-cataship-attac 3 of 3 normal exits (was 3 of 3 crashes); 1-walk-catapult-test normal exit; checkrets 3325 hooks, 0 mismatches.
  The class at owner+0x50 is unknown.
- romans1: only warship slot 2 is hit (260). The catapult slot 4, the carrier function and warship slots 1, 3 and 4 get no
  hits, so they are not exercised in play.
