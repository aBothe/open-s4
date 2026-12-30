# Independence from the original exe and DLLs

The goal: the game's binaries are data files only. None of the code of `S4_Main.exe` or of the game's own DLLs runs, the
program keeps no state in their memory, the classes are readable C++, and `S4Rebuild.exe` starts without loading the exe
as a program. Third-party libraries stay (`mss32.dll`, `binkw32.dll`, `ddraw.dll`, `DbgHelp.dll` and the Microsoft
runtime).

## Game versions

The rebuild supports 2.50.1516 only, told by the exe's time stamp; with any other exe the game does not start. The GOG
exe and the patched German Gold+ exe are both 2.50.1516 and differ only in the CD check (`game/CCDDrive.cpp` follows the
exe it reads). Exe addresses are compiled in as they are. Support for the unpatched Gold+ exe (2.50.1508) was removed on
2026-12-28; the git history has it.

## State of the steps

| Step | What | State (2026-12-30) |
|---|---|---|
| 0 | Measure (below) | done |
| 1 | Own static initializers and `atexit` destructors | done |
| 2 | Own runtime imports and layout-compatible containers, until the exe's wipe allow list is empty | done |
| 3 | Globals into our variables | done: no exe data is written or read |
| 4 | Real C++ classes with `virtual` methods | no exe vtable address left; slot calls, raw vtable reads and offset arithmetic remain |
| 5 | Constants in the code | done for the exe: none is read |
| 6 | `S4Rebuild.exe` is the game's process and never maps `S4_Main.exe` as a program | done |
| 7 | UCRT only, linked dynamically: no import of `msvcrt.dll` or `msvcp60.dll` (minimum Windows 7 with KB2999226, or Windows 10) | open; after the DLLs, as far as they share memory or strings with us |
| DLLs | Replace the game's own DLLs, smallest first | open: see "Engine DLLs" |

## What is still taken from the exe

