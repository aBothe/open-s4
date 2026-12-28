# Independence from the original exe and DLLs

## Game versions

Measured 2026-12-28 with `tools/mapaddresses.py`, statically only; nothing was run on the older build.

The older build is the vanilla Gold+ exe, 2.50.1508. Ours is Gold 2.50.1516. The engine DLLs of both
installations are byte-identical, so only the exe differs.

```
python -I tools/mapaddresses.py <S4_Main.exe 1516> <S4_Main.exe 1508> main/src --out map.txt
```

| Addresses used in the sources | Located by code matching | With inferred ones |
|---|---|---|
| Code (7147) | 95 % | 95 % |
| `.rdata` (1037) | 85 % | 98 % |
| `.data` (2794) | 84 % | 99 % |

"Inferred" means: between two located addresses that moved by the same distance. They are less certain.

About 80 of the hooked functions differ: the Mission CD 3 classes do not exist in 1508, many text and dialog
IDs are shifted (`0xEFC` is `0xEAA`), the savegame version check is `0x15` instead of `0x19`, and a few dozen
functions were changed slightly.

## Rules for constants and globals

- No exe address is compiled in as a plain number: a table per game version resolves it when the DLL loads.
  An exe without a table gets no hooks.
- A global in uninitialised memory becomes a variable of ours that starts as 0.
- Small values the game depends on (numbers, file names, configuration keys, format strings) are written in
  the code.
- Empty strings only replace debug and log text.
- Large tables (string tables, lookup tables) are read from the user's exe. No game data in bulk is stored in
  the repository.
- IDs that differ between versions go into a small enum or lookup per version.

## Steps

1. Address table per version; the reduced test set passes on 1516 and on 1508.
2. Wipe test: trap all original code outside the hooks and an allow list, to measure what still runs.
3. Port what is left and replace the STL instances by containers of the same layout.
4. Take over globals and constants by the rules above.
5. Run our own initialisers.
6. Real C++ classes with `virtual` methods, one hierarchy at a time.
7. Own executable, then own DLLs.

## The address mechanism (point 2)

`EXE_ADDRESS(a)` (`main/src/engine/ExeImage.hpp`) takes an address of 1516. It compiles to a dword inside a placeholder
array of the DLL; the DLL's base relocations list those dwords, and `ExeImage.cpp` rewrites them when the DLL loads,
before any other initialiser. Use sites stay as they are. So far the translation is the identity.

- Converted: every literal exe address outside hook tables, about 5,700 sites. Save, load, both seed runs and the random
  map behave as before on 1516. With an identity translation the tests cannot show a wrong conversion; a static check of
  the DLL's relocations found one (a colour, `0x0040E040`), now reverted.
- A direct call or jump to a constant compiles to a relative one into the array. The array is filled with `hlt`;
  the first hit is replaced by a jump to the translated function. Targets must be at least 5 bytes apart (they are).
 A debugger passes this exception on, so the test scripts for cdb need no change.
- Static constants that hold an address are `static inline const`, not `constexpr`.
- Inline assembly names the array (`_S4R_ExeImage+0x…`; `push offset` has to be written as `.byte 0x68` and `.long`), and
  `lua.h` reaches the Lua state through it. No unrelocated operand in the DLL is an address the sources name.
- Table: `tools/mapaddresses.py <1516 exe> <other exe> main/src --header main/src/engine/versions/<name>.inc`. The DLL
  picks it by the exe's time stamp; hook addresses must be listed exactly. An exe without a table gets no hooks. A code
  address is listed only if the code there matches.
- On 1508, 7218 of 7252 hooks install; the other 34 are in `gold1508-left-out.txt`. No address constant of the DLL is
  unresolved.
- Functions the matcher cannot pair (they differ, or have a twin) are paired by hand in `tools/versions/Gold1508Seeds.txt`
  (`mapaddresses.py --seed`). `tools/diffmapped.py` proposes candidates, shows two listings side by side (`--show`) and
  checks pairs against the table (`--check`).
- Verified statically: `tools/checkmapped.py build/objs.rsp main/src/engine/versions/Gold1508.inc [list]` reads the
  compiled objects, and lists the hooks whose code reaches an address the table lacks, directly or through calls and
  data tables. The list is `engine/versions/Unsafe1508.inc`; regenerate it after changing code. Calls through vtables
  and pointers set at run time are not followed.
- `--unknown list.txt` writes the addresses it cannot resolve; `mapaddresses.py --extra list.txt` then matches the
  instructions around each reference, or a read-only table by its content.
- Inferred, not matched: data between two located addresses that moved by the same distance (also at run time, in
  `ExeImage.cpp`). A wrong inference would not be noticed by the check.
- The compiler must keep the whole address in the relocated dword. Loop strength reduction and the vectoriser are
  off for that reason (`build.cmd`), and `tools/checksplit.py` fails the build when a dword names only the start of
  the placeholder array. Before that, a mission crashed on 1508 at its start, reading at a 1516 offset.

## Differences in 1508 (point 3)

Where the difference is understood, the rebuilt code branches: `engine::ForBuild(<1516>, <1508>)` for a number
(`engine/ForBuild.hpp`), `engine::RunningExeBuild()` for a small difference in behaviour. The rest is still left out,
so the original 1508 code runs.

