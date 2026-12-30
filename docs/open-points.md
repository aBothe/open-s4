# Status and open points of the rebuild

This is the one place for the status of the rewrite and for what is still open. The facts about each rebuilt function
(addresses, checks, quirks) are in the header comment of its source file; the folder map is in `DEVELOPMENT.md`
("Source files"); the bugs of the original are in `BUGS.md`. Dated measurements are kept as history and marked with
their date; undated numbers are the ones of section 0.

Terms used below:

- **Hooked**: `kHooks` in `main/src/GameStart.cpp` has an active entry with the address as its original (not in a comment).
  Check: `grep -nE "\{0x00<addr>," main/src/GameStart.cpp` (no line = not hooked). Entries made by the `CONFIG_VAR` macro
  (`main/src/config/configvars.inc`) are counted by `tools/unhooked.py` but do not show in that grep.
- **Unhooked** means only that no hook sits at the function's entry. It does not mean "not rebuilt" or "dead": rebuilt
  code often calls rebuilt code directly, so the entry hook never fires (`0x59F410`, the packed block writer, is rebuilt
  and called directly, and it is unhooked). A function with no callers left is dead, which the scan cannot tell.
- **Not run** means no test reached the code. Such items are checked against the listing only, and stay open until a run
  or a hit counter (`S4REBUILD_COUNT=1`) settles them.

## 0. Metrics

These are the authoritative figures. `README.md` and `DEVELOPMENT.md` show the headline figures and must match this table.
Measured 2026-12-28 unless a row says otherwise.

| Metric | Value | How it was measured |
|---|---|---|
| Hook table entries of `S4_Main.exe` | 7252 | `tools/unhooked.py` ("hook entries"), includes the entries made by the `CONFIG_VAR` macro |
| Literal `{0x00...}` entries in `GameStart.cpp`, comments excluded | 7026 | grep; the other 226 of the 7252 are not literal lines of the table (the `CONFIG_VAR` macro, not split further) |
| Hook check (`tools/checkrets.py`) | 0 mismatches | run on the 7252-hook build, 2026-12-28 |
| GfxEngine hook table (`GfxEngineHooks.cpp`) | 286 entries, 74 memory wipe ranges | static count, 2026-12-28 |
| Hooks into other DLLs (`tools/checkdllrets.py`) | EconomyAI 346, SoundEngine 151, BB_Support 92, GuiEngine2 81, MapAccess 71, EventEngine 55, VideoEngine 21 | 2026-12-28; MapGenerator not counted by the tool |
| DLL ports of 2026-12-28 | reviewed against the listings; few are reached by a test | the DLL hit counter does not cover them |
| Source files under `main\src` (`.cpp`, `.h`, `.hpp`) | 2769 | `git ls-files`, including the files of the same commit |
| Source lines of these files | 383,732 | `cat` and `wc -l` |
| RTTI class names of `S4_Main.exe` | 338: 308 covered (declared and hooked), 30 not declared | `tools/gen_class_coverage.py` (`docs/class-coverage.md`), 2026-12-28 |

Coverage, by `tools/unhooked.py` (2026-12-28). The function list is Ghidra's plus the hook entries, the vtable slots, the
call targets and a scan of the gaps, minus the 252 replaced library functions of `tools/excluded.txt` (41,083 bytes).

| Range | Functions hooked | Code bytes hooked | Unhooked |
|---|---|---|---|
| 0x401000-0x59FFFF (game and engine code) | 7184 of 12079 (59.5 %) | 1,435,285 of 1,542,324 (93.1 %) | 4895 functions, 107,039 B |
| 0x5A0000 to the end of `.text` (XML library, Lua core, CRT, unwind funclets) | 68 of 4392 (1.5 %) | 4836 of 93,698 (5.2 %) | 4324 functions, 88,862 B |

- Ghidra's own function list only, sizes only, no gap scan, range 0x401000-0x5A0000: 1,015,092 of 1,123,435 bytes (90.4 %).
  Same base as the earlier dates of this method: 48.1 % on 2026-12-23, 80.1 % on 2026-12-25.
- Function starts: 16,723, of which Ghidra 11,719, added by hooks 2520 (no Ghidra function there), by vtables 16, by calls and
  the gap scan 2468 (2461 of them by the scan).
- **Method change.** The figures of 2026-12-25 (54.2 % of the functions, 81.1 % of the bytes: 6675 of 12316 and 1,280,521 of
  1,578,223) were measured on another function list, before the 252 library functions were excluded. They are not
  comparable with the table above. The jump in bytes is partly the method, not only new ports.
- At 7252 hooks, unhooked in 0x401000-0x59FFFF by kind: static object glue 3057 (35,193 B), stubs of 16 bytes or less
  1037 (10,028 B), other 638 (57,207 B), jump thunks 94 (543 B), unwind/catch funclets 63 (1,783 B), exception-framed 6
  (2,285 B).
- Size of the unhooked "other" and exception-framed functions in that range: 1-64 B: 506 functions, 14,517 B; 65-256 B:
  85, 10,706 B; 257-1024 B: 48, 26,608 B; over 1024 B: 7, 8,350 B.
- **Sweep of 2026-12-28.** The 142 functions over 64 bytes were classified again (callers, data pointers, strings). The
  first pass called 36 of them game code. Of those, the ones that rebuilt code still calls by address were read in full by
  a second pass: all are MSVC6 STL instantiations (vector, deque, list and map members), so none was ported. The others
  were not read a second time; by the caller scan their callers are hooked, library code or unwind funclets. Weak points: the
  classes come from haiku agents; a few entries stayed unsure (0x403BF0, 0x408F20, 0x478B80, 0x49F860, 0x5948E0); calls
  through registers are not seen by the caller scan.
- **Second read (2026-12-28, after the sweep).** All 142 functions over 64 bytes were read again from the disassembly.
  It found two portable functions the sweep had missed, both now rebuilt: the whole-file reader 0x58A8C0 and the config
  section constructor 0x595370. 0x588DF0 (a `CFile` constructor) has no caller or pointer in the image, and 0x588C30 is
  called only by it: not ported, member types not known. The addresses marked as game code besides these (0x4D4DDD,
  0x4E58F5, 0x4E62F5, 0x4E6E45, 0x4EA110, 0x41AE7C, 0x46B8D3, 0x4F41C9, 0x4F4106, 0x4E40BC, 0x4E9FA7) start in the middle
  of a function (they use a frame set up earlier): pieces split off by the gap scan. Their owners are all hooked (a
  caller and pointer scan, then the two that are switch cases or catch blocks by hand: `LoadRacePlaylists` 0x4F3C80 and
  `FileExists` 0x4E3F60). A further reading settled the nine unsure ones: 0x405090, 0x46ACE0, 0x46AFA0,
  0x488540, 0x49E570, 0x49F9E0 and 0x4FC250 are container code (tree insert and clear, vector insert, `copy_backward`),
  and 0x4795A0 is the `std::deque` map growth (the deque of the eco sector kind queue). 0x40C3B0 is game code (a floor
  lookup in the map at 0x682A08) with no call or pointer in the image: not ported.
