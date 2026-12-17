# Open points of the rebuild

Status as of 2026-12-17 (HEAD 360f5076 on origin/main; 3285 hooks, checkrets 0 mismatches). Each point names what is known, what is not, and what would settle it. The per-area notes are in the `remaining-*.md` files; this file collects what is still unfinished or unverified across them. The class table is `docs/class-coverage.md` (regenerated with `tools/gen_class_coverage.py`: 284 covered, 54 not declared, of 338 RTTI names).

## 0. Current state (batches 17 to 32)

- **Hooks.** Batches 17 to 31 are committed; the last ones are `2c57cd99` (CShadowHerb slot 8, CManakopterHallRole slot 22, CMineRole slot 23) and `360f5076` (CFile slot 2, 0x403AC0). The romans1 test ran after batch 31 (3284 of 3284 installed, normal exit, no C0000005). The stubs of batch 31 were not hit in that run. Batch 32 has one addition so far and is not yet tested (the test runs after three).
- **Next candidates.** CSoldierRole slots at 0x47B760 and 0x47B770 (`xor al,al; ret 8`) are not rebuilt: their vtable at 0x5CC6CC has no owner by RTTI and no header, and the CSoldierRole header's vtables (0x5C967C and 0x5C9664) do not contain them. Identify the owner before adding them. Other unhooked no-op slots have no header (0x464790, 0x46D9B0, 0x50FE10) or no owner (0x4A2060, 0x4A3530). Every no-op slot that a header documents is already hooked (69 addresses checked).
- **Unverified owners.** The header comments for CMineRole and CShadowHerb still say these slots are "not rebuilt" at the top of the file. The names `NoOp23`, `NoOp22`, `NoOpSlot8` and `NoOpSlot2` are guesses from the shape (no-op), not from the code's meaning.
- **Stale per-area notes.** The `remaining-*.md` files and section 1 below were written during batches 5 to 16. Items there may already be done; do not rely on them without checking the hook table (`grep -ci "0x00<addr>\b" main/src/dllmain.cpp`).

## 1. Rebuild work still pending (as of batch 5; not re-verified)

