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
| 7 | UCRT only, linked dynamically: no import of `msvcrt.dll` or `msvcp60.dll` (minimum Windows 7 with KB2999226, or Windows 10) | done (2026-12-30) |
| DLLs | Replace the game's own DLLs, smallest first | open: see "Engine DLLs" |

## What stays of the base address machinery

Nothing in the program depends on an address of `S4_Main.exe`. Three things from the time when it did are kept:

- **Link base 0x10000000** (`build.cmd`, `CMakeLists.txt`): no code needs it. A stray address of the original exe
  (0x400000 up) then faults at once instead of hitting this program, which the default base would allow.
- **`tools/patch_pe.ps1`**: the process properties of the original that the rebuilt code was written against: no DEP, no
  dynamic base, 1 MB stack, not large-address-aware, and
  subsystem version 4.0 (a newer one changes the window border metrics).
- **`kHooks`** (`main/src/GameStart.cpp`): the list of rebuilt functions with their original addresses. The program
  does not read it: it is compiled only by `build.cmd checks` (`S4R_HOOK_TABLE`), for `tools/checkrets.py` and
  `tools/independence.py`. The product build leaves it out and drops unused code (5.7 MB to 4.3 MB).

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
| msvcrt.dll imports (step 7) | not counted | not counted | not counted | 0 |
| msvcp60.dll imports (step 7) | not counted | not counted | not counted | 0 |
| wipe allow list | 6949 functions | 2073 functions | 140 functions (none of the exe) | 140 functions |

The data figures count every field the compiler folded into an address, so they are higher than the number of globals. A
data word of the program counts only when the sources write that number (strings and library tables look like addresses).

The CD subdirectory string (empty in the GOG exe, "S4" in Gold+) and the build time stamp are read from the exe file
(`engine::ExeFile`). The cast targets are `game::simulation::CastTarget`, and the five exception types are thrown with
`throw`, so no type or throw descriptor of the exe is used.

- Engine DLLs, steps 0 and 1: the measure counts the program's imports, file names and virtual calls; the original SoundEngine path and the wipe tables of the replaced DLLs are gone.
- The Game Channel is dropped and screenshots no longer need `Utility.dll`.
- `EconomyAI.dll` is replaced: its classes are C++ and the program no longer loads it.
- `RTComp.dll` is replaced by the logo compiler of the program; only GfxEngine and BB_Support are left.
- `GfxEngine.dll` is not loaded any more; its cursors and bitmaps are read from the file, and `BB_Support.dll` is not loaded.
- LAN test by the user (2026-12-30, commit 92521049): a game between two rebuilds and between the rebuild and the original exe both work.
- LAN test by the user (2026-12-30, commit 58c84e84, UCRT only): passed, one side on the Windows 7 laptop.
- Step 5: the DLL hook installer, the wipe test and their tools are removed (`kHooks` stays: it lists the rebuilt functions for the checks).
- Step 6, strings: std::string and std::wstring are members of `msvc6::BasicString`, written after MSVCP60.DLL's listings (no difference from the DLL in 2.9 million random operations). msvcp60 imports 109 to 66; the streams are left.
- Step 7, streams: the program's own `io::stream::TextReader` and `TextWriter`, `msvc6::ContainerLock` and the two string exceptions replace the rest of MSVCP60.DLL, which is not imported any more (no difference from the DLL's streams in 3.4 million read operations and 3.4 MB of written text).
- Step 7, C runtime: `msvcrt.dll` is not imported any more; the Universal CRT is the only C runtime.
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

The program uses the Universal CRT only (see "The C runtime (step 7)"). The
containers of the exe's STL instances are the `msvc6` templates (`msvc6::Vector<T>`, `msvc6/StringMap.hpp`,
`msvc6_tree.h`), in VC6's layout.

## The C runtime (step 7)

