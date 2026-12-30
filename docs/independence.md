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
- Constant tables and strings are copied from the exe into the sources (decided 2026-12-29; the earlier rule, reading large
  tables from the user's exe, is dropped).

## What is still taken from the exe (step 0)

`python -I tools/independence.py <S4_Main.exe>` counts it in the built DLL: every distinct address of the exe that an
instruction or a data word of the DLL holds (the hook table and the wipe tables left out; the rules are in the script's
header). `--list <category>` prints the addresses with their source files, `--check` fails when a figure is above
`tools/independence_baseline.json`, `--update` lowers the baseline. Each step runs `--update` and records its figures here.

| Figure | step 0 | step 1 | step 2 | now |
|---|---|---|---|---|
| code addresses | 4602 | 729 | 678 | 0 |
| vtable addresses | 351 | 351 | 351 | 0 |
| data addresses written | 4294 | 3784 | 3776 | 0 |
| data addresses only read | 445 | 442 | 440 | 0 |
| data addresses only passed around | 1165 | 1162 | 1152 | 0 |
| constants (`.rdata`, initialised `.data` never written) | 1412 | 1150 | 1149 | 0 |
| import slots | 410 | 410 | 408 | 63 |
| addresses the sources write as literals | 5413 | 5413 | 5359 | 238 |
| calls to exe functions without a hook | not counted | not counted | 29 | 0 |
| msvcrt.dll imports (step 7) | not counted | not counted | not counted | 70 |
| msvcp60.dll imports (step 7) | not counted | not counted | not counted | 109 |
| wipe allow list | 6949 functions | 2073 functions | 140 functions (none of the exe) | 140 functions |

The first move of step 3 raised `written` by 7, `read` by 5 and `constant` by 1 (after the second move: 2, 3 and 1; after the third only `constant` is up, by 1). The sources name no new address: with
the object table a variable of its own, the compiler knows it cannot alias the exe's globals and folds other field
addresses differently in the code that reads it. The baseline keeps the lower values, so `--check` fails on these three
until later moves bring them below it.

The figures also count what the exe's static initializers reference for as long as the exe runs them (the step-0 column
was recounted that way, so it differs from the first measurement). The data figures count every field the compiler folded
into an address, so they are higher than the number of globals. A data word of the DLL counts only when the sources write
that number (strings and library tables look like addresses).

At step 0 the allow list held 4879 "static initializer" rows: 3624 initializer glue functions (the entries of the table,
their constructor stubs and `atexit` registrars), 1210 `atexit` destructors, 16 STL helpers and 29 helpers never rebuilt.
They are gone. The "C runtime" row rose by 3 in step 1: four stubs behind the `_initterm` thunk (`0x5B08A6` to
`0x5B08C1`) were kept alive as part of that thunk's row, and are listed by themselves since the thunk is hooked.

The wipe test only shows what a route runs. Step 2 ended with 29 calls into unrebuilt exe code on paths that no route
took (`selection.ps1` later reached two). All are replaced: VC6 container instances by the `msvc6` templates, the rest
by ports. `independence.py` counts the function entries the sources name that have no hook (`--list unhooked`).

No address or constant of the exe is left in the DLL. The CD subdirectory string (empty in the GOG exe, "S4" in Gold+)
and the build time stamp are read from the exe file (`engine::ExeFile`). The import slots are exe slots the DLL writes so
that exe code reaches the replacements; they go with the own executable.
The cast targets are `game::simulation::CastTarget` (no type descriptor of the exe), and the five exception types are
thrown with `throw` (no throw descriptor of the exe).

## Steps

