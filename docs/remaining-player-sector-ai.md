# Remaining player, sector and eco AI classes: status

Scope of this run: CAIPlayerAI and its Normal and DarkTribe subclasses, CAISectorAI and its Normal and DarkTribe
subclasses, CEcoManager, and the interfaces IAISectorAI, IAIMain, IAIDarkTribeEcoAI, IAIEcoManager and IAIUnknown.

Result: no class was rebuilt in this run. No hook was added, so the `kHooks` table is unchanged and the DLL behaves
as before. Every class below stays original. The measurements were taken with the rets and capstone scripts (sizes are
estimates: a function runs from its entry to the first `ret` followed by padding) and with the RTTI dump.

## (a) README rows

None. No class in this group reached the completion gate (constructor and destruction path, every slot unique to the
class, and the same-subsystem helpers all rebuilt and checked).

## (b) BUGS rows

None found. No bug was verified in the code read so far.

## (c) Hook names added

None.

## (d) What is still original, and why

Vtables, cut at the next COL pointer (the RTTI complete object locator sits 4 bytes before each vtable; the
measured end is the first dword that is no longer code):

| Class | Primary vtable | Other vtables | Slots | Reason it stays original |
|---|---|---|---|---|
| CAIPlayerAI | 0x5F6930 | 0x5F6924 (offset 4) | 3 + 2 | Helpers 0x50CF40 (28 B), 0x50D0D0 (914 B), 0x50D470 (76 B), 0x50CBA0 (311 B) and the pool at 0x7D9070 are not in the rebuild; the base slots 0x50C890 (557 B, pool free) and 0x50D4C0 (79 B) depend on them. The secondary-base slots 0x50D520 (190 B) and 0x50D5E0 (186 B) are not read yet. |
| CAINormalPlayerAI | 0x5F6B8C | 0x5F6B80 (offset 4) | slot 0 shared with the base; 0x50DBA0 (154 B), 0x50DC40 (97 B), 0x50DCB0 (24 B) | Depends on the base helpers above. |
| CAIDarkTribePlayerAI | 0x5F6A9C | 0x5F6A90 (offset 4) | 3 + 2 | Slots 0x50D8E0 (311 B) and 0x50DA20 (120 B) plus the secondary 0x50D790 (175 B) and 0x50D840 (148 B). Depends on the base helpers. |
| CAISectorAI | 0x5F7060 | none | 11 (slots 1, 7, 8, 9 are `_purecall`) | Slots 0x510410 (18 B), 0x5104C0, 0x5104E0, 0x5101B0 (30 B), 0x5101D0 (149 B), 0x510270 (181 B), 0x5104B0 are the base; not read in full. |
| CAINormalSectorAI | 0x5F7324 | none | 11 | Overrides 0x513BF0 (206 B), 0x512CD0, 0x512E80, 0x513070, 0x5134A0 (not measured), 0x513DE0, 0x512CC0, 0x5136E0. Eight overrides beyond the base. |
| CAIDarkTribeSectorAI | 0x5F7178 | none | 11 | Overrides 0x511A90 (28 B), 0x511540 (30 B), 0x5116B0 (201 B), 0x511780 (199 B), 0x511880 (556 B), 0x511520, 0x511530, 0x511AB0 (147 B). Not read in full. |
| CEcoManager | 0x5F5264 | none | 85 (cut at the COL 0x5F53B8) | Too large for one run: the slot functions run from 0x4F75D0 to about 0x4FBB60 and past 0x4FA1B0 (the table continues). Slot 0x4F7860 is 644 B; 0x4F7790 is 8 B. |

Interfaces (boundary only, no code is needed):

| Interface | Vtable | Slots | Note |
|---|---|---|---|
| IAISectorAI | 0x5F7090 | 4, all `_purecall` (0x5B037A) | Pure. Only the boundary is needed. |
| IAIMain | 0x5F6668 | 4 shown, all `_purecall` | Pure in the slots read. CAIMain.hpp already describes it at 0x5F6668. |
| IAIDarkTribeEcoAI | 0x5F57B0 | 7, all `_purecall` | Pure. |
| IAIUnknown | 0x5F6114 | 2, both `_purecall` | Pure. |
| IAIEcoManager | 0x5F53BC | slot 0 and 2 `_purecall`, slot 1 = 0x4F75B0 (62 B, ret 4) | Not purely abstract: slot 1 is a real function. The table runs into the CEcoManager range, so its own length was not established. |

CAIEcoSectorAIEx (vtable 0x5F6108, 2 slots: 0x507DA0, 0x507C60) is outside the list; it was rebuilt on 2026-12-15 (see README.md).

Notes that will matter for the next run:

- The player-AI pool at 0x7D9070 (index math over 0x7D9074) and the stream global 0x7D8950 need an owner (CAIPlayerAI)
  before a rebuilt slot 0 or slot 1 can be written.
- CAIMain::players[] and the `owner` fields in CAIAgentEvalOffence and CAIAgentEvalDefence are still `void *`. The
  typed-pointer sweep needs CAIPlayerAI.hpp first.
- Ghidra headless (`tools\ghidra.ps1`) fails from this worktree: the project path contains `.claude`
  ("Path element starting with '.' is not permitted"). Use the capstone scripts, or run Ghidra from the main checkout.
- The in-game tests have not been run (rule of this run). They are still to be done for any class that is rebuilt later.