- **What rebuilt code still calls unhooked** (counted before the two ports above): the STL members above, the XML and config map helpers, 34
  `atexit` destructor stubs of CSupplyPriorityVar, and a few stubs and compiler-generated destructors. Of the 506
  functions of 64 bytes or less, a caller and data-pointer scan finds 468 reachable: 194 `atexit` and guard stubs, 33 by
  their shape (CRT, allocator, import or delete calls) and 241 read by haiku agents. The 241 are config-variable static
  initializers, unwind handlers, `std::auto_ptr` destructors and STL tree, list and copy helpers. No game logic was found.
- Unhooked vtable slots: 17 slot functions. 16 are jump thunks (among them the CRT pure-virtual 0x5B037A). The 17th is
  0x5B0221 (28 bytes, kind "other"), not examined.
- Checks used: `tools/checkrets.py` (stack clean-up of every hook); `tools/checkgfxrets.py` (the GfxEngine hooks);
  `tools/checkdllrets.py` (the EconomyAI hooks); the emulator comparisons in `tools/test/emu/` (section 1); seed traces and
  screenshots against original runs (`tools/test/seedrun.ps1`, `tools/test/run.ps1 -Original`); the game's trace log.
- Test switches take the full `kHooks` name (`-Skip`, `S4REBUILD_SKIP`); short names skip nothing (`docs/testing.md`).

Hook totals recorded in the wave notes, for orientation: 6739 (2026-12-25), 6759, 6763, 6799, 6906, 6926, 6929, 6931, 6936,
6937, 6940, 6948, 6955, 6956, 6959, 6976 (2026-12-28).

## 1. Rebuilt code that no run has reached

Hooked or rebuilt, but the tests named here never reached it, or only a direct call from rebuilt code did. Each item says
what would settle it. "Listing only" means it was compared with the disassembly by review, not run.

### 1.1 Lobby, network and multiplayer

- The lobby and network classes are hooked, but nothing with two players has run. Not run: 0x577ED0, 0x577260, 0x578220
  (network handlers), 0x57D0E0, 0x57BD70, 0x575100, 0x577540 (new-host handler, listing only), 0x577AD0, 0x57A310
  (join record, `SJoinRecord` layout), 0x57AB40 (needs unwind guards), 0x5754C0 (the netgame.ini reader; hooked, two reviews of
  the listing, the stack clean-up of its virtual calls is taken from the call sites), 0x572E20 to 0x57E9C0 in general.
  A multiplayer LAN test settles them.
- 0x57EA30 (`CSimpleNet::Construct`, network engine constructor) reads uninitialised stack bytes in the original, so its flag
  bytes may differ under the rebuild.
- 0x578840: the argument mapping of the `LoadMap` call should be checked with a network game.
- `CStateLobbyGameSettings::FillRecord` (0x4D0EF0), `CStateLobbyLoadMP::FillMapRecord` (0x4D14C0; read only), the lobby map
  settings HandleEvent 0x4D2690 (hooked; its multiplayer paths cannot have run), the lobby map list sorting and ping, and
  `CStateLobbyConnect::HandleEvent` join and search (0x4CC4A0; only the LAN create path ran).
- `CStateLobbyGameSettings` and `CStateLobbyLoadMP` have not run in the game: the path to them is not mapped.

### 1.2 Dialogs, panels and drawing

- Panel click test (`tools/test/paneltest.ps1`, 27 steps; `-Original` takes the reference shots): the two sets of screenshots
  are compared by eye. It found a crash in the statistic legend and wrong argument slots in the goods and settler statistic
  commands (0x4A1760, 0x4572E0).
- Panel refreshes that got no hits: 0x52E850, 0x5472F0, 0x56A990, 0x56C170, 0x532740, the refresh rows of `game/GuiRefresh*.cpp`,
  the in-game save dialog and `CDarkTempleRole::SpawnCurseSparks`. A test that opens the building and statistics panels and
  compares screenshots with `-Original` settles them. The statistics graph (0x568700, 0x569260) and the line list that wraps
  (`CLineList::FillControl`, 0x539100) need the same.
- Dialog procedures reviewed, not run: 0x53EF70, 0x528320, 0x52F840, 0x5541F0, 0x568400, 0x528760, 0x52B210, 0x52CCC0,
  0x52F2A0, 0x532AD0, 0x55D200, 0x55F340, 0x5648B0, 0x567D90, 0x56D630, 0x527C20, 0x52BAA0, 0x52C460, 0x52DC30, 0x52E300,
  0x52ECC0, 0x530D60, 0x5335F0, 0x535270, 0x55D9F0, 0x55E880, the keyboard shortcuts 0x561B70, the join record 0x57A7A0,
  the multiplayer handlers 0x5783F0, 0x578840, 0x57B4B0 (with 0x578140), 0x4D4290. Dialog 4 control 0x2EC (0x5674E0) was run by no test, and the
  message procedure of the statistic graph ran only when driven by hand. A GUI click test with screenshots (dialogs 0x0F,
  0x1B, 0x1F, 0x2B) is the next test to write; two reviews of this kind found wrong arguments or control ids.
- The eco and end statistic dialog procedures (0x542C60, 0x538AF0): the end statistic details dialog was driven by hand
  (win by cheats, player bar, scroll, wheel, back); the eco statistic dialog needs an economy game and was not reached.
- The random map parameters dialog procedure (0x548070) runs; few buttons were pressed (paste, code, name edits, add-on
  buttons are listing only).
- Dark Tribe, load menus, credits, tutorial, slideshow and victory states: not run by the latest tests. The Settle and Bonus
  Add-On screens need a click run. MD2 ran in the German Gold+ installation up to the briefings; OK reports the missing map
  (`Map\Campaign\mcd2_*.map` is not installed there). The MD3 main menu button shows with the GOG `game.lib`; its menus were
  not opened.
- Ported, reviewed, never run in the same review: the placed constructors of CPlant and CShadowHerb, the load constructors
  0x439D00 and 0x43B240, the event sender 0x53D5F0, the vehicle event 0x469EA0, the save check 0x4E6750, the debug profile
  commands 0x481880 and 0x481940.
- Start-up CPU speed loop (0x4E31B0): compare the reported MHz with the original. `CpuProbe::TscSpeed` (0x4E3290) runs at every
  start and gives 2095 to 2097 MHz, as the original. `CpuProbe::CmosSpeed` is not reached (no caller passes the selecting range).
- `ShowVersionTxt` (0x582300) runs at every start; without a `Version.txt` only its exception path runs.

### 1.3 Map, tiling and flood fill

- `CTiling::FlushPendingRecord` (0x51E510): 0 hits in the walk test. `CTiling::InitRecords` (0x51E410) is called directly by
  `InitRecordsDefault`. `UnlinkTile` (44 hits) and `AllocRecord` (77) run in the random map only; the roundtrip does not count hits.
- `CTilingBlock::Publish` (0x5200B0): its entry hook never fires because `CTiling::BuildBlocks` calls it directly. Its output (the
  record table at 0x9040F8 and the per-cell grids) is unverified. `TileLinks::RemoveEntry` (0x51ECA0) has the same problem
  (called directly by `RemoveFromRecord`, 1236 calls).