- **CTilingBlock::Publish (0x5200B0)** is rebuilt and hooked, but not yet run in the game. Its output (the record table at 0x9040F8 and the per-cell grids) is unverified. The random-map test installed all 3178 functions and showed no new crash, but it does not show that the hook was called.
- **Flood fill at 0x521270.** The walk-test reaches the eco sector routine 0x4A09E0 from return address 0x0052287F, inside this flood fill. Its own caller is not identified. Settle it with the caller trampoline (`S4REBUILD_CALLERS=1`, which logs the calls) or with `tools\test\cdb-walk.ps1` under cdb.
- **CEffects slot 6 / 0x4A22C0** is not read.
- **0x4C1640** is the CStateBriefing OK handler (see BUGS.md rows 8 and 9). Earlier notes listed it as low priority. It is not rebuilt.
- **0x51E9F0 and 0x51EA00** are rebuilt as `game::map::TileIdSet::Reset` and `Contains`. The class name is a guess after its job; the owner is not identified. The callers (0x51FBDD, 0x51FCCB and others) are still original.
- **0x51FB50, 0x51FAC0 and 0x51FB80** are rebuilt: `CTilingBlock::ClearLists` (the 128 list counts at +0xC18) and `game::map::TileWalkQueue::Reset` / `ResetInstance` (the queue object at 0x903E10; the class name is a guess).
- **0x51FAE0, 0x51ED30 and 0x51F0B0** are rebuilt: `TileWalkQueue::Push` (the helper of the walk; also called from 0x520F16 and 0x52144C, still original) and `game::map::TileLinks::ReplaceEntry` / `Create` (the word lists of the link records; the class name is a guess after `TilesAndLinks.cpp`). `Create` still calls the original allocator 0x51F030. The walk 0x51FB90 is still original.
- **Flood fill 0x51FB90, TODO-B (neighbour offsets): settled.** A debugger read of the running game gives the table at 0x86AD48 as `{1, W+1, W, -1, -(W+1), -W}` twice, with W = 512 (the dword at 0x9A4134 is 0x200).
- **Flood fill 0x51FB90, TODO-A (the byte array at 0x903E1D): partly settled.** The walk writes its count byte at `0x903E1D + local index` (local index = the dword at 0x903E18), and `TileWalkQueue::Push` writes the -1 slots at `0x903E1D + 4 * count`. So the byte array and the slot ring share the same memory. Whether the walk relies on that is not settled. A pause at a known point of the walk would show it.
- **Hooks run or not: settled for batches 3 and 4.** The random-map test with `S4REBUILD_COUNT=1` installs 3187 of 3187 functions and counts hits for every batch-3 and batch-4 hook: `TileWalkQueue::Push` 1982, `TileLinks::ReplaceEntry` 4, `TileLinks::Create` 124, `TileLinks::Release` 165, `TileLinks::ReleaseEntries` 56, `TileRecord::Release` 38. The one hook not counted is `CTilingBlock::Publish` (0x5200B0): `CTiling::BuildBlocks` calls it directly from rebuilt code, so its entry hook never fires (see section 2).
- **0x51EC10, 0x51F1F0 and 0x51F270** are rebuilt: `game::map::TileLinks::Release` (clears a link record to the 0xFF00FF00 pattern and lowers the first-free mark at 0x869D38), `TileLinks::ReleaseEntries` (calls `RemoveFromRecord` for each entry word, then Release), and `game::map::TileRecord::Release` (the index range 10 to 0x7FFE and the free check, then ReleaseEntries and the original 0x51E920 free). The name `Release` for 0x51F270 is a guess.
- **0x51EC60, 0x51ECA0 and 0x51F1D0** are rebuilt: `TileLinks::AppendEntry` (raises the top mark at 0x86BDFC), `TileLinks::RemoveEntry` (first match, the last entry moves into its slot, first-free mark lowered for an odd count) and `TileLinks::RemoveFromRecord` (the record's words through RemoveEntry). Random map: AppendEntry 1776 hits, RemoveFromRecord 1236, and the RemoveEntry body runs under them (its hook is not counted, see section 2). The original 0x51E920 (free) and 0x51F030 (allocator) are still original, and so are 0x51E710 and 0x51C270, which 0x51E920 calls.

## 2. Rebuilt code the tests do not exercise

Hit counts (`S4REBUILD_COUNT=1`) from the walk-test, the mayans roundtrip and the random map:

| hook | walk | roundtrip | random map | note |
|---|---|---|---|---|
| CTiling::FlushPendingRecord (0x51E510) | 0 | not counted | 0 | the rebuilt code is never run by these tests |
| CTiling::InitRecords (0x51E410) | 0 | not counted | 0 | called directly by InitRecordsDefault, so the address hook does not count it |
| CTiling::UnlinkTile (0x51E650) | 0 | not counted | 44 | runs only in the random map here |
| CTiling::AllocRecord (0x51E790) | 0 | not counted | 77 | runs only in the random map here |
| CTilingBlock::Publish (0x5200B0) | not measured | not measured | 0 | rebuilt CTiling::BuildBlocks calls it directly, so the entry hook is not reached; its code runs through BuildBlocks |
| TileLinks::RemoveEntry (0x51ECA0) | not measured | not measured | 0 | rebuilt TileLinks::RemoveFromRecord calls it directly (1236 calls of RemoveFromRecord); its body runs, the entry hook does not count it |

- **Callers of UnlinkTile and AllocRecord** are at 0x51E883, 0x51E8D3 and 0x51E946. They are in code that is not hooked. Their function has not been named.
- **Roundtrip hit counts.** The roundtrip gate has no hit counts in the earlier runs. The last run (LabelComponents) did count, and only that hook was filtered.
- Settle these by reading the callers of FlushPendingRecord, and by writing a save that reaches its path, then counting the hits.

## 3. Gate results whose validity needs a check

- **Skip names.** `-Skip` and `S4REBUILD_SKIP` match the full kHooks name only. Gates run with short names compared the rebuilt code with itself and are void. This affected the FindNeighbour gate in 4e05c4d0 and earlier skip-based gates. The corrected gates are in the commit messages from d7efd4da on.
- **C++ exception counts.** The walk-test logs 25 lines with 0xE06D7363 (C++ exceptions, first chance). The random map logs 27. No baseline has been measured for these counts, so a change from 25 to 27 is not yet known to be harmless. The exceptions are not analysed.
- **Random map screenshot.** The screenshot is checked by eye, not by a script.

## 4. Known game bugs with open cause

- **Sawmill invisible bug.** The sawmill vanishes after a while and only the grass-less site stays. It is not reproduced; the plan is to bisect object commits (see the project memory).

## 5. Test and tooling gaps

- **tools\ghidra.ps1 cannot run from this worktree.** The project path contains `.claude`, which the headless analyzer rejects. Function listings are made from the disassembly (capstone) only.
- **Seed trace length.** The seed-trace runs play about 10 seconds. A longer run has not been tried, so behaviour after that is not compared.