0. Measure (done).
1. Start-up: our own initializers and `atexit` destructors (done, below).
2. Runtime: our own CRT imports and layout-compatible containers, until the exe's wipe allow list is empty (done).
3. Globals into our variables, one whole structure at a time.
4. Real C++ classes with `virtual` methods, one hierarchy at a time.
5. Constants in the code, tables and strings included (copied from the exe).
6. S4Rebuild.exe with its own entry point, which never maps S4_Main.exe as executable.
7. Our binaries use the UCRT only, linked dynamically: no import of msvcrt.dll or msvcp60.dll (minimum Windows 7 with
   KB2999226 or Windows 10). Done after the engine DLLs, as far as they share memory or strings with us.
   The two counts include the slots of the exe's import table that the DLL uses.

The 219 integer configuration variables are `config::ConfigVariables`, indexed by `ConfigVariable` (`<section>_<key>`).
The 35 supply priority variables are `SupplyPriorityVars` in the same
way. The variables of the in-game dialogs (`0xA17A94` to `0xA18276`, `0xA30C90` to `0xA30E38`) are `game::InGameDialogState`. The tiling variables and the tile record table (`0x8327A4` to `0x9A4148`), with the `CTiling` object among them, are `game::map::CTilingState`. The minimap palette (`0x7D1404` to `0x7D19A0`, with its three config variables) is `game::MiniMapPaletteState`; the two sync trace rings in front of it are static members of `util::CTraceRing`. The campaign screen variables (`0x7B441C` to `0x7B4594`) belong to their accessors. The lobby, connect, load-menu and map screen variables (`0x7B75C0` to `0x7B872C`) are `game::LobbyScreenState`: the summary record at `0x7B7618` and static string objects span them, so they keep the exe's layout. The engine and manager pointers (`0x9E0` to `0xA3F` above `0xA32000`) belong to their accessors. The map grids and stride tables (`0x681CE8` to `0x6829B0`) are `game::map::LandscapeState`. `CSettlers::PlaceOrder` walks a `.rdata` table up to `0x681F6D` in the original (an overrun, kept), which would now read the old, unused place. The state list, the state handler flags and the render configuration (`0x7B8E6C` to `0x7B93EB`) are statics of their accessors. The application globals, command line, game type pointer and the graphics manager's scalars (`0xA32618` to `0xA32710`) are statics of their accessors. The input processor's scalars, the cursor marker record (`0x794C20` to `0x794F00`, which the constructor clears as a whole), the international trader's table and the game logic's start-up timer are ours. The 50 `TStaticConfigIntArray` objects of the section `MAGIC` (`0x794F60` to `0x795920`) are static storage of `PresentConfigs` and `SpellConfigs`. The system information block (`util::SystemInformationBlock`), the OS names, the add-on pointers and several single-pointer objects (`0x7B89EC` to `0x7B8B74`) are ours. The player name, AI names, URL strings and campaign progress words (`0x7B8B88` to `0x7B8E60`) are statics of `CConfigManager` and `CStateCampaign3X3`. The trace-line strings and the bug report's file name (`0x7B8E78` to `0x7B8EC0`) are ours. The 53 `CAIConfigInt` objects and their once-guard bytes are ours; the AI reads their values as `CAIConfigInt::...Var().m_value`. The player team tables (`0x8076C8` to `0x8079D8`) are `game::PlayerTeamState`. The AI resource map (`0x7DA8D8` to `0x805EC4`, with the map sector table) is `game::ai::CAIResourceMapState`; its watched ranges leave out the words and configuration variables inside it that had already moved, which `MovedGlobals::Check` must not read. The network variables (`0xA31C10` to `0xA3259C`: the Winsock procedure pointers, the send record and address, the select set) are `game::net::WinsockState`. No test route reaches them; a LAN game was created by hand on top of the routes (multiplayer, two computers, search host, create). The main menu's button table (`0xA158A8`, 12 positions for 16 add-on combinations) and the combination are `CStateMainMenu`'s statics. The refresh flags of the panels (`0xA094CC` to `0xA0950B`), the ship registry's words and the ship word pointer of the landscape are statics of their owners. The variables of the two path searches (`0x81F9E8` to `0x81FE44`) are `game::astar::PathSearchState`, one block because the tile search reads a table through a pointer that can point at its own mode slot. The walker influence table (`0x81FEA4` to `0x8327A4`) is `CWalkingCells::Words()`; the 0x480 bytes before the table stay in front of it, because `Add` does not test y. The add-on screens' render flags and times, their two tables of file name formats and the briefing's four strings (`StaticStringsAt7B43D8::Instance()`) are ours; two values the sources named as globals are the third string's pointer and length. The game settings pointer, the selection rectangle, the save list object and its table of 1000 entries are ours; the lobby's event 0x18 carries the address of our pointer. `tools/checkdatapointers.py` lists the pointers in the exe's data that still refer to a moved global. Run it after every move: two earlier moves left the pointer tables at `0x5D78A0` to `0x5D79C8` reading empty memory (spell tables, statistic weights, shot cost), which no test route saw; those tables are now `config::MagicConfigTables`. The AI's integer settings, player slots, shaman, task force list, watch towers and scripting object are ours; `ScriptNamedRange` and the slot defaults no longer follow the exe's column table to the objects (`CAIPlayerSlotTable::ColumnObject`). The window path search (open list, cell records, ship search object) is `game::astar::WindowSearchState`. The AI manager, its tick and random pointer, the evaluation and area tables and the AI player pool are ours. The text message list, log stream, trace list, registry object and AI eco sector pool are ours. The script manager pointers, alert slots, effect output, tutorial block, map nil nodes and several small objects are ours. The walkers' global tables and the ship buckets (0x9A4174 to 0xA094B3) are ours. The building information (0x68CFB0 to 0x6E4F74) and the pile manager are ours. The credits, statistic-detail and lobby globals (0xA0AD38 to 0xA158A8) are ours. The map file, persistence registry, loaded object, deco object and animal kind globals are ours. The group manager, settler draw record, walk table and vehicle info manager are ours. The settler tables are ours. The ring step words are copied into game/RingStepTable.hpp. The briefing scrollers are ours. The vehicles' owner tables, vehicle type table and flying entity buckets are ours. The game host, warrior record, object id, briefing scroller and config manager globals are ours. The strings the sources used by address are now written in the sources. The text id key table (0x5EABD4) is in the sources. The script library tables (constants, numbers and functions) and the briefing tables are in the sources. The tables and floats of the game GUI panels and player statistics are in the sources. The network, sound, graphics file, end statistic and shared string constants are in the sources. The start-up value tables, the script name table, the installation file tables and more movement, ship, workshop and panel tables are in the sources. Step 4 has started: CWorldManager, CRegistry, CCDDrive, CClipboard, CTrace, CAIWatchTowers, CStdCargoCounter and CVehicleInfoMgr are real C++ classes. Six more classes are real C++ classes (script manager, player game data, task force group, message stacks, graphics manager, map file). The info records and the game states are real C++ classes, without their exe vtables. Five lookup tables inside the exe's code are in the sources now; with the wipe on they read int3, which hid the unit counts of the military panel. The AI agents are C++ classes. CSimpleNet, CNetGame and the network input processor are real C++ classes the AI task forces and their groups are real C++ classes CGame_InitNetwork is a real C++ class the configuration variables are real C++ classes the event handlers (game host, input processor) are real C++ classes network events use the EventEngine's logic event vtable; CNet_Event is gone CClient, CClientList and CMessageStack are C++ classes CEntityEvent is a C++ class walking classes, pile roles, CInstallationInfo, CErrorMessages, CAIShaman and CAIEventQueue are C++ classes; msvcrt and msvcp60 imports are counted IFSNode, CFile, CFileEx, CMapCheck, CTutorial, CGoodTransportPriority and CPlayerInfo are C++ classes; routes.ps1 stops at the first crash the building roles, CMemStream, TSparseMapU8 and CHJBMgr are C++ classes the settler roles, AI entity infos, script, string and extra CD classes are C++ classes; the spiral and three more offset tables are in the sources the 78 persistence class ids are variables of PersistentClassIds ten single-owner globals (building base images, cheat player, GUI and lobby state) are our own variables the Lua state, camera size and more words are our own; two unused Lua bridge ports removed statistics, fog and group manager classes are C++; more tables and the camera maths are our own decorative objects are C++ classes; easy globals moved; the spiral table is read from our copy vehicle, random map and map generator classes are C++; two guard bytes, the open file list and the CRC table moved animal, entity task, economy, dark tribe, trader and three singleton classes are C++ the object, AI, effects, event queue and handler classes are C++ persistence, exception, save chunk and engine interface classes are C++: no exe vtable address left globals the DLL still wrote or read are moved; EcoSector slot calls are C++ calls typed catches are real try/catch blocks The constants are in the sources, the dead VC6 tree hook that held the last global read is gone, and more vtable slot calls are C++ calls. EventEngine.dll is replaced by classes of the DLL. MapGenerator.dll is replaced by classes of the DLL; random maps were checked identical to the original's in four settings. MapAccess.dll is replaced by a map reader of the DLL; its readings were compared with the original's on four maps and the menu's map list. GuiEngine2.dll is replaced by classes of the DLL; menus, panels, statistics and tooltips were compared by screenshot with the original's. The game no longer calls BB_Support.dll: its functions are part of the DLL. The file is still loaded for GfxEngine.dll, which imports one trace function; it goes away with GfxEngine.dll. Before a range is moved, look for objects that start below it and reach into it. The statics of the menu states belong to their accessors, the map file name formats to
`util::MapFileNameFormats`. The player table (`0x7D19AC` to `0x7D2084`) is the members of `game::CPlayerManager`.
`S4REBUILD_WATCHMOVED=1` also fills the old places of all of these.