- Flood fill (0x51FB90): the byte-array and the slot-ring overlap at 0x903E1D. Whether the walk relies on the overlap is not
  settled. A pause at a known point of the walk would show it.
- `FloodSectorTiles` (0x521270): no caller in the exe, not run.
- 0x51E883, 0x51E8D3, 0x51E946 (callers of `UnlinkTile` and `AllocRecord`) and 0x51FBDD, 0x51FCCB, 0x520F16, 0x52144C (callers
  of `TileWalkQueue::Push`) are not named; their owning functions are not identified.
- `game::map::TileIdSet` (0x51E9F0, 0x51EA00): owner not identified.
- `CMapCheck::Match` lowercases the name but uses the needle as it is: the table texts must be lowercase, which was not checked.
- Map and object loading: the cart `ConstructForLoad`
  (0x45FD40, no test save has a cart), the gardener and geologist loaders (no gardener save), `CEcoSector::ConstructForLoad`
  (0x498070; the branches for record versions 5 and 6, current saves are version 7). `CHive` and `CMushroom` placing and
  loading need a map with mushrooms and hives.

### 1.4 Movement, vehicles, ships, catapults and other roles

- Walker family (`game/movement`): walk states 1, 2, 4 and 5 never ran. Worker and Catapult cell and record overrides are
  unverified; the Catapult `CellClosed` has no test. Ship `CellFlagClear` and `CellClosed` run only in the viking boat test
  (`tools/test/viking-ship-move.ps1`). Base slots 8 (`PendingNextPos`) and 9 (`NextStep`) are unverified; slot 13 (`Priority`)
  is not reached by romans1 (a mutation left it identical). `SetFlagsAndAttach`, `SetCurrent`, `Goal` and the destructors did
  not run in any test. The ship's viewpoint (the boat reaching the clicked point) was not confirmed by a screenshot.
- Destructors of decorative entities (CTree, CPlant, CMushroom, CShadowHerb, CStone, CHive): no run destroys one. A run that
  destroys a plant, a stone and a mushroom exercises the three destructor hooks.
- Catapult and warship: romans1 gives hits only for warship slot 2. Not reached: catapult slot 4 and the carrier function;
  `CCatapult` slots 33, 47 and 36 (kinds 6 to 10 and 36 of the warship slot 47 are not exercised by the test save);
  `CCart::SearchFreeCellSecondRing` (caller not identified); `CSettler::HealthCap`; `CVehicle::FindOwnedNeighbour`;
  `CCatapult::LoadFromNeighbourPile` (hit in `1-walk-catapult-test` only); the catapult destructor 0x463810; warship slots 1, 3
  and 4. The "100 CRASH exception 0xE06D7363" lines in romans1 are first-chance C++ throws; the control run has the same count.
  No baseline exists for the other counts (section 5.1).
- `CCatapultMixin::StepState`, `Callback1/7` and `CallSlot2` must keep their slot calls virtual: `CWarShip` passes its own mixin
  with other slot bodies, and direct calls crashed romans1 at tick 2. The mixin's slots 3 and 4 stay virtual because a void slot
  returns a value in eax.
- Donkey (`CDonkeyRole`): slot 17 (needs 0x4742F0 and slot 28 of the object), slot 33 (SEH frame, copies a block to a global),
  slot 9 (needs 0x449370 and the job manager at +0x58), the load constructor 0x448110 (reads through an MSVCP istream), the
  destructor 0x4480E0 and `HasTableEntry` 0x448D00: none reached by romans1.
