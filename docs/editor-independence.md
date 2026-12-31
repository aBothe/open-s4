# Editor independence: what S4EditorRebuild still takes from S4Editor.exe

The editor's counterpart of `independence.py` (the game) is `editor\tools\independence.py`. It reads the built DLL
(`build\editor\S4EditorRebuild.dll`) and the sources (`editor\src`, `common\`), and the exe `Editor\S4Editor.exe`.
It changes nothing.

    python -I editor\tools\independence.py                  # the figures
    python -I editor\tools\independence.py --list rdata     # the places of one category
    python -I editor\tools\independence.py --list data-unnamed

Categories for `--list`: `text`, `rdata`, `import`, `vtable`, `constant`, `data`, `data-unnamed`, `original-global`,
`original-pointer`, `original-address`, `original`, `original-unresolved`.

## Figures (2026-12-31)

Measured after the class tables, the start-up initialisers and the version resource moved into the rebuild.

| Measure | Figure | Places |
|---|---|---|
| DLL -> exe `.text` (calls, jumps, operands) | 0 | 0 |
| DLL -> exe `.rdata` (calls, constants, class tables) | 0 | 0 |
| DLL -> exe `.data` | 370 addresses | 2403 |
| &nbsp;&nbsp;named by an `Original*` call | 186 | |
| &nbsp;&nbsp;named by a literal of the sources only (helper functions, logs) | 82 | |
| &nbsp;&nbsp;offsets from a named block (no literal) | 102 | |
| Sources: `OriginalGlobal<>` calls | 357 calls, 181 distinct addresses | |
| Sources: `OriginalPointer<>` calls | 2 calls, 2 distinct addresses | |
| Sources: `OriginalAddress` calls | 34 calls, 19 distinct addresses | |
| Sources: `Original<>` calls of exe code | 0 | |
| Sources: calls whose address is no literal or constant | 17 | |
| Data addresses of all data calls | 186, all in the moved range 0x463780..0x4AA18C | |

Notes:
- The DLL never dereferences an exe global with a fixed displacement: MSVC loads each address into a register
  (`mov reg, imm`) first. So the `.data` uses are counted as addresses, not split into reads and writes.
- The DLL's data words are counted only when the sources name the number, because data tables hold arbitrary numbers.
- The hook table of the DLL (388 rows, keyed by exe address) is left out: it names the functions, it is no use of them.

## State (2026-12-31)

`build\editor\S4EditorStandalone.exe` runs without `S4Editor.exe`: a load, the hill and random map pass and the save give
the same map data as the original, and the map check reports of eight maps are the same. The tool placement runs
(height and rest keys) give the data of one of the original's runs. Not yet compared on it: the other dialogs and menu
commands.

The graphics engine is the game's, shared in `common\engine\gfxengine`, BB_Support's functions are replaced and the English
menus, dialogs and strings are in `editor\resources\LngSat00.rc`; no BB_Support, language, DirectDraw or wrapper DLL is
loaded. The random map generator is in `common\engine\mapgenerator`, shared with the game. Left of the game: `GfxEngine.dll`
read as data (cursors, artwork); no DLL of the game is loaded. A load, the hill and random pass and the save give the original's map data at the same window size
(the random tools' result depends on the window size, in the original too).

## Step plan (from `scratchpad\standalone\plan.md`)

0. **Baseline**: this tool and the figures above. Test: the script output matches the figures.
1. **Prove the moved range's start state**: dump 0x463780..0x4AA18C at `MovedData::Switch` in two hooked runs; the bytes must match
   (masking heap pointers).
2. **Start-up effects** (ported, not called yet): `startup\EditorStaticInitialisers.cpp` holds the init table's 42 entries and
   the atexit destructors for the own `WinMain`. The ground flags (0x485130) must be written after the data move.
3. **Own data for the 180+ `OriginalGlobal` addresses**: named globals initialised from `src\data\*Initial.inc`; map copies by name.
4. **Own vtables**: done. No table of the exe is used; the GfxManager object needs none (nothing calls through it).
5. **Hook table by name**: `editor\hooks\*.txt` keys become named functions; the rows stay.
6. **Resources in the DLL**: the version block is in `editor\resources\S4Editor.rc`; the icon is `art\editor.ico`. Menus,
   dialogs and strings stay in `LngSat00/01.dll`.
7. **Standalone exe**: `S4EditorRebuild.exe` runs its own start-up (precision 53-bit, `_fmode`, the initialisers as own calls), no
   `S4Editor.exe`; UCRT link; test with `compare_maps.py` against the original run.
8. **One allocation and exception rule** for the blocks that cross the DLLs (GfxEngine, BB_Support, MapGenerator stay on msvcrt).
9. **Remove the hook machinery**: `EditorDllMain.cpp`, `Install`, `gen_hooks.py`, the IAT patch of `EditorHeap.cpp`.
10. **No exe address left**: a check in `editor\tools` (no 0x4xxxxx literal in code; no reference to exe sections in the built exe).
11. **Nightly**: `.github\workflows\editor-nightly.yml` waits until `editor\build.cmd` no longer names `S4Editor.exe`. The
    engine DLLs and `LngSat00/01.dll` come from the installed game.

Risks, ranked: two heaps in one process (step 8); start-up effects not replayed (steps 1-2); pointers into moved data (step 3);
x87 precision and the EH model (step 7); archives relative to the registry's directory (step 7); game content in a release (step 11).