One C runtime and one heap: the Universal CRT, linked dynamically, for the program, Lua, the XML parser and the mixer
(`mss32.dll` and `binkw32.dll` keep their own heaps). C++ exceptions use the UCRT's `__CxxFrameHandler3` and
`_CxxThrowException`; `vcruntime140.dll` is not needed. `msvc6_crt.h` keeps the `crt_` names. Where MSVCRT.DLL behaved
differently, `main/src/crt` has its behaviour, written from its listing:

| What | msvcrt behaviour kept |
|---|---|
| `qsort`, `bsearch` | the order of equal elements (seeds and saves depend on it) |
| `%e`, `%f`, `%g` | 17 significant digits from its approximate conversion, rounded half up (`DecimalDigits`); text saves hold them |
| `_ftol`, `_CIpow` for n^2 and n^3 | rounding under the caller's x87 precision |
| `atoi`, `atof`, `strtoul` | wrapping overflow, `d` exponents, no hexadecimal or `inf`, 1 for a negative overflow |
| `_stricmp`, `_strnicmp` | the result is -1, 0 or 1 |
| `fopen` | after the first letter `a` and `w` are ignored (`rw` opens as `r`), a repeated flag ends the reading, any other unknown letter (`r` too) fails |
| `operator new`, the exit list | the new handler loop; the game's `atexit` functions run before the runtime's own |

Each was compared with `msvcrt.dll` in a temporary differential program (2026-12-30): no difference, with all 2^32
floats for `%.18g` and for reading that text back. Not reproduced: `fseek` to a position before the start leaves another
file position, `localtime` differs for some times of the last day before 2038, `atof` can differ in the last bit of
the double (not of the float every caller takes), and a pure virtual call aborts without msvcrt's R6025 box.

## Wipe test (removed)

The wipe filled code that should no longer run with `int3`. While the exe still ran, a strict run (2026-12-29: every route,
the saves of `tools/test/savegames` and tutorial 12) hit no trap and no function of the exe was on the allow list. It
was removed with the DLL hook installer on 2026-12-30: no engine DLL is loaded any more.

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
| BB_Support | replaced | 0 | 248 | 0 | 1 | 0 |
| EconomyAI | replaced | 0 | 0 | 0 | 0 | 0 |
| GfxEngine | replaced, file read | 0 | 89 | 0 | 2 | 0 |
| S4_BBGCClient | dropped | 0 | 0 | 0 | 0 | 0 |
| RTComp | replaced | 0 | 0 | 0 | 0 | 0 |
| Utility | replaced | 0 | 0 | 0 | 0 | 0 |

The rises above the first baseline, explained on 2026-12-30: "names" counted the imports by name that had replaced
references to the exe's import slots (now "program"); BB_Support "open" rose when its hooks went away with its use by
the game (it now counts as replaced); the one added GfxEngine address was the image base that the program's own `WinMain`
checked (gone with the loading of the DLL).

- **Replaced** DLLs: their exports are classes of the program (`main/src/engine`, `util`; video over `binkw32.dll`, sound over
  miniaudio; graphics over the OpenGL backend, with `GfxEngine.dll` still present for its cursors and bitmaps). Neither they (except `GfxEngine.dll`) nor `SaveGameAccess.dll` need to be present: the Romans 1 and dark test seed traces of a copy
  of the game folder without them are identical (2026-12-30).
- **Voice chat** is stubbed for good (decided 2026-12-30: not used). Only the original sound engine had it; its path (`S4MILES=1`, and the fallback without
  a sound device) was removed, and without a device the game now runs without sound (not tested). The ported code of the
  original is in the git history (`engine/soundengine`).
- The Game Channel is dropped: `S4_BBGCClient.dll`, its client, is not loaded, so a game is recorded in no database and no
  result is reported; the lobby's Game Channel button still starts Blue Byte's program or web page. Screenshots are
  written by `util::JpegWriter` instead of `Utility.dll`.
- The players' logos are compiled by `resources::logos::LogoCompiler` instead of `RTComp.dll`.
