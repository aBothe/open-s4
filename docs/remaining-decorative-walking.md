# Remaining decorative entities and path finding: findings of this run

Scope: CTree, CStone, CPlant, CMushroom, CShadowHerb, CHive, CUnique, CNotifyExceptMushroomfarmer, CWalkingBase,
CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult. Only CTree was rebuilt in this run (partly, see (d)).
The other classes are still original. The in-game tests are still to be done (the game was not run in this run).

## (a) README rows

| Class | Functions and addresses | Status | What was checked |
|---|---|---|---|
| CTree (`game/CTree.hpp`, `game/CTree.cpp`, namespace `game::simulation`) | ClassWord 0x412C30 (slot 0), ScalarDeleting 0x412C40 (slot 2), Destruct 0x412C60 (helper) | rebuilt and hooked, partial class | RTTI and vtable 0x5C2E44 (tools\rtti.py, tools\rets.py); disassembly of the three functions; hook bytes from the exe with pefile; checkrets 0 mismatches. Not verified in game. |
| CTree, still original | constructor 0x412C70 (SEH frame, stream and interface constructor), load 0x412D00 (SEH frame, MSVCP60 istream operators, throws), save 0x412DC0 (MSVCP60 ostream operators), slots 5 0x412F20 and 6 0x413230 and the rest | original | not rebuilt: EH frames or stream operator sequences not yet read in full |

The decorative family (CTree, CStone, CPlant, CMushroom, CShadowHerb, CHive) shares one shape: slot 0 returns a class
word from a game global, slot 1 is a save that calls SaveInterface 0x40D9A0 and then writes bool/int fields with the
ostream operators, slot 2 is the scalar deleting destructor (Destruct, then DecoPoolFree when bit 0 is set), and the
destructor body is the shared CDecoObject::DestructInterface 0x40D800. The pool free at 0x412EE0 is the same code as
0x40DD40 (DecoPoolFree).

## (b) BUGS rows

No new bug was found in CTree. Nothing to add.

## (c) Hook names added

- CTree::ClassWord (0x00412C30)
- CTree::ScalarDeleting (0x00412C40)
- CTree::Destruct (0x00412C60)

The block is at the end of `kHooks` in `main\src\dllmain.cpp`, after the CWorkUpBuildingRole entries.

## (d) What is still original, and why

- CHive: the brief said it already has 18 hook entries. This branch has none (no `CHive` or `0x0041xxxx` class hook in
  `dllmain.cpp`). It was not started. Its functions are the decorative family's shape (see above).
- CStone, CPlant, CMushroom, CShadowHerb: not started. Their slot 2 helper of CStone (0x4127E0, the Destruct helper)
  has an SEH frame (`push -1`, `fs:[0]`), so it needs the same EH treatment as the CDecoObject constructor before it can be
  rebuilt cleanly. The others are not yet read.
- CUnique, CNotifyExceptMushroomfarmer: not started (the vtable of CUnique has data words after the slots, and the
  CNotifyExceptMushroomfarmer slot 0 at 0x42E700 is a small predicate that is still to be verified).
- CWalkingBase: 11 hook entries already exist (dllmain.cpp, lines around 1198-1213). Not re-hooked; not extended.
- CAStar64Normal, CAStar64Worker, CAStar64Ship, CAStar64Catapult: not analysed in this run.
- The CTree constructor, load, save and remaining slots: see (a).
- Build verification: `build.cmd` succeeded; `tools\checkrets.py` reported 1967 hooks checked, 0 mismatches. The
  "N of N rebuilt functions installed" line is written by the DLL when the game starts (`S4R_Log` in `dllmain.cpp`), so
  it was not seen here: running the game was not allowed in this run.
