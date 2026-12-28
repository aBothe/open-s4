# Independence from the original exe and DLLs

## Game versions

The rebuild supports 2.50.1516 only, told by the exe's time stamp; any other exe gets no hooks. The GOG exe and the
patched German Gold+ exe are both 2.50.1516 and differ only in the CD check (`game/CCDDrive.cpp` follows the exe it
runs in). Exe addresses are compiled in as they are.

Support for the unpatched Gold+ exe (2.50.1508), with address tables resolved when the DLL loaded, was removed on
2026-12-28; the git history has it.

## Rules for constants and globals

- A global in uninitialised memory becomes a variable of ours that starts as 0.
- Small values the game depends on (numbers, file names, configuration keys, format strings) are written in
  the code.
- Empty strings only replace debug and log text.
- Large tables (string tables, lookup tables) are read from the user's exe. No game data in bulk is stored in
  the repository.

## What is still taken from the exe (step 0)

`python -I tools/independence.py <S4_Main.exe>` counts it in the built DLL: every distinct address of the exe that an
instruction or a data word of the DLL holds (the hook table and the wipe tables left out; the rules are in the script's
header). `--list <category>` prints the addresses with their source files, `--check` fails when a figure is above
`tools/independence_baseline.json`, `--update` lowers the baseline. Each step runs `--update` and records its figures here.

| Figure | 2026-12-29 (start) |
|---|---|
| code addresses | 760 |
| vtable addresses | 351 |
| data addresses written | 3735 |
| data addresses only read | 449 |
| data addresses only passed around | 365 |
| constants (`.rdata`, initialised `.data` never written) | 1140 |
| import slots | 404 |
| addresses the sources write as literals | 4593 |
| wipe allow list | 6949 functions |

The data figures count every field the compiler folded into an address, so they are higher than the number of globals.
A data word of the DLL counts only when the sources write that number (strings and library tables look like addresses).

The allow list's former "static initializer" row (4879 functions) is: 3624 initializer glue functions (the entries of
the table, their constructor stubs and `atexit` registrars), 1210 `atexit` destructors, 16 STL helpers and 29 helpers
never rebuilt.

## Steps

1. Wipe test: trap all original code outside the hooks and an allow list, to measure what still runs.
3. Port what is left and replace the STL instances by containers of the same layout.
4. Take over globals and constants by the rules above.
5. Run our own initialisers.
6. Real C++ classes with `virtual` methods, one hierarchy at a time.
7. Own executable, then own DLLs.

## Data wipe test (the list of what still reads the exe's data)

`S4REBUILD_DATAWIPE=<milliseconds>` closes the pages of the exe's `.data` again every period; an access is logged as
`DATA R|W <address> from <module>+<offset>` and opens the page until the next round (`engine/DataWipe.cpp`,
`tools/datareport.py`). It is a sample, not proof that nothing else accesses a structure; a system call whose buffer lies
in a closed page fails without a log line.

First run (2026-12-28, roman01, 50 ms, seed trace unchanged): 2266 dwords accessed, 2259 of them from the rebuilt code,
3 from the exe's own code, 4 from the C++ runtime. The static initializers run before the first round and are not in it.

`tools/dataallow.py` turns the logs into the allow list (`engine/versions/DataAllow1516.inc`, 1516 only) and prints the
to-do list. Allowed: RTTI type descriptors, and dwords that are not zero in the file with no write seen (a sample, so a
table written only on an untested path would be listed wrongly). From the two seed trace maps (roman01 and dark-test,
2026-12-29): 2861 dwords accessed, 104 allowed, 2757 to do, of which 2738 are zero in the file (globals and static
objects, points 3 and 4) and 19 are initialised and written. Menus, saving and loading are not in these logs.

`tools/datastructures.py` groups the accessed dwords by the nearest address the sources name (a guess at structure
boundaries): 299 groups. The largest, which is the order for point 3: 0x7DB3D0 (CEcoManager, 537 dwords), 0x9041D0
(CTiling, 248), 0x9A469C (174), 0x695CC0 (CEcoSectorManager, 165), 0x873E09 (160).

## Wipe test (point 4)

`S4REBUILD_WIPE=1` (no skipped hooks) fills every function of the exe with `int3`: hooked ones behind the 5-byte jump,
the others whole, unless they are on the allow list. That is 1.62 MB. The crash logger reports a hit. The reduced test set
passes with it on.

- Function starts: `tools/funcstarts.py` (heuristic) writes `engine/versions/Starts1516.inc`.
- Allow list: `tools/wipeallow.py` writes `engine/versions/Allow1516.inc`, one reason per function.
- `S4REBUILD_WIPE=learn` restores a function on the first hit and logs it; feed those logs to `wipeallow.py`, which names
  any function that has no reason yet.

What still runs original code of the exe (functions on the list):

| Reason | Functions |
|---|---|
| static initializers, run by the original C runtime (they construct the globals: point 5) | 4879 |
| MSVC6 C runtime and unwind code | 1345 |
| import thunks | 551 |
| MSVC6 STL and iostream instances | 33 |
| `CNameValueMap` destructor (only frees an STL tree) | 1 |