| Difference | Handling |
|---|---|
| shifted text, dialog and control IDs, smaller tables | `ForBuild` |
| savegame version (`0x15` against `0x19`) | `ForBuild` |
| no Mission CD 3 term in a few functions; drive letter check | branch on the build |
| Mission CD 3 classes (not in 1508) | left out: there is nothing to replace |
| changed too much to verify (`# OPEN` in the agents' notes: dialog procedures, drive detection, game setup, main screen) | left out |
| rebuilt code that calls a left-out function directly in C++ | left out (`checkmapped.py` follows the calls) |

Not covered: a value of 1516 in rebuilt code that no original function in 1508 differs on cannot be told apart, calls
through vtables or pointers set at run time are not followed, and the version numbers were read from the listings: only
the paths the tests take have run.

## Testing on 1508

The exe is `A:\Programs\Die Siedler IV\Exe\S4_Main_1508.exe`; start it with `S4REBUILD_EXE=S4_Main_1508.exe`. It needs
the `ddraw.dll` wrapper and, unlike 1516, the game CD: it checks for it at startup. The check is not to be bypassed, so
the rebuilt `WinMain` stays unhooked on 1508, and `-Map` does not work there.

The test scripts run that installation with `S4REBUILD_GAMEDIR="A:\Programs\Die Siedler IV"` (output in
`build\test\other-game`). The main menu of Gold+ has its buttons elsewhere (Einzelspieler 630,289; Spiel laden
630,429), so the steps were clicked one by one.

Passed on 2026-12-28 with the CD image mounted: the first Roman mission, quick save and load, a random map and the
dark-test map (copied into `Map\User` for the run). Judged by screenshot and the absence of an access violation:
there are no seed traces to compare, and the untouched 1508 exe does not start its graphics in this installation.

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

`S4REBUILD_WIPE=1` (no skipped hooks; 1516 and 1508, each with its own starts and allow list) fills every function of the exe with `int3`: hooked ones behind the 5-byte jump,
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

About 220 format strings, names, file names and keys that are identical in 1516 and 1508 are now string literals.
Strings that differ between the two stay read from the exe. Matching text alone does not make a replacement safe; two
traps broke it, both found only by a save and load round trip:

- an address that is the start of a table (`LogoExtensions()`: 5-byte entries up to an empty one, and the month names of
  the save date), where a literal keeps the first entry only;
- a string compared by pointer (`CMapObjectMgr` recognises its own trace line by the format address).

Open: the remaining constants (numbers, tables), and all globals.

## Globals in our variables (point 5)

`tools/movable.py <S4_Main.exe>` picks globals that look standalone: of the 1985 addresses in the zero-filled area that
the sources name, the scalar ones with one type, no other use nearby, no original code or data naming them (on 1516 and
on 1508) and no base address shortly before. Four moved: `CAIResourceMap::StepCount` and `CachedThreshold`,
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
file list in the code. They are not saved. Seed traces and save and load are unchanged on 1516; the reduced test set passes on 1508.

**Cost.** Small, because the classes were already real C++ classes with compiler-made vtables and factories using `new`
from the earlier rebuild: only the pointers and the file lists were left (nine files, about 130 lines). It is therefore
a lower bound and says little about converting a class that still writes the original vtable address.

**What blocks a wider rollout.**

- **Pointers and objects read by original code.** The four add-on pointers are still written to their old places in the
  exe, because `0x53DDA0` and many functions left out on 1508 read them. A global is only really ours when both builds
  have no such reader.
- **Fields read by raw address.** The info records (36 classes, the next candidate by size) are fixed global objects
  whose fields the rebuilt GUI code reads through `GAME_VAR` addresses, and original code on 1508 names 10 of them. All
  those accesses must become members first.
- **Vtables written by address.** A class can change only when every slot is rebuilt and every constructor and
  destructor that stores its table is ours.
- **Saved classes** must keep their layout and class ID.
- **Unknown structures.** A global cannot move before the structure it belongs to is known (see above).

## Left out on 1508 by decision (2026-12-28)

- **Mission CD 3 classes:** 1508 does not have the add-on. `CStateMainMenu::HandleEvent`, the game setup dialog init, the
  main screen builder and its dialog procedure leave their Mission CD 3 parts out there.
- **Hooks:** every hook with a 1508 function is installed (7224 of 7252). The 28 without one are Mission CD 3 parts.
- **Guarded** (`GUARDED` there): the Mission CD 3 campaigns state factory is only reached behind a build check.
- **Open:** the 1508 tutorial screen shows "Tutorial 2" to "Tutorial 12" and one empty button. Control and text ids
  equal the 1508 listing. The likely cause (unproven) is that the test installation has the Gold game data. The untouched
  1508 exe cannot run there to compare: its graphics engine cannot set 800x600.
- **Wipe test on 1508:** passes only as far as the main menu (learn pass, then a strict run). Missions, save and load
  have not been run with it; they need menu clicks. WinMain is on the 1508 list, so its CD check stays original.
- **Not run on 1508 for the last batch:** the load test.

## Month names in the save date

The two month tables (0x653EDC, 0x653F24; 12 entries of 6 bytes) are read from the exe. Writing them into the code as
their first entry had broken the date of new saves. A constant may only be written into the code when the original never
indexes it.