## Start-up (step 1)

The exe's entry point (`0x5B063A`, the C runtime's `WinMainCRTStartup`) is hooked: the DLL sets the x87 precision,
runs `RunStaticInitialisers` in the order of the initializer table (`0x625000`), registering its own destructors with
`atexit`, reads the command line and calls the rebuilt `WinMain`.
`tools/gen_initialisers.py` writes `main/src/startup/InitialiserList.inc` from the exe, the hook table and the config
variables; 20 functions it cannot write are by hand (`startup/CustomInitialisers_*.cpp`). The objects are constructed at
their old addresses.

Checked against the original initializers (`S4REBUILD_SKIP` of the hook, which runs the exe's own start-up):

- `.data` dumped at `WinMain` entry: the dwords that differ are heap pointers, addresses inside the DLL and the objects of
  the old XML parser (below), apart from the empty-allocator bytes of three containers, which the original copies from
  unwritten memory: 0x40 at `0x6829E0` and `0x682A08` (a stack slot), 0xCF at `0x794F20` (the top byte of `ecx`).
- `atexit` list: 1250 destructors against 1263. Missing are 7 that are a plain `ret` and 6 of the XML objects. The 267
  entries whose function is hooked stand at the same positions; the others are matched by count only.
- Seed traces of roman01 and dark-test are identical.

## Runtime imports (step 2)

The DLL imports the MSVCRT and MSVCP60 functions it needs itself (`main/imports/*.def`, `msvc6_imports.h`): `operator
new` and `delete`, `atexit`, `_ftol`, `_CIpow`, `__RTDynamicCast`, `_CxxThrowException`, `_purecall` and the string
`operator+`. The rebuilt code calls no import thunk and no C runtime helper of the exe any more, and the CRT start-up does not run.

The exe's vtables and throw information also point at import thunks. `startup/ImportThunkPointers.cpp` changes every
such dword of `.rdata` and the initialised `.data` to the imported function, before the wipe. A thunk is told by its
bytes (`FF 25`) with a slot inside the import address table.

## String maps

The `std::map<std::string, int>` instances of the configuration manager, its sections and the game's enumeration names
are `msvc6/StringMap.hpp` (over `msvc6_tree.h`). They differ only in the shared nil node of their element type. The maps
stay at their old addresses in VC6's layout, so the next steps can move them.

## The other library instances

The vector assignments and inserts are those of `msvc6::Vector<T>`, the persistence registry's insert that of
`msvc6_tree.h`, and the `strstreambuf` constructor is `io::stream::StrStreamBuf`, with a vtable of the DLL's own made of
MSVCP60's methods. With them no STL or iostream code of the exe runs.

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
objects, steps 3 and 5) and 19 are initialised and written. Menus, saving and loading are not in these logs.