- Slot 19 of six building roles, the free and house worker dumps and walk advance, `CManakopter::Slot25`, the building site dump
  (listing only). Slot 5 (the settler's draw record) is compared by `tools/test/emu/draw_diff.py`.
- Building site step (0x42B3C0): checked by the listing and by seed traces; `tools/test/emu/step_diff.py` does not cover it.
- `CStorageBuildingRole::ProduceForNextKey` (0x43AA50), `TakeFirstStateZeroPile` (0x43ACA0) and `CBuildingSiteRole::PostEventToPiles`
  (0x42CA20): no caller found in the image. The eax they leave is not reproduced.
- Hit counts of the 16th wave: only `IBuildingRole::LoadFromStream`, `DequeRecord::BuyBack` and `CEcoManager::CellSuitsKind` were
  hit in the test set. `CEcoManager` slot 6 (`RecordNearObjects`, 0x4F7F20, rebuilt 2026-12-27) is called by no test run.
- `CEcoManager` slot 2: the fix that zeroes the `CEcoListItem` fields (commit 7e868cf) may differ from the original's stack
  garbage in the element's other fields. Settled by comparing the original's element construction with the port.
- Eco vector: `EcoVector::InsertQueues` (0x476FD0) and `DequeRecord::Drain` (0x476E40) run when eco sectors are built; only the
  reallocating case of the insert is reached by a fresh sector. `EcoVector::EraseQueues` (0x4775A0) needs a vector with more than
  43 records. `EcoVector::InsertDword`, `ResizeQueues` and `InsertByte`: not seen to run.
- Gardener loader (`CGardenerRole::Load`) and the geologist loader: not run.
- `CAIAgentDarkTribeAttack::OrderKindList` (0x5020F0) and `CMilitaryBuildingRole::UpdateTerritory` (0x401E30): no test calls them.

### 1.5 AI

- `CAITaskForceDerived::Route` (0x517750), `AIMapCell::NearestKind` (0x508D50), `CAITaskForceDerived::SubStep` (0x5177D0),
  `HeadCell` (0x5177A0), `PostFlagAtTarget` (0x517720) and `CAIMain::StopPartGlobals` (0x5085C0): the seed A/B shows only that
  traces are unchanged; the paths may not run. A hit counter settles it (needs the user's go-ahead, see the skill).
- Dark Tribe attack: the attack on `1-dark-test` starts only with the gate switch (`S4REBUILD_ATTACK_GATE_DIV`,
  `S4REBUILD_ATTACK_GATE_OFF`). It reaches CHECK and stays there because the targets search (0x5020F0) returns 0 on every tick.
  The cause is not found; BUGS 115 is open (the finder flag is stored as a byte). The attack helper 0x502840 is listing only.
- `CAIAgent::SetOwner`, `CAISectorAI::Construct`, `CAIDarkTribe::Construct` and `NoObjectNear` are called directly by rebuilt code,
  so there is no hit counter: check a mission with computer players and a Dark Tribe mission.
- Sector AI SEH frames are not mirrored: a constructor that throws on out of memory does not unwind the parts built.
- Task force slot 12 (`CAITaskForceDerived::Pick`, calls `PickFromFour` with eight stack arguments): the argument mapping is
  read, not confirmed. `CAITaskForce::CreateForPlayer` (0x515060) is not in `unit_diff.py`.
- The flag word at +0x38 of `CAITaskForce` (bit 0x2000 and the bits set by `SetObjectFlags`) is not named.

### 1.6 Lua, XML and configuration

- Lua 3.2.1 core: replaced by the upstream library in `dependencies/lua-3.2.1`, built into the DLL. `lua/LuaCore.cpp` calls it,
  and the 61 wrapped entries of the exe are hooked to the same functions. Not covered by the checks:
  - **Script commands:** only those the test maps' scripts call have run; most of the library's functions never have.
  - **Errors:** raised on purpose only through `SLuaHolder::DoString` and the library's own functions (`S4REBUILD_LUACHECK=1`).
    The library leaves by `longjmp`, which can skip C++ destructors in a rebuilt function that Lua calls.
  - **Saves:** mission saves load across the old and new DLL, but no script variable was checked to keep its value.
  - **Arithmetic:** the library computes with SSE2, the exe's copy used the x87. Non-integer results could differ in rounding,
    which matters in multiplayer against the original game.
  - **Debug commands:** `dbg.av` and `dbg.scv` (rebuilt) are not run by any test.
  - Nightly workflow not yet run with the Lua sources and licence files (as of 2026-12-25).
- The Lua command functions of 0x47F900 to 0x4874FF are rebuilt. 0x485480 is the time-limit victory callback (mode 3, hooked).
  0x47F630, 0x47F720 and 0x47F870 are Lua helpers with no reference in the exe; none is rebuilt (the ports of the first two were removed on 2026-12-29).
- XML: the loaders use AdvXMLParser 1.1.4 (the tenth wave). Their paths for a missing or damaged file are not tested (the bridge
  rejects a damaged document). `XmlDocument` slot 2 (0x5904F0, 0x593E00) belonged to the removed parser. 0x5A28D0 (`XmlDeclaration::Write`, slot 5 of the
  XmlDocument vtable 0x604DF4) is not hooked. Not run by any test: the text node clone, the comment constructor with the default
  owner, both processing-instruction constructors, both `XmlFlaggedNamedNode` functions and the destructor 0x590BE0.
- `CConfigManager` `GetInt`, `GetFloat`, `GetString`: only `GetInt` and `GetString` are hit by the test runs. The stream readers
  (0x40BC30, 0x40BD60), 0x41E0B0, 0x4183D0, 0x47F900 and 0x484500 are listing only.
- `ConfigSection::Write` (the array and float cases) and `CEcoFlaggedPairList::Assign` were called by no test run (2026-12-27).
- The config variable thunks covered by `CONFIG_VAR` hooks are static-initialiser glue; see section 5.3.
- `RegisterClass` (0x408770): the signature of its tree insert 0x409380 is not reconciled.
- `OwnerTables`, `NameValueMapHolder` and `XmlFlaggedNamedNode` are guessed names.

### 1.7 Engine DLLs

- **GfxEngine.dll** (286 hook entries). Hooks run in the test set; the rest is listing or emulator only:
  - `GfxDevice::InitCommon` (0x18C0C5C0) is not exercised on this machine (the other device path runs). Error paths, the `isNT4`
    surface targets and the "already initialized" return have not run.
  - `RenderResource` (0x18C15CD0) and `RenderObject` (0x18C15EF0) are rebuilt but no module of the game imports them; they were
    checked by the listing and by `gfx_diff.py` only. `RenderResource` leaves the second map offset 0 where the original has stack
    garbage if the offset call writes nothing.
  - The hardware object draws: slot 5 (0x18C0AB30) and slot 2 (0x18C0A3E0) are compared by the placement test (10709 calls, 6614
    helper calls, no mismatches; slot 2 made few helper calls). `DrawObjects` (0x18C11BB0) was compared with `S4REBUILD_OBJDIFF`
    (no mismatches on software and hardware runs).
  - Not reached by any run, listing only: the hardware loops of the three groups in `Fill`, queue C, the software pixel copies and
    byte-size entries of `Lists`, the edge-of-map checks of `Ground`, the unknown-variant draws of `CellObjects`, and in `Finish`
    the icon list end (0xFF), the selection-rectangle clamps and its hardware surface lock. `Fill.cpp` is still one statement per
    instruction (checked by script); to do: merge its three groups and replace the emulated registers and flags.
  - 0x18C22550 (object draw slot 5) draws the building-spot markers and is only reached by the placement test.
  - The delta draw calls the rebuilt software rasteriser directly; 0x18C2E8CB itself is not hooked.
  - `HardwareProbe::Run` (0x18C01000): compared on this machine, where it succeeds; no failure path has run.
  - `GfxCacheManager::AddRecord` (0x18C03DF0): no run passes it a fraction; its strip path was compared with forced fraction values.
  - `CInstallationInfo::CheckGfx34` (0x4E19A0) writes `Gfx\34.gfx` as the original does; the file was unchanged after the test set.
  - The hardware object branches of `InitHardware` have not run (`ObjectHardware = 0` in the runs that were counted).
  - `MapProjection::CellExtent` (0x18C064B0): 20,000 random cases match in a targeted emulator comparison.
  - Retried and not ported: hand-written register-input code. 0x18C2B7B0, 0x18C2C050 and 0x18C2E610 are not function entries.
  - Not wiped by `S4REBUILD_GFXWIPE`: the strings, variables and resources of the DLL.
- **GuiEngine2.dll**: 0x18808020 (ext tooltip refresh), 0x18802150 (owner-image blit) and 0x18803C70 (dialog render) are not
  ported; the original runs. The owner-image lookup had swapped arguments and an 8-byte buffer for 0x2D0 bytes (fixed); the
  owner-image blit is still original. `GetWrapPosition` read a control field at +2 instead of +4 (fixed).
- **SoundEngine.dll**: the voice chat (VCStart, 0x190013A0, 0x19003C55, 0x19003CFE, 0x19003DC3, 0x19003EA9) and 0x190028CC are
  not ported; the original runs. `SoundEngine OnStreamFinished` never ran. Fade and `UpdateFades` are called as members by rebuilt
  code, so the hook log cannot show them; no test checks the fade behaviour. The sound was heard in game (2026-12-24), no test
  checks its output.
- **MapAccess.dll**: `MA_OpenMapFile` (0x19C01130) and the catalog functions it calls are not ported.
- **BB_Support.dll**: `LoadDbgHelpDll` and its framed helpers, the `Activate*` functions, 0x180024F1, 0x18002477, the deleting
  destructors, `CBBSupportLogFile::Open` and the other log setup, `TracePrint` and `DbgReport` are not ported.
- **MapGenerator.dll** (51 hooks, the four exports among them): equal to the original for ten settings. Ported but not hooked,
  because no run of the original calls them (GenerateRandomMap calls several directly, so some do run): `CellField::PickPair`,
  `MapGenDiamond::Construct`, `MapGenDiamondB::Construct`, `MapGenDiamondB::RelaxCell`, `MapGenGrid::Allocate`,
  `MapGenGrid::SetCell`, `MapGenLcg::PickBranch`, `MapGenPath::CountFreeNeighbours`, `MapGenPath::Trace`, `MapGenPath::Walk`,
  `MapGenPointList::FindClearCell`, `MapGenRandomSource::BuildGlobalTable`, `RebuiltInitRandomMap`,
  `TerrainPasses::GetRandomMapGeneratorInterfaceVersion`, `WordGrid::Clear`.
- **DLL wave of 2026-12-28:** 162 further hooks (EconomyAI 262, BB_Support 69, MapAccess 48 in total; a few in GuiEngine2,
  VideoEngine and MapGenerator). Seed traces with the new hooks on and off are identical (romans1, roman03, dark02); the
  83 hooks no test reached were compared with their listings.
- **EconomyAI.dll** (147 hooks, 2026-12-27): seed traces of romans1, vikings1 and mayans1 are identical with all hooks on and off;
  `tools/checkdllrets.py` reports 0 mismatches. 88 of the hooks are called by those runs; 59 are not reached and were reviewed
  against the listing. Not ported: the large functions of the range (the state machine 0x198115A0, 0x198130D0, 0x19803670,
  0x19801300), 0x1980B370, 0x1980C6B0 and the list's `Clear` 0x19802E40. SEH frames are not reproduced. Class and member names are
  guesses; `EcoDecisionPlanner` and `EcoSectorPlanner` both describe the vtable 0x19816298 and should become one class.

### 1.8 Infrastructure and other classes

- Statistics: `StatisticPlayerRecord` (0x1128 bytes) names each player's block where type and extent are known. Raw: the slot tables,
  the kind tables without a bounds check (3 and 4, the unchecked counters), the event pair-count table and a few single words.
  `StatisticKindBlock.hpp` overlaps the record. To verify: `PlayerStrengthBase` (0x4B9B00) and `PlayerMaxDisplayStrength` (0x4B9B20)
  appear to read the dword 4 bytes before the field the update writes; the rebuild keeps what the original reads.
- `CStatistic::PlayerWord106C` (fifth wave) and the `CTransportShip` destructor body have no dedicated test.
- The trace printer 0x4F6970 is hooked; its twin 0x4F69F0 (log stream writer) is not ported.
- Debug dumps (vtable slot 1) are compared with `tools/test/emu/dump_diff.py` on fake objects; the game tests do not reach them.
- The packed format: encoder and decoder are rebuilt and checked (`docs/packed-format.md`). The encoder's block writer 0x59F410 is
  rebuilt and called from the rebuilt encoder, so it has no entry hook. 0x59F300 (`PackedEncoder::Construct`) is rebuilt with no
  hook and was not compared with the listing.
- The two `CTradingBuildingRole` target getters and `CNameValueMap::ValueByName` were not seen to run (sixth one-function wave).
- `CFileEx::Delete` (0x58A6B0) has an adjustor of `add ecx, -0x50`, matching the FX sub-object; `CFile` member destructor 0x4039F0
  has no unwind action and did not run in any test.

### 1.9 Test-only and checker-only items

- `tools/test/emu/*.py` (dump, step, draw, panel, unit, gfx diffs) compare rebuilt against original code in an emulator. They do
  not start the game, and none is a substitute for a run.
- `CAIAgentAttack_Search.cpp` was committed with LF where the repo uses CRLF (7452c30); fix with a line-ending commit (section 5.2).

## 2. Hit-count tables from the last measured runs (2025-12-25)

The tables below are from the walk test, the mayans roundtrip and the random map (`S4REBUILD_COUNT=1`). They are kept
as the evidence for section 1.3. Entries marked "entry not counted" run inside rebuilt code that calls them directly, so the
entry hook does not fire.

| hook | walk | roundtrip | random map | note |
|---|---|---|---|---|
| CTiling::FlushPendingRecord (0x51E510) | 0 | not counted | 0 | the walk and the random map never reach it |
| CTiling::InitRecords (0x51E410) | 0 | not counted | 0 | called directly by InitRecordsDefault (entry not counted) |
| CTiling::UnlinkTile (0x51E650) | 0 | not counted | 44 | runs in the random map only |
| CTiling::AllocRecord (0x51E790) | 0 | not counted | 77 | runs in the random map only |
| CTilingBlock::Publish (0x5200B0) | not measured | not measured | 0 | called directly by rebuilt BuildBlocks (entry not counted) |
| TileLinks::RemoveEntry (0x51ECA0) | not measured | not measured | 0 | called directly by RemoveFromRecord (1236 calls; entry not counted) |

Batch 3 and 4 hooks in the random map (`S4REBUILD_COUNT=1`): `TileWalkQueue::Push` 1982, `TileLinks::ReplaceEntry` 4,
`TileLinks::Create` 124, `TileLinks::Release` 165, `TileLinks::ReleaseEntries` 56, `TileRecord::Release` 38;
`TileLinks::AppendEntry` 1776, `RemoveFromRecord` 1236. The roundtrip gate has no hit counts.

## 3. Still original (unhooked code), by area

Unhooked function entries with what blocks them, as far as known (checked against `kHooks` on 2026-12-28). This is not the
full list: `tools/unhooked.py` writes that (section 6). Unhooked does not always mean unported: see the terms at the top.

Unhooked bytes in `other` and exception-framed functions by area (2025-12-25 measure, approximate): network
0x572000-0x57FFFF (9 KB), in-game GUI 0x527000-0x56FFFF (19 KB), lobby 0x4CC000-0x4D4FFF (9 KB), config and STL
0x595000-0x59AFFF (19 KB). The Lua command functions 0x47F900-0x4874FF are rebuilt.

### 3.1 Map and tiling

- 0x526330: the table C loop of 0x526260 (ship registry). Open: the meaning of the four entries per bucket (cell ids, packed) and the
  second counter table at 0x9F94C0. Tables B and C are at 0x9F8CB4 and 0x9F94B4.

### 3.2 Effects and the x87 helper

- 0x4A22C0 is hooked and rebuilt (the x87 fill that `CEffects::FillFreeHeadSpan`, 0x4A3800, calls). The game runs its x87 with
  control word 0x0C7F (64-bit extended precision, measured at load). Clang's `long double` on this target does not match, so the C++
  port is approximate. It depends on the FPU precision mode and on the per-kind table at 0x5D6E18. Its record function pointer and
  its status-word branch are not verified.

### 3.3 Player, sector and eco AI

- Dead function at 0x4EBF10 (no callers, BUGS row 6): not rebuilt.
- `AIMain::players[]` is still `void *`. `CAIMain::Event`: only type 2 is typed by MapPosition; the other branches use `a` as a
  player id or int. `CAITaskForceShamans::SendEvent1C` (0x5086A0) is also used by the Squad task force as a member event; a shared
  name fits better.

### 3.4 Task forces

- The base task force's child list has no class yet; its links are raw pointers in the header.
- 0x518845 and 0x518EE6 are branches of `AStarTiling::FindPath` (0x518730, ported). Older notes that list them predate the port;
  check the header before use.
- Derived task forces: not every own function of them is analysed; their destructors call the rebuilt base body.
- Search callers 0x523A14, 0x524EF4, 0x52512A and 0x5254AF (the CAStar64 search callers of the walkers) are outside the family and
  original by design.

### 3.5 Vehicles, ships, catapults

- Warship: the class at owner+0x50 is unknown.
- Catapult kind 36 helper (0x46C350, rebuilt): the names of the record fields are guesses.
- Decision open: the role pointers of CSettler (+0x64), CBuilding (+0x58) and CPile (+0x58) hold an owned ISettlerRole-like pointer;
  the barrack role constructor has not been traced.
- Ferry: `CFerryShip::FindPathToFreeNeighbourCell` (0x465C90) is hooked.

### 3.6 Infrastructure and utility classes

- CTrace (vtable 0x5F4FE0): the printing twin 0x4F6970 is hooked; 0x4F69F0 (setw and ostream through the IAT) is not.
- CStringEngine / CStringEngineEx: the loader 0x4F5250 is hooked (text file `Txt\S4_Texts.dat%d`).
- CStdCargoCounter: the vtable store in a function at 0x4810DE was not read, so the class has no constructor here.
- CEntityEvent (vtable 0x5C2524) and CEntityTask (0x5C3018): records used as ad hoc structs in the building, pile and animal headers.
  A comment in `CCarrierRole.cpp` calls 0x5C2524 "guess: CEntityTask"; RTTI says CEntityEvent. Their virtual functions were not read.
- CDestructor (vtable 0x5D6AE0): slot 0 is the CRT pure-virtual 0x5B037A. No code of its own.
- CS4ErrorException and CS4InvalidMapException: exception classes, thrown through the helper, not rebuilt as classes.
- Objects without a known owner are named after their address in `game/unnamed`: the four static string holders (0x7B7618,
  0x7B43D8, 0x7B76E8, 0x7B75D8), the 350-record array at 0x72E148, and the object of 0x590BE0. `OwnerTables`, `NameValueMapHolder`
  and `XmlFlaggedNamedNode` are guessed names.

### 3.7 Others

- Game host and network: 0x57AB40 (needs unwind guards), 0x57EA30 (rebuilt; reads uninitialised stack bytes, see 1.1).
- Map and object loading: 0x473030 and 0x475A50 are hooked (see 1.3).
- Config and XML: 0x5963E0 (the command line reader; `ret 0xC`) is hooked; 0x408770 (`RegisterClass`) see 1.6.
- VC6 `std::` tree, vector, list and deque instances stay original (for example 0x4423F0, 0x47A500, 0x4B20A0, 0x478B80, 0x4783A0),
  as do the standard-library tree functions 0x496FC0, 0x497040, 0x4970A0 and 0x595180 to 0x59ACB0.
- 0x5693F0 (`CLocalStatisticGraph::DialogProc`, hooked) is the statistics dialog procedure that the fourth wave of 2026-12-25 drove
  by hand (time spans, series buttons, zoom, tabs). The function itself is 1930 bytes with x87 code and three jump tables.
- 0x5815E0 and 0x581760 (`TraceText::AssignFrom`, `FrameStatisticsLine::Update`): commented out in `kHooks` (the inlined MSVC6 string
  code has not been compared with the listing).
- Looked at, not ported: 0x582EC0 (shaped like an exception funclet), 0x594270, 0x599D30 and 0x59A150 (STL instances), 0x59EC00 (looks
  like CRT), and functions of the XML reader that were replaced with AdvXMLParser.
- 0x420B50 (BuildingInfo.xml loader) is hooked and uses AdvXMLParser (tenth wave).
- 0x4100E0 (ObjectInfo.xml loader) is hooked; its catch funclet (handler 0x5B1A17) is untraced.
- 0x46D560 (warship mixin slot 4): the earlier crash came from a misread immediate; fixed (`OwnerOf`). A sweep of every kHooks entry
  found no other misread immediate.
- 0x50DAA0 has no owner class. Its `this` is an offset into a block; settle by finding the block's type from its writers.
- 0x4B02F0 and 0x515030 read globals (0x794C0C/10, 0x80727C) that no document names; 0x4AB5E0 has no direct callers.
- 0x404750 (FindSaveChunk, hooked): the owner is `io::CMapFile` by the chunk finder's shape; the caller types its `data` as `void *`,
  so the class is inferred, not proven. Check the object's real type where it is made.
- Globals with two readings or unsettled widths: 0x794298 (donkey and cart readings may differ), the player table 0x7D19B4, 0x77985C
  and 0x7B93CC (two pointer types each); merged with two readings of one address (meaning unsettled): 0x7B8BA0, 0x66E5D6, 0x629BC8,
  0x794294, 0xA326A0 to 0xA326A8, 0xA329F5. Width differences at 0x732C78 (uint8 / int32), 0x8076C8 (int32 / uint32), 0x66E5C4.
- 0x59F300 is `PackedEncoder::Construct`: rebuilt and hooked (2026-12-28), not compared (see 1.8).
- Still unhooked and referenced, by the scan of 2026-12-27: about 800 functions, about half in the library area from 0x595000; the
  scan gave 458 library or runtime, 260 portable, 80 blocked, 1 dead (99 of the portable ones are config variable thunks that
  the `CONFIG_VAR` hooks already cover). The rest has not been sorted.

### 3.8 Lua core

The exe's Lua 3.2.1 core (about 0x5A3470 to 0x5AFE00, 438 functions) is replaced by the upstream library (see 1.6). The other 377
functions are no longer reached. They are not hooked, so `tools/unhooked.py` still counts them.

### 3.9 Dated history of the engine DLLs

- EconomyAI.dll and MapGenerator.dll: see 1.7.
- Engine DLL hooks of 2026-12-24 (EventEngine, GuiEngine2, SoundEngine, VideoEngine, BB_Support, MapAccess): ports are reviewed by
  agents against the listing; that caught GetWrapPosition and the owner-image lookup, which were fixed. The list of hooks that the
  load, selection and quick-save runs never called (EventEngine 30 of 44, GuiEngine 10 of 38, SoundEngine 50 of 88) is in the
  earlier revision of this file and in `git log` for this file; the hit counts were not repeated.
- Video playback: checked with ShowVideos = 1 (the three intro clips, same picture as the original); `Set_555_GfxMode` and the size
  getters did not run.
- Batches 60 to 67: the constructors of the static objects 0x4CCFF0, 0x4D1840, 0x4E26E0 and 0x4E9BB0 read byte [esp+3] after
  `push ecx`, the high byte of `this`, which is always 0 for the real callers. Their destructors 0x4D17A0 and 0x4E2670 wait for them.
  Skipped, not ported.
- Exceptions: the DLL is built with C++ exceptions since batch 40-51; unwind actions are `msvc6::UnwindGuard`. No test forces an error
  path, so no unwind action or catch of those ports has run.

## 4. Merge candidates (report only, no code change)

From the vtable scan of the role classes (`RoleCatalog.hpp`, 28 vtables; the scan script is in a scratchpad, not in the repository;
it compared the instructions with 0x400000-and-above immediates masked). Each group is only a candidate: read both bodies before
merging, and keep class-specific calls in the class.

| Slot | Meaning | Classes | Insns | Note |
|---|---|---|---|---|
| 1 | dump / save | pile roles (AnyWhere, BuildingSite, Deliver, Production, Storage, Trade; 0x4194A0 ... 0x41C3A0), EyeCatcher | 18 | pile saves share the IPileRole layout (check the word at +0x04) |
| 1 | dump | FarmBuilding, GatherBuilding; Residence, Simple | 35, 36 | may be the same dump with different class prints |
| 2 | scalar deleting destructor | 22 building classes | 11 | candidate for one helper (each class stores its own vtable first) |
| 7 | type setter (SetEntry / SetType) | 12 building classes | 19 | masked globals may differ (type tables) |
| 14 | unknown (IBuildingRole's slot 16 forwards to it) | FarmBuilding, GatherBuilding, SmallTemple | 3 | small: read first |
| 19 | scalar deleting destructor of the pile roles | the six pile classes | 11 | candidate for IPileRole |

Other unknown slots with pairs: 5 (BigTemple, DarkTemple, Residence; FarmBuilding, GatherBuilding), 13 (AnimalRanch, Barrack; WorkUp),
16 (BuildingSite, Deliver), 18 (FarmBuilding, SmallTemple).

Engine DLL candidates: `EcoDecisionPlanner` and `EcoSectorPlanner` (EconomyAI, see 1.7).

## 5. Open points without a rebuilt-code owner

### 5.1 Test validity

- **Layout-dependent divergence, cause unknown (2026-12-23).** A build of the wave after 2186dd39 differed from the a9f07d3a build in
  the `romans1` seed trace from tick 70, reproducibly. Adding one unused function to an unrelated file made the traces match, so a
  latent fault depends on how the DLL is laid out; it may be older than the wave. The committed build matches on `building-test`,
  `romans1` and `dark-test`, which does not show the fault is gone. Ruled out: the three wrong return values fixed in the same commit,
  and compiler uninitialised or missing-return warnings (none). Skipping hooks in 16 blocks at a fixed layout restored the base trace for
  no block. Not examined: indirect and virtual callers of hooks, return values passed on through a caller, rebuilt-to-rebuilt calls.
  Settle by watching the first diverging write.
- **`CDecoObjects::CreateObject` (0x40EFD0)** was ported again (the ninth wave). An earlier port diverged in the `romans1` seed trace from
  tick 10; with this one the trace matches over 4,000 calls. Groups B, C, F, G and the pooled ring paths were not reviewed separately.
- **Stale objects.** `build.cmd` recompiles by timestamp: a source restored with its old timestamp after a temporary edit keeps the edited
  object file. Delete the object or touch the source before a test run.
- **Skip names.** `-Skip` and `S4REBUILD_SKIP` match the full kHooks name only. Gates that ran with short names compared the rebuilt code
  with itself and are void: this affected the FindNeighbour gate in 4e05c4d0 and earlier. The corrected gates are in the commit messages
  from d7efd4da on. `S4REBUILD_SKIP` no longer turns off direct symbol calls (they bypass the address hook), so a seed A/B that skips a
  symbol-called routine compares the same code.
- **C++ exception counts.** The walk test logs 25 lines with 0xE06D7363 (first chance); the random map logs 27. No baseline has been
  measured for these counts, so a change is not known to be harmless.
- **Random map screenshot** is checked by eye, not by a script. The check screenshot of the decorative test shows the Game Settings
  screen, not the in-game map, so it does not confirm that the map renders.
- **Seed trace flake.** One run of the dark-test seed comparison gave 6 of 7 trace lines (the all-hooks run ended before tick 70); a rerun
  gave 7 of 7. The trace is limited by wall-clock time, so rerun before judging a seed comparison.
- **Seed trace length.** The seed-trace runs play about 5 seconds (`s4-test` skill); a longer run is not compared.
- **Roundtrip load list:** mayans saves load from the campaign list (no `-FreeMaps`, `-Row 1`); check the "loading save" line.
- **Gfx wipe and original runs.** `S4REBUILD_GFXWIPE=0` and `S4REBUILD_SKIP` of a GfxEngine hook keep the original code running; a
  GfxEngine hook left out with `S4REBUILD_SKIP` needs the original code (`main/src/engine/gfxengine/README.md`).
- Before a virtual call is made direct, run `tools/checkwrappers.py` with the new `WrapperId.hpp` row: siblings under the pointer's
  interface may override the slot. A wrong one can write a broken savegame without any fault; only loading it shows that ("It was not
  possible to start the game"), in the original too. To narrow it down: save with `S4REBUILD_SKIP=wrapper:...`, then
  `loadtest.ps1 -Original`.
- **Hit counts.** `S4REBUILD_COUNT=1` counts only the entry hooks. Rebuilt callers that call a port directly (noted above) are not counted.
- **Void thunks with a returned eax.** The hooks of 0x41FBA0, 0x476070 (CMapObjectMgr::Kill) and 0x476940 are void, but some original
  callers pass the eax they leave on to their own caller (CPileManager::KillPile and the CBuildingLists and CAnimal ports return it).
  No caller reads it at the call itself; whether a further caller does is not traced. `CStorageBuildingRole::ProduceForNextKey`
  and two more (section 1.4) leave an eax that is not reproduced.
- **Split prefixes do not block a hook.** A patch is a 5-byte jump over a function that is replaced whole; the original is never resumed,
  so a jump that ends inside an instruction is harmless (several such addresses are hooked). What does block one: a function shorter than
  5 bytes, or a branch from outside into bytes 1 to 4.

### 5.2 Tooling and repository

- **Line endings.** `CAIAgentAttack_Search.cpp` was committed with LF where the repo uses CRLF (7452c30). Fix with a line-ending commit.
- **`dev.txt`** is a goal prompt for the rebuilding agent, not documentation.
- **Untracked source files.** 11 files under `main\src` were untracked on 2026-12-28 (see section 0).
- **Old XML parser removed (tenth wave).** `main/src/io/xml` and its tests were removed; the 134 hooks of that parser were removed with it and
  their addresses are listed in `tools/excluded.txt` (with the 118 never ported). Hooks of the old parser that earlier sections name
  (0x5906B0, 0x591920, 0x5904F0, 0x593E00, 0x58AB00, 0x58AB50) are history: they run the original code again.

### 5.3 Other open checks

- **Gardener and geologist loads**: verify the entries with a save that has gardeners (none in the tests).
- **FindPath (0x518730), tile-id bound and runtime watch.** The static reading of the open-list count (frame slot `esp+0x4105C`) is done,
  but the runtime check is not. A tile id of 0x8000 would alias the candidate records (index `0x105C + 8 * tile`) and the count slot,
  if terrain ids reach 0x8000. Whether they do depends on the tileset size and is not checked. Settle with a cdb watch on the count slot
  (s4-rebuild skill, debugging.md) and a tileset size check.
- **Config variable thunks** (99 of the unhooked "portable" functions): these are static-initialiser glue of `config/configvars.inc`,
  covered by the `CONFIG_VAR` hooks. Their count is too high in the scan.
- **Fifteenth and later waves: not reached by the tests.** Of the hooks that the save/load, seed and random map runs check, 0x478290 and
  0x58AB00 and 0x58AB50 were hit in the fifteenth wave (2026-12-24); 0x58AB00 and 0x58AB50 are no longer hooked (section 5.2). The rest
  of those waves was read against the listing only.
- **Statistics graph procedures** 0x56C680 and 0x56AFC0 ran when driven by hand (2026-12-27); their caller uses them directly.

### 5.4 Virtual methods that only mirror an original vtable
- `CHJBMgr` is `final`, has no subclass, is not saved and is not shared with a DLL, yet its seven methods are `virtual`.
  Only comparison runs need that: an original function left in by `S4REBUILD_SKIP` calls through the vtable and reads
  the fields at their original offsets. Making them ordinary methods would remove the vtable and the
  `-Wno-unnecessary-virtual-specifier` switch in `build.cmd`; its hooks could then only be skipped as a group.
  The same test applies to other converted classes. Not decided (2026-12-29).

### 5.5 Catch-all blocks and layering

- `CATCH_ALL_TRY` (msvc6.h) stays: the original's `catch (...)` also catches hardware faults, which a real `catch (...)` built
  with `-fexceptions` does not. The real `catch (...)` blocks already in the sources are not yet checked against that.
- `engine\economyai\sector\EcoSectorParent.hpp` includes a `game` header (`IAIEcoManager`), against the layering rule that
  engine code does not include game code.

- The CMake build does not link: it has no `dlltool` step for `main\imports\*.def` and does not link the runtime and
  engine import libraries that `build.cmd` links (found by review 2026-12-30, not tried). The nightly build uses
  `build.cmd`.

## 6. Re-measuring

1. Build (`build.cmd`), then list the Ghidra functions: `tools\ghidra.ps1 Funcs.java <log> <funcs.txt> 0x401000 0x5C0000`.
2. `python -I tools/unhooked.py <S4_Main.exe> build/S4Rebuild.exe <funcs.txt> [list.txt]` prints the numbers of section 0 (hook count,
   coverage by range and kind, unhooked vtable slots) and, with `list.txt`, every unhooked function. Use absolute paths when the call
   goes through a shell: the script opens its arguments as given.
3. Class coverage: `python -I tools/gen_class_coverage.py` (writes `docs/class-coverage.md`).
4. Hook total and checks: `tools/checkrets.py` (game hooks), `tools/checkgfxrets.py` (GfxEngine), `tools/checkdllrets.py` (the other DLLs).

## 7. Dated history

- 2026-12-18: older notes (`REWRITE.md`, `docs/remaining-*.md`, `docs/ship-registry-map.md`, `docs/role-method-duplicates.md`) were
  consolidated into this file; those files no longer exist.
- Waves of 2026-12-25 to 2026-12-28: the wave notes that were in this file are reduced to their open items above. Hook totals per wave
  are in section 0. Each port was reviewed against its listing; the wave logs listed which of them the tests reached, and the
  open ones are in section 1.

## Virtual calls and global addresses that stay (2026-12-28)

Calls on objects whose class is proven are direct, through wrappers that keep the raw call for `S4REBUILD_SKIP`: the static
objects behind pointers the exe never writes (`CAIMain` excepted, see below), the two add-on objects, the catapult and
warship mixins (slot 0). Those left stay for one of these reasons: the receiver is a `void *`, `ObjectBase` or an interface
pointer; the slot has several bodies or is chosen at run time; it is a DLL or engine object, or one whose class is not
proven (`CLogic` +0x20, the listener, the icon layer, the config manager, where `GetConfig` 0x5994E0 has two construction
paths); or the call is the `S4REBUILD_SKIP` branch of a wrapper. Unproven or blocked: `CPile` slot 10 in
`CEcoSector::ServeKindQueues`, `CEcoManager` slots 13 and 66 in `RecordNearObjects`, `CAIMain` slots 2 and 14, slot 10 of
the soldier roles (the callers pass `eax` on from a function rebuilt as `void`). The test set does not reach the catapult,
warship and clipboard calls.

Inline `GAME_VAR` uses that were not turned into accessors are GfxEngine DLL addresses, addresses computed at run time and
entries of constant tables. Since the later pass, `GAME_VAR` appears in function code only through accessors, some of
them address-typed helpers (`Float32At`) or placeholders (`GlobalDwordAt5CA4DC`) whose meaning is not known. Constant
table addresses are still passed as pointers in loaders, dialog tables and RTTI lists.

A third pass over 367 receivers (2026-12-28) converted only the calls on the two single-class members of `CLogic` (`effects` and `futureEvents`); for the others the class is not proven, the object belongs to the engine or a DLL, or the return type differs from the rebuilt body. A build with `S4R_COUNT_WRAPPERS=1` showed that `CallSchedule`, `CallPlaceResourceEntry` and `CallAddEntry` run in none of the test routes (save, load, random map, mouse selection, Romans 1 and dark-test starts): those call sites are untested at run time.

## Return values in eax: what is not covered (2026-12-28)

The scan for thunks that leave less in eax than their callers read covers direct `E8` callers only: not virtual slots, and
not a caller that passes eax on to its own caller. `CShamanRole::TakeJob` (slot 10) is a `void` thunk whose eax
`CSoldierRole::RoleStep` returns; the original's value differs per path and no reader of it is known.

## Numbered member names that stay (2026-12-28)

About 220 members are still named after their offset (`field04`, `word26`, `byte17C`), and about 100 more are `unknown*`.
Haiku agents traced the readers and writers of most of the numbered ones in the original: the usual case is a member that is
only constructed, loaded, saved or dumped without a label. Some were not scanned (for example `SListBRecord`,
`FogRevealNode`, `TransportCargo`), and the scans did not cover every subclass or unhooked function. Many new names are
inferred from use; unchanged object code does not show that a name is right.

## Open access violations (2026-12-28)

Two intermittent ones were seen earlier: after loading a save (a bad sprite index read in the graphics lookup) and on a
random map (a bad id reaching `game::ai::AttachRecord` 0x508400 from the AI event handler). On the current build nine load
tests and eight random-map tests ran clean. Neither cause is proven; two related defects were fixed in between
(AddObjectRecord calling 0x41A2A0 without the pile, the 0x49E210 hook freeing at a wrong offset).
With a temporary trace for ids above 0xFFFF in `CAIMain::Event`, five replays of seed 643405 ran clean and the trace
did not fire.

One report from a Gold+ installation (2026-12-28): a random map crashed at tick 5 with C0000005 in ntdll, the heap
apparently overwritten with text. That build predates the wrong-free fix in `EcoSectorAgent::RecomputeCellRecords`
(2707a70d), the likely cause; not reproduced. A recurrence with a later build is a new fault.

A third one was found on 2026-12-28 and is fixed: `User\6er-Metzel.map` started with `-Map` crashed about a second after the
start (`CAIPlayerAI::AddFreeObjectsToSlotList`, or settler creation). The start skips the lobby, so random-race players kept
race 5, which indexes past the race tables; it now draws the races as the lobby does (0x4CE490). Only maps with random
races started that way were affected, and it does not explain the two crashes above.

## Tools

- `tools\test\emu\priority_selftest.py` fails since independence step 2: the DLL's own heap and other imports are not
  resolved in the emulator, and it sets the transport priority variables at their old addresses.