`python -I tools/independence.py <S4_Main.exe>` counts it in the built `S4Rebuild.exe`: every distinct address of
S4_Main.exe that an instruction or a data word holds (the hook table and the wipe tables left out; the rules are in the
script's header). `--list <category>` prints the addresses with their source files, `--check <S4_Main.exe>` fails when a
figure is above `tools/independence_baseline.json`, `--update` lowers the baseline. Each step runs `--update` and records
its figures here with `tools/independence_doc.py`.

| Figure | step 0 | step 1 | step 2 | now |
|---|---|---|---|---|
| code addresses | 4602 | 729 | 678 | 0 |
| vtable addresses | 351 | 351 | 351 | 0 |
| data addresses written | 4294 | 3784 | 3776 | 0 |
| data addresses only read | 445 | 442 | 440 | 0 |
| data addresses only passed around | 1165 | 1162 | 1152 | 0 |
| constants (`.rdata`, initialised `.data` never written) | 1412 | 1150 | 1149 | 0 |
| import slots | 410 | 410 | 408 | 0 |
| addresses the sources write as literals | 5413 | 5413 | 5359 | 234 |
| calls to exe functions without a hook | not counted | not counted | 29 | 0 |
| msvcrt.dll imports (step 7) | not counted | not counted | not counted | 70 |
| msvcp60.dll imports (step 7) | not counted | not counted | not counted | 109 |
| wipe allow list | 6949 functions | 2073 functions | 140 functions (none of the exe) | 140 functions |

The data figures count every field the compiler folded into an address, so they are higher than the number of globals. A
data word of the program counts only when the sources write that number (strings and library tables look like addresses).

The CD subdirectory string (empty in the GOG exe, "S4" in Gold+) and the build time stamp are read from the exe file
(`engine::ExeFile`). The cast targets are `game::simulation::CastTarget`, and the five exception types are thrown with
`throw`, so no type or throw descriptor of the exe is used.

- Engine DLLs, steps 0 and 1: the measure counts the program's imports, file names and virtual calls; the original SoundEngine path and the wipe tables of the replaced DLLs are gone.
- The Game Channel is dropped and screenshots no longer need `Utility.dll`.
<!-- notes: tools/independence_doc.py adds one line per step above this comment -->

## Rules for constants and globals

- A global in uninitialised memory becomes a variable of ours that starts as 0.
- Small values the game depends on (numbers, file names, configuration keys, format strings) are written in the code.
- Empty strings only replace debug and log text.
- Constant tables and strings are copied from the exe into the sources. RTTI data is not copied.

Traps met when a constant or global moved; most were found only by a save and load round trip:

- An address can be the start of a table (`LogoExtensions()`: 5-byte entries up to an empty one; the month names of the
  save date). A literal keeps the first entry only.
- A string can be compared by pointer (`CMapObjectMgr` recognises its own trace line by the format address).
- An object can start below a range and reach into it. Move whole structures.
- Pointers in data can still refer to the old place (`tools/checkdatapointers.py`). Two early moves left the spell,
  statistic weight and shot cost tables reading empty memory, which no test route saw.

## Start-up (step 1)

`S4R_EntryPoint` (`GameStart.cpp`), the rebuilt entry point of the exe (`0x5B063A`, the C runtime's `WinMainCRTStartup`),
sets the x87 precision, runs `RunStaticInitialisers` in the order of the exe's initializer table, registering our own
destructors with `atexit`, reads the command line and calls the rebuilt `WinMain`. `tools/gen_initialisers.py` writes
`main/src/startup/InitialiserList.inc` from the exe, the hook table and the config variables; 20 functions it cannot write
are by hand (`startup/CustomInitialisers_*.cpp`).

Checked against the original initializers (2026-12-28, while the exe still ran): the `.data` differences at `WinMain`
entry were heap pointers, addresses inside the rebuild, the old XML parser's objects and three empty-allocator bytes the
original copies from unwritten memory; seed traces of roman01 and dark-test were identical.

## Runtime imports (step 2)

The program imports the MSVCRT and MSVCP60 functions it needs itself (`main/imports/*.def`, `msvc6_imports.h`). The
containers of the exe's STL instances are the `msvc6` templates (`msvc6::Vector<T>`, `msvc6/StringMap.hpp`,
`msvc6_tree.h`), in VC6's layout.

## Wipe test

The wipe fills code that should no longer run with `int3`. For the exe it has done its job: while the exe still ran, a
strict run (2026-12-29: `routes.ps1 -Wipe 1`, the saves of `tools/test/savegames` and tutorial 12) hit no trap and no
function of the exe was on the allow list. It now wipes the hooked engine DLLs only.

- `S4REBUILD_WIPE=1` traps every function of the hooked DLLs that is not on the allow list; `=learn` restores a function on
  the first hit and logs it. `routes.ps1` runs in learn mode unless `-Wipe 1`.
- `tools/dllstarts.py` writes the function starts (`engine/versions/StartsDll.inc`), `tools/wipeallow.py` the allow list
  (`engine/versions/Allow1516.inc`, one reason per function).
- GfxEngine has its own wipe (`main/src/engine/gfxengine/README.md`).

The wipe only shows what a route runs. The allow list still has rows of DLLs that are replaced by now; its entries marked
`not rebuilt yet` in DLLs still hooked are candidates to port (the mark is mechanical, so some may be library code).

## Engine DLLs

`python -I tools\enginedependence.py <S4_Main.exe>` recounts the table from the sources and the built `S4Rebuild.exe`;
`--update` refuses a rise against `tools/enginedependence_baseline.json`. Columns (the script's header has all of them):
"open" functions without a hook row (statically linked library code included), "addresses" literals in the sources
inside the DLL, "program" functions of the DLL that `S4Rebuild.exe` imports, "loads" strings that name the DLL file,
"calls" virtual calls into its objects (`tools/enginedependence_calls.txt`, kept by hand).

| DLL | State | Open | Addresses | Program | Loads | Calls |
|---|---|---|---|---|---|---|
| VideoEngine, EventEngine, SoundEngine, MapAccess, GuiEngine2, MapGenerator | replaced | 0 | 0 | 0 | 0 | 0 |
| SaveGameAccess | unused | 126 | 0 | 0 | 0 | 0 |
| BB_Support | mapped for GfxEngine | 0 | 249 | 0 | 1 | 0 |
| EconomyAI | used | 542 | 876 | 1 | 3 | 0 |
| GfxEngine | used | 64 | 327 | 79 | 5 | 0 |
| S4_BBGCClient | dropped | 0 | 0 | 0 | 0 | 0 |
| RTComp | used | 359 | 19 | 0 | 1 | 5 |
| Utility | replaced | 0 | 19 | 0 | 0 | 0 |

The rises above the first baseline, explained on 2026-12-30: "names" counted the imports by name that had replaced
references to the exe's import slots (now "program"); BB_Support "open" rose when its hooks went away with its use by
the game (it now counts as replaced); the one added GfxEngine address is the image base that the program's own `WinMain`
checks.

- **Replaced** DLLs: their exports are classes of the program (`main/src/engine`; video over `binkw32.dll`, sound over
  miniaudio). Neither they nor `SaveGameAccess.dll` need to be present: the Romans 1 and dark test seed traces of a copy
  of the game folder without them are identical (2026-12-30).
- **Voice chat** is stubbed for good (decided 2026-12-30: not used). Only the original sound engine had it; its path (`S4MILES=1`, and the fallback without
  a sound device) was removed, and without a device the game now runs without sound (not tested). The ported code of the
  original is in the git history (`engine/soundengine`).
- **EconomyAI:** the list and node classes, the record family, the record and production tables, the node registry and the
  sector storage are C++ (`tools/enginedependence_converted.txt`). Still called by address in the DLL: the library
  routines `0x19808F00`, `0x19808F30`, `0x19810110`, `0x19810170`, `0x19810180`, `0x19810390`, `0x198108F0`, `0x19810CD0`
  (and `0x19811010`, called by them), `0x19814822`/`28` (delete, new), `0x19814840` and `0x19814934` (array helpers).
- The Game Channel is dropped: `S4_BBGCClient.dll`, its client, is not loaded, so a game is recorded in no database and no
  result is reported; the lobby's Game Channel button still starts Blue Byte's program or web page. Screenshots are
  written by `util::JpegWriter` instead of `Utility.dll`.
- `RTComp.dll` is the run-time compiler the start-up loads.