`tools/datastructures.py` groups the accessed dwords by the nearest address the sources name (a guess at structure
boundaries): 299 groups. The largest, which is the order for step 3: 0x7DB3D0 (CEcoManager, 537 dwords), 0x9041D0
(CTiling, 248), 0x9A469C (174), 0x695CC0 (CEcoSectorManager, 165), 0x873E09 (160).

## Wipe test

`S4REBUILD_WIPE=1` (no skipped hooks) fills every function of the exe with `int3`: hooked ones behind the 5-byte jump,
the others whole, unless they are on the allow list. That is 1.62 MB. The crash logger reports a hit. The reduced test set
passes with it on.

- Function starts: `tools/funcstarts.py` (heuristic) writes `engine/versions/Starts1516.inc`.
- Allow list: `tools/wipeallow.py` writes `engine/versions/Allow1516.inc`, one reason per function.
- `S4REBUILD_WIPE=learn` restores a function on the first hit and logs it; feed those logs to `wipeallow.py`, which names
  any function that has no reason yet.

Strict run of 2026-12-29 (`routes.ps1 -Wipe 1`, then the five saves of `tools/test/savegames` and tutorial 12 with
`S4REBUILD_WIPE=1`): no trap, seed traces identical. This is the done condition of step 2 of the goal.

