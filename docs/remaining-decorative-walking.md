# Remaining decorative entities and path finding: findings of this run

Scope: the decorative family (CTree, CStone, CPlant, CMushroom, CShadowHerb, CHive), CUnique, CNotifyExceptMushroomfarmer,
CWalkingBase and CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult.

## (a) README rows and status

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CTree (`game/CTree.cpp`, namespace `game::simulation`) | ClassWord 0x412C30, ScalarDeleting 0x412C40, Destruct 0x412C60 | rebuilt and hooked, partial class | from the earlier run; not verified in game |
| CPlant, CMushroom, CShadowHerb, CStone, CHive (`game/<Class>.cpp`, `game::simulation`) | ClassWord 0x411AF0 / 0x4114A0 / 0x4121B0 / 0x412730 / 0x410C50; ScalarDeleting 0x411B00 / 0x4114B0 / 0x4121C0 / 0x412740 / 0x410C60; Destruct 0x411BC0 / 0x411560 / 0x4121E0 / 0x4127E0 / 0x410CE0 | rebuilt and hooked, partial classes | build 2012 of 2012 installed, checkrets 0 mismatches, romans1 seed trace identical with the 15 hooks skipped (7 of 7 lines). Not exercised in game: no test destroyed one of these objects. |
| CTree, CPlant, CMushroom, CShadowHerb, CStone, CHive: still original | constructors, loads, saves (slot 1), the other slots (5, 6, 8, ...) | original | not rebuilt: EH frames, stream operators, or not yet read |
| CUnique (vtable 0x5C2218) | slots 0 0x40C510, 1 0x5B037A (CRT), 2 0x6054C0 | not started | the vtable holds data words after the slots (1, 6, 8, 16, ...): only the real slots may be rebuilt |
| CNotifyExceptMushroomfarmer (vtable 0x5C5318) | slot 0 0x42E700 | not started | a small predicate; still to be verified |
| CWalkingBase, CAStar64* | see below | not started in this run | |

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

- CUnique and CNotifyExceptMushroomfarmer: not started (see (a)).
- CWalkingBase (vtable 0x5F937C) is not a decorative class: it is the base of the walking objects, already rebuilt
  in `game/movement/` (README, CWalking.cpp; CWalkingNormal/Worker/Catapult/Ship). The 11 hooks mentioned in the earlier
  notes are the milestone 1 and 2 hooks listed there. Its remaining functions (slot 3 the state machine, slot 4 the scan,
  slot 2 SetPosition) are the next step of that subsystem, not this one.
- CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult (0x5F7CCC-0x5F7CE4): not analysed in this run.
- The in-game tests of the new hooks are still to be done with a run that destroys a plant, a stone or a mushroom, so
  that the three destructor hooks actually run. The seed comparison only shows that the game with and without them
  behaves the same in romans1.
- The random map test (`tools\test\random-map.ps1`) ran to the end; its check screenshot shows the Game Settings screen
  and not the in-game map, so it does not confirm that the map renders.