The first three rows are taken whole from the exe. The last two hold only what the test set reaches: a function on a path
no test takes is wiped without being listed, so a run outside the set can still hit one. `learn` mode finds it.

### The engine DLLs

`InstallDllHooks` wipes each hooked DLL the same way (`tools/dllstarts.py` writes `engine/versions/StartsDll.inc` from
exports, relocations and calls). GfxEngine keeps its own wipe, which leaves only the import stubs and the CRT. The reduced
test set passes. What the tests reach there and is therefore on the list includes **50 functions of game code that was
never rebuilt**, mostly in EconomyAI (37), MapAccess (9, `MA_OpenMapFile` among them) and BB_Support (4). The entries
marked `not rebuilt yet` in `Allow1516.inc` are the to-do list; the mark is mechanical (no import, thunk or STL trait), so
some may turn out to be library code.

Limits: the reasons are assigned by category. "Static initializer" covers everything reachable from the initializer
table, whether a test reaches it or not, so it can hide helpers that were never rebuilt. The original `SoundEngine.dll`
path was not run.

Not trapped at all:

| Module | Why |
|---|---|
| `SaveGameAccess.dll`, `RTComp.dll`, `Utility.dll`, `S4_BBGCClient.dll` | nothing in them is rebuilt |
| `SoundEngine.dll` | not loaded: miniaudio replaces it (its wipe applies only when the original is used) |
| `binkw32.dll`, `mss32.dll`, `DbgHelp.dll`, system DLLs | third party |

The data is not trapped: that needs the constants and globals of point 5.

## Constants in the code (point 5, first step)

About 220 format strings, names, file names and keys are now string literals.
Matching text alone does not make a replacement safe; two
traps broke it, both found only by a save and load round trip:

- an address that is the start of a table (`LogoExtensions()`: 5-byte entries up to an empty one, and the month names of
  the save date), where a literal keeps the first entry only;
- a string compared by pointer (`CMapObjectMgr` recognises its own trace line by the format address).

Open: the remaining constants (numbers, tables), and all globals.

## Globals in our variables (point 5)

`tools/movable.py <S4_Main.exe>` picks globals that look standalone: of the 1985 addresses in the zero-filled area that
the sources name, the scalar ones with one type, no other use nearby, no original code or data naming them and no base address shortly before. Four moved: `CAIResourceMap::StepCount` and `CachedThreshold`,
`SpareWordPoolDword`, `WalkTables::CellResetPending`.

The scan proves little. A fifth candidate, `CMilitaryBuildingRole::DebugTraceFlag` (0x6E7E4C), is written during play
through another address and cleared again within a tick; moving it changed the state hashes, while a check of the old
place every tick saw nothing. A move therefore needs a run with `S4REBUILD_WATCHMOVED=1`, which puts a processor read and write
watchpoint on each old place (four at most). Such a run covers only the paths it takes.

For the rest, a move needs the whole structure around an address to be known and moved as one object. That is the real
cost of this point: most of the area is arrays and objects reached from a base, not single variables.

## Virtual slots still original (2026-12-29)

A static survey found 282 exe vtables written by rebuilt code (97 hierarchies). Apart from import thunks and the C/C++
runtime, every slot target of those vtables has a hook on 1516, so converting a hierarchy to C++ virtual classes does not
wait for porting. What it waits for: the original static initializers and runtime that still store these vtables, and a
layout check per class so that saves stay compatible.

## Pilot: the add-on classes (point 6)

`IExtraCD` <- `CExtraCD` <- `CMissionCD`, `CAddOn`, `CMissionCD2`, `CMissionCD3` no longer depend on the original for
their code, vtables, construction or constants. Each class has `Create()` (`new`), owns its pointer, and carries its
file list in the code. They are not saved. Seed traces and save and load are unchanged.

**Cost.** Small, because the classes were already real C++ classes with compiler-made vtables and factories using `new`
from the earlier rebuild: only the pointers and the file lists were left (nine files, about 130 lines). It is therefore
a lower bound and says little about converting a class that still writes the original vtable address.

**What blocks a wider rollout.**

- **Pointers and objects read by original code.** The four add-on pointers are still written to their old places in the
  exe, because `0x53DDA0` reads them. A global is only really ours when no original code reads it.
- **Fields read by raw address.** The info records (36 classes, the next candidate by size) are fixed global objects
  whose fields the rebuilt GUI code reads through `GAME_VAR` addresses. All
  those accesses must become members first.
- **Vtables written by address.** A class can change only when every slot is rebuilt and every constructor and
  destructor that stores its table is ours.
- **Saved classes** must keep their layout and class ID.
- **Unknown structures.** A global cannot move before the structure it belongs to is known (see above).

## Month names in the save date

The two month tables (0x653EDC, 0x653F24; 12 entries of 6 bytes) are read from the exe. Writing them into the code as
their first entry had broken the date of new saves. A constant may only be written into the code when the original never
indexes it.