No function of the exe is on the list: the test routes run no original code of it. The rows left are those of the engine
DLLs.

Until step 2 the list also held all 1348 functions of the C runtime and unwind area (from `0x5AF000`) and 551 import
thunks, without evidence that they ran. The list now holds only what the routes reach: a function on a path no test takes
is wiped without being listed, so a run outside the set can still hit one. `learn` mode finds it. An empty exe list is
therefore proof for the routes only; `tools/independence.py --list code` shows the addresses the sources still name.

### The engine DLLs

`InstallDllHooks` wipes each hooked DLL the same way (`tools/dllstarts.py` writes `engine/versions/StartsDll.inc` from
exports, relocations and calls). GfxEngine keeps its own wipe, which leaves only the import stubs and the CRT. The reduced
test set passes. What the tests reach there and is therefore on the list includes **50 functions of game code that was
never rebuilt**, mostly in EconomyAI (37), MapAccess (9, `MA_OpenMapFile` among them) and BB_Support (4). The entries
marked `not rebuilt yet` in `Allow1516.inc` are the to-do list; the mark is mechanical (no import, thunk or STL trait), so
some may turn out to be library code.

Limits: the reasons are assigned by category. The original `SoundEngine.dll` path was not run.

Not trapped at all:

| Module | Why |
|---|---|
| `SaveGameAccess.dll`, `RTComp.dll`, `Utility.dll`, `S4_BBGCClient.dll` | nothing in them is rebuilt |
| `SoundEngine.dll` | not loaded: miniaudio replaces it (its wipe applies only when the original is used) |
| `binkw32.dll`, `mss32.dll`, `DbgHelp.dll`, system DLLs | third party |

The data is not trapped: that needs the constants and globals of steps 3 and 5.

## Constants in the code (first part of step 5)

About 220 format strings, names, file names and keys are now string literals.
Matching text alone does not make a replacement safe; two
traps broke it, both found only by a save and load round trip:

- an address that is the start of a table (`LogoExtensions()`: 5-byte entries up to an empty one, and the month names of
  the save date), where a literal keeps the first entry only;
- a string compared by pointer (`CMapObjectMgr` recognises its own trace line by the format address).

Open: the remaining constants (numbers, tables), and all globals.

## Globals in our variables (step 3)

`tools/movable.py <S4_Main.exe>` picks globals that look standalone: of the 1985 addresses in the zero-filled area that
the sources name, the scalar ones with one type, no other use nearby, no original code or data naming them and no base address shortly before. Four moved: `CAIResourceMap::StepCount` and `CachedThreshold`,
`SpareWordPoolDword`, `WalkTables::CellResetPending`.

The scan proves little. A fifth candidate, `CMilitaryBuildingRole::DebugTraceFlag` (0x6E7E4C), is written during play
through another address and cleared again within a tick; moving it changed the state hashes, while a check of the old
place every tick saw nothing. A move therefore needs a run with `S4REBUILD_WATCHMOVED=1`, which puts a processor read and write
watchpoint on each old place (four at most). Such a run covers only the paths it takes.

Whole structures are too large for the watchpoints. Their old places are filled with `0xCD` under the same switch and
compared at every tick and when the main loop is left (`MovedGlobals::Check`); a write shows even when the value is put
back to zero later, a stray read gets the fill byte. A move also needs: no address of the range left in
`independence.py --list` (`written`, `read`, `address`), and no pointer into it in the exe's `.rdata` or `.data`.

| Moved structure | Old place | Size |
|---|---|---|
| `CObjectList` (the object of every id) | `0x738A4C` | `0x40000` |
| `CStatistic` | `0x795938` | `0x9A70` |
| `CBuildingLists` | `0x6E4F80` | `0x472F4` |
| `CSettlers` | `0x72C450` | `0x1C44` |
| `CEcoSectorManager` | `0x779890` | `0x100CC` |
| `CEndStatistic` | `0x789C40` | `0x9B8C` |
| `CAnimalManager` | `0x68CDB8` | `0x188` |
| `CGameSettings` | `0x7B8ED0` | `0x4C4` |
| `CMenuItemList` | `0xA18278` | `0x18A10` |
| `CTextScroller` (two) | `0xA09D30`, `0xA0A548` | `0x7F0` each |
| `CStatisticArchive` | `0x79F3C8` | `0x14BC8` |
| `CInputProcessor` | `0x794B98` | `0x80` (without the two `iostream` init objects at `+0x6C`) |
| the 36 info panel records (`game::info`, extent from each class's `GetSize`) | `0x793F20` .. `0x794B84` | each its own |

For the rest, a move needs the whole structure around an address to be known and moved as one object. That is the real
cost of this point: most of the area is arrays and objects reached from a base, not single variables.

## Virtual slots still original (2026-12-29)

A static survey found 282 exe vtables written by rebuilt code (97 hierarchies). Apart from import thunks and the C/C++
runtime, every slot target of those vtables has a hook on 1516, so converting a hierarchy to C++ virtual classes does not
wait for porting. What it waits for: the initializers and the runtime still storing these vtables, and a layout
check per class so that saves stay compatible.

## Pilot: the add-on classes (step 4)

`IExtraCD` <- `CExtraCD` <- `CMissionCD`, `CAddOn`, `CMissionCD2`, `CMissionCD3` no longer depend on the original for
their code, vtables, construction or constants. Each class has `Create()` (`new`), owns its pointer, and carries its
file list in the code. They are not saved. Seed traces and save and load are unchanged.

**Cost.** Small, because the classes were already real C++ classes with compiler-made vtables and factories using `new`
from the earlier rebuild: only the pointers and the file lists were left (nine files, about 130 lines). It is therefore
a lower bound and says little about converting a class that still writes the original vtable address.

**What blocks a wider rollout.**

- **Pointers and objects read by original code.** A global is only really ours when no original code reads it.
  (The four add-on pointers were held back for `0x53DDA0`; it is rebuilt now and they are ours.)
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

## Engine DLLs and other first-party DLLs

The goal also covers the game's own DLLs. Order: the exe first (the steps above), then the DLLs, smallest first.
Third-party libraries stay: `mss32.dll`, `binkw32.dll`, `ddraw.dll`, `DbgHelp.dll` and the Microsoft runtime.

`python -I tools\enginedependence.py <S4_Main.exe>` recounts the table and `--update` refuses a rise against
`tools/enginedependence_baseline.json`. "Imports" are the exports that the exe or a game DLL imports, "open" are
functions without a hook row (statically linked library code included), "addresses", "slots" and "names" are what the
sources still take from the DLL: fixed addresses, the exe's import slots and mangled names.

| DLL | Loaded | Imports | Functions | Hooked | Open | Data B | Resources B | Addresses | Slots | Names |
|---|---|---|---|---|---|---|---|---|---|---|
| VideoEngine | no (replaced) | 9 | 30 | 0 | 0 | 40 | 0 | 49 | 0 | 0 |
| EventEngine | no (replaced) | 18 | 93 | 0 | 0 | 516 | 0 | 155 | 0 | 0 |
| SoundEngine | no (replaced) | 28 | 221 | 151 | 0 | 672 | 0 | 578 | 29 | 0 |
| BB_Support | yes | 26 | 141 | 92 | 141 | 3488 | 0 | 411 | 13 | 0 |
| MapAccess | no (replaced) | 12 | 150 | 0 | 0 | 5392 | 0 | 262 | 0 | 0 |
| GuiEngine2 | no (replaced) | 34 | 135 | 0 | 0 | 28304 | 0 | 210 | 1 | 0 |
| MapGenerator | no (replaced) | 3 | 89 | 0 | 0 | 32180 | 0 | 103 | 0 | 0 |
| EconomyAI | yes | 1 | 839 | 22 | 542 | 9624 | 0 | 914 | 1 | 0 |
| GfxEngine | yes | 86 | 323 | 286 | 64 | 531634 | 16976 | 326 | 81 | 0 |
| S4_BBGCClient | yes | 1 | 427 | 0 | 427 | 36684 | 0 | 0 | 1 | 0 |
| RTComp | yes | 0 | 359 | 0 | 359 | 11344 | 0 | 19 | 0 | 0 |
| Utility | for screenshots | 0 | 334 | 0 | 334 | 4836 | 0 | 19 | 0 | 0 |
| SaveGameAccess | no (unused) | 0 | 126 | 0 | 126 | 6576 | 0 | 0 | 0 | 0 |

- EconomyAI: the list and node classes, the record family, the record and production tables, the node registry and the sector storage are C++;
  their 320 functions need no hook (`tools/enginedependence_converted.txt`). Still called by address in the DLL, to port
  before it can go: the library routines `0x19808F00`, `0x19808F30`, `0x19810110`, `0x19810170`, `0x19810180`,
  `0x19810390`, `0x198108F0`, `0x19810CD0` (and `0x19811010`, called by them), `0x19814822`/`28` (delete, new),
  `0x19814840` and `0x19814934` (array helpers).
- "Loaded" was read from the module list of a running romans1 game on 2026-12-29.
- A DLL the exe imports statically cannot just be deleted. The launcher already removes the import of
  `GuiEngine2.dll`, `MapAccess.dll`, `MapGenerator.dll`, `EventEngine.dll`, `SoundEngine.dll` and `VideoEngine.dll` in the new process; the DLL calls its own replacements (the video one over
  `binkw32.dll`), and the others go the same way.
- `S4_BBGCClient.dll` is the client of Blue Byte's Game Channel (one export used), `RTComp.dll` the run-time
  compiler that the start-up loads through `GetLibInstance`, `Utility.dll` writes the JPEG screenshots.
- Not counted: exports fetched with `GetProcAddress` and calls through vtables.
