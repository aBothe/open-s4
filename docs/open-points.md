# Open points of the rebuild

What is still unverified, undecided or not rebuilt. What the program still takes from the original binaries is in
`independence.md`; the facts about each rebuilt function are in the header comment of its source file; the bugs of the
original are in `../BUGS.md`. Settled items and dated measurements are not kept here (see the git log of this file).

Terms used below:

- **Not run** means no test reached the code. Such items are checked against the listing only, and stay open until a run
  settles them.
- **Unhooked** means only that `kHooks` in `main/src/GameStart.cpp` has no entry with the address. It does not mean "not
  rebuilt" or "dead": rebuilt code often calls rebuilt code directly.
- Addresses without a DLL name are those of `S4_Main.exe`.

## 1. Rebuilt code that no run has reached

**Seen running on 2026-12-30** (build 10c7b790 with `-finstrument-functions`, under `routes.ps1`, `screens.ps1`,
`paneltest.ps1`, seven seed maps and five saves; this says the function ran, not that each of its paths did): 0x401E30,
0x4183D0, 0x42B3C0, 0x448110, 0x469EA0, 0x4742F0, 0x476FD0, 0x4B9B00, 0x4B9B20, 0x4D0EF0, 0x4D2690, 0x4E3290, 0x5085C0,
0x51E410, 0x51E510, 0x51E9F0, 0x51EA00, 0x51ECA0, 0x51FB90, 0x5200B0, 0x538AF0, 0x561B70, 0x568700, 0x569260, 0x572E20,
0x577ED0, 0x578140, 0x57A310, 0x59F300, 0x59F410. The items below that name them still stand where they are about a
result being checked, not about the code running.

**What each part needs:**

| Part | One PC, scripted | Needs |
|---|---|---|
| 1.1 lobby and network | lobby screens, game settings, hosting without a joiner | a second machine (multiplayer) for joining and every handler of a received record; a Windows firewall answer from a person the first time a build hosts |
| 1.2 dialogs and drawing | dialogs, building and statistics panels, random map parameter buttons, eco statistic, Add-On screens, shortcuts | MD2 and MD3 maps of another edition; a person to judge the reported CPU speed |
| 1.3 map and tiling | maps with mushrooms and hives, a gardener save, a cart save | a person or a debugger to pause in the flood fill; 0x521270 has no caller |
| 1.4 movement and roles | ship, catapult and vehicle orders | a person to judge the ship's viewpoint |

Hooked or rebuilt, but the tests named here never reached it, or only a direct call from rebuilt code did. Each item says
what would settle it. "Listing only" means it was compared with the disassembly by review, not run.

### 1.1 Lobby, network and multiplayer

- Of multiplayer only a short LAN game between two PCs has been played. Not known to have run: 0x577ED0, 0x577260, 0x578220
  (network handlers), 0x57D0E0, 0x57BD70, 0x575100, 0x577540 (new-host handler, listing only), 0x577AD0, 0x57A310
  (join record, `SJoinRecord` layout), 0x57AB40 (needs unwind guards), 0x5754C0 (the netgame.ini reader; hooked, two reviews of
  the listing, the stack clean-up of its virtual calls is taken from the call sites), 0x572E20 to 0x57E9C0 in general.
  A longer LAN test settles them.
- 0x57EA30 (`CSimpleNet::Construct`, network engine constructor) reads uninitialised stack bytes in the original, so its flag
  bytes may differ under the rebuild.
- 0x578840: the argument mapping of the `LoadMap` call should be checked with a network game.
- `tools/test/lobby.ps1` hosts a game and walks the map settings (sorting, custom maps, random map) and the game settings
  (race, colour, weapon, chat, ready). It does not reach `CStateLobbyLoadMP` (`FillMapRecord` 0x4D14C0 is read only there;
  its button was greyed out), the multiplayer paths of the event handlers, or joining and searching in
  `CStateLobbyConnect::HandleEvent` (0x4CC4A0), which need a second machine.

### 1.2 Dialogs, panels and drawing

- Panel click test (`tools/test/paneltest.ps1`, 27 steps): its screenshots are compared by eye with those of an earlier build. It found a crash in the statistic legend and wrong argument slots in the goods and settler statistic
  commands (0x4A1760, 0x4572E0).
- Panel refreshes that got no hits: 0x52E850, 0x5472F0, 0x56A990, 0x56C170, 0x532740, the refresh rows of `game/GuiRefresh*.cpp`,
  the in-game save dialog and `CDarkTempleRole::SpawnCurseSparks`. A test that opens the building and statistics panels and
  compares screenshots with an earlier build settles them. The statistics graph (0x568700, 0x569260) and the line list that wraps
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
- `tools/test/menus.ps1` opens the Add On and Mission CD menus with their campaigns, Tutorial, the Load Game lists and
  Single Player (credits: `screens.ps1`); all drew correctly on 2026-12-31. Its last three steps (Dark Tribe briefing)
  have not run as a script. Slideshow and victory states: not run by the latest tests. MD2 ran in the German Gold+
  installation up to the briefings; OK reports the missing map (`Map\Campaign\mcd2_*.map` is not installed there).
- Ported, reviewed, never run in the same review: the placed constructors of CPlant and CShadowHerb, the load constructors
  0x439D00 and 0x43B240, the event sender 0x53D5F0, the vehicle event 0x469EA0, the save check 0x4E6750, the debug profile
  commands 0x481880 and 0x481940.
- The demo page of `CStateSlideshow` (`ShowHtml`, 0x4ED430, from the destructor 0x4DC9E0) was not run after its fix.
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

- Lua 3.2.1 core: replaced by the upstream library in `dependencies/lua-3.2.1`, built into the program. `lua/LuaCore.cpp`
  calls it. Not covered by the checks:
  - **Script commands:** only those the test maps' scripts call have run; most of the library's functions never have.
  - **Errors:** raised on purpose only through `SLuaHolder::DoString` and the library's own functions (`S4REBUILD_LUACHECK=1`).
    The library leaves by `longjmp`, which can skip C++ destructors in a rebuilt function that Lua calls.
  - **Saves:** mission saves of the original load, but no script variable was checked to keep its value.
  - **Arithmetic:** the library computes with SSE2, the exe's copy used the x87. Non-integer results could differ in rounding,
    which matters in multiplayer against the original game.
  - **Debug commands:** `dbg.av` and `dbg.scv` (rebuilt) are not run by any test.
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

- **Graphics engine** (`engine/gfxengine`), replaced. The test set runs it; the rest is listing or emulator only
  (`common/engine/gfxengine/README.md`, "Open"):
  - `GfxDevice::InitCommon` (0x18C0C5C0) is not exercised on the development machine (the other device path runs). Error
    paths, the `isNT4` surface targets and the "already initialized" return have not run.
  - `RenderResource` (0x18C15CD0) and `RenderObject` (0x18C15EF0) are imported by no module of the game. `RenderResource`
    leaves the second map offset 0 where the original has stack garbage if the offset call writes nothing.
  - Not reached by any run: the hardware loops of the three groups in `Fill`, queue C, the software pixel copies and
    byte-size entries of `Lists`, the edge-of-map checks of `Ground`, the unknown-variant draws of `CellObjects`, and in
    `Finish` the icon list end (0xFF), the selection-rectangle clamps and its hardware surface lock.
  - `Fill.cpp` is still one statement per instruction; to do: merge its three groups and replace the emulated registers and
    flags.
  - `GfxCacheManager::AddRecord` (0x18C03DF0): no run passes it
    a fraction.
  - `CInstallationInfo::CheckGfx34` (0x4E19A0) writes `Gfx\34.gfx` as the original does; the file was unchanged after the
    test set.
- **EconomyAI** (`engine/economyai`), replaced. Seed traces on three maps matched the last build with the DLL
  (2026-12-30). Probably not reached: vector growth, AI object slots 2 and 3, scoring branches that only some goals take.
  SEH frames are not reproduced. Class and member names are guesses; `EcoDecisionPlanner` and `EcoSectorPlanner` may be
  one class.
- **RTComp.dll**, replaced (`resources/logos`). Its out-of-memory and channel-count errors are not tested.
- **Replaced DLLs**, what the comparisons did not cover:
  - Sound (`engine/audio`): no test checks the output or the fades, and no run without a sound device was made. Voice
    chat is not provided.
  - Video: the three intro clips were checked with `ShowVideos = 1`.
  - Map generator: compared with the original for four settings (`independence.md`).
  - Map reader: compared on four maps and the menu's map list.
  - GUI: menus, panels, statistics and tooltips were compared by screenshot; dialogs no route opens were not.

### 1.8 Infrastructure and other classes

- Statistics: `StatisticPlayerRecord` (0x1128 bytes) names each player's block where type and extent are known. Without a bounds
  check: the kind tables 3 and 4 (the unchecked counters). To verify: `PlayerStrengthBase` (0x4B9B00) and `PlayerMaxDisplayStrength` (0x4B9B20)
  appear to read the dword 4 bytes before the field the update writes; the rebuild keeps what the original reads.
- `CStatistic::PlayerWord106C` (fifth wave) and the `CTransportShip` destructor body have no dedicated test.
- The trace printer 0x4F6970 is hooked; its twin 0x4F69F0 (log stream writer) is not ported.
- Debug dumps (vtable slot 1) are compared with `tools/test/emu/dump_diff.py` on fake objects; the game tests do not reach them.
- **Saving** (seen 2026-12-23, cause unknown): in one of 34 `savetest.ps1` runs the save ended in the middle of the data and
  loading it gave "invalid map exception"; the game had probably hung and been killed. If it recurs, take thread stacks
  under cdb (`.claude/skills/s4-rebuild/debugging.md`) before the game is killed.
- The line "file could not be loaded: Gfx\9.p24" in the load log is not yet compared with the original.
- **Building markers:** the walk over the marker list (`S4R_GfxIconGet`, 0x402F30) starts at the front on every call
  (2 to 4 ms per frame on a large map).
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

## 3. Unnamed, unknown and not ported, by area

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

- 0x5815E0 and 0x581760 (`TraceText::AssignFrom`, `FrameStatisticsLine::Update`): commented out in `kHooks` (the inlined MSVC6 string
  code has not been compared with the listing).
- Looked at, not ported: 0x582EC0 (shaped like an exception funclet), 0x594270, 0x599D30 and 0x59A150 (STL instances), 0x59EC00 (looks
  like CRT), and functions of the XML reader that were replaced with AdvXMLParser.
- 0x4100E0 (ObjectInfo.xml loader) is hooked; its catch funclet (handler 0x5B1A17) is untraced.
- 0x50DAA0 has no owner class. Its `this` is an offset into a block; settle by finding the block's type from its writers.
- 0x4B02F0 and 0x515030 read globals (0x794C0C/10, 0x80727C) that no document names; 0x4AB5E0 has no direct callers.
- 0x404750 (FindSaveChunk, hooked): the owner is `io::CMapFile` by the chunk finder's shape; the caller types its `data` as `void *`,
  so the class is inferred, not proven. Check the object's real type where it is made.
- Globals with two readings or unsettled widths: 0x794298 (donkey and cart readings may differ), the player table 0x7D19B4, 0x77985C
  and 0x7B93CC (two pointer types each); merged with two readings of one address (meaning unsettled): 0x7B8BA0, 0x66E5D6, 0x629BC8,
  0x794294, 0xA326A0 to 0xA326A8, 0xA329F5. Width differences at 0x732C78 (uint8 / int32), 0x8076C8 (int32 / uint32), 0x66E5C4.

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
- **C++ exception counts.** The walk test logs 25 lines with 0xE06D7363 (first chance); the random map logs 27. No baseline has been
  measured for these counts, so a change is not known to be harmless.
- **Random map screenshot** is checked by eye, not by a script. The check screenshot of the decorative test shows the Game Settings
  screen, not the in-game map, so it does not confirm that the map renders.
- **Seed trace flake.** One run of the dark-test seed comparison gave 6 of 7 trace lines (the all-hooks run ended before tick 70); a rerun
  gave 7 of 7. The trace is limited by wall-clock time, so rerun before judging a seed comparison.
- **Seed trace length.** The seed-trace runs play about 5 seconds (`s4-test` skill); a longer run is not compared.
- **Roundtrip load list:** mayans saves load from the campaign list (no `-FreeMaps`, `-Row 1`); check the "loading save" line.
- Before a virtual call is made direct, check that no sibling under the pointer's interface overrides the slot. A wrong
  one can write a broken savegame without any fault; only loading it shows that.
- **Void thunks with a returned eax.** The hooks of 0x41FBA0, 0x476070 (CMapObjectMgr::Kill) and 0x476940 are void, but some original
  callers pass the eax they leave on to their own caller (CPileManager::KillPile and the CBuildingLists and CAnimal ports return it).
  No caller reads it at the call itself; whether a further caller does is not traced. `CStorageBuildingRole::ProduceForNextKey`
  and two more (section 1.4) leave an eax that is not reproduced.

### 5.2 Tooling and repository

- **Line endings.** `CAIAgentAttack_Search.cpp` is committed with LF. Fix with a line-ending commit.
- **CMake** does not link: it has no `dlltool` step for `main/imports/*.def` and does not link the runtime and engine import
  libraries that `build.cmd` links (found by review 2026-12-30, not tried). The nightly build uses `build.cmd`.
- **Test build** (`build.cmd test`): `main/test/ai/AIDiffCells.cpp` names functions that no longer exist, so it does not
  compile (found 2026-12-30).
- **Emulator tests** (`tools/test/emu/`): `priority_selftest.py` fails (the program's own heap and imports are not resolved in
  the emulator). The camera cases of
  `float_selftest.py` fail: they compare the data of `GfxEngine.dll`, where the rebuild keeps no state (2026-12-30).
  The others have not been run since `S4Rebuild.dll` became `S4Rebuild.exe`.
- **`dev.txt`** is a goal prompt for the rebuilding agent, not documentation.

### 5.3 Other open checks

- **Gardener and geologist loads**: verify the entries with a save that has gardeners (none in the tests).
- **FindPath (0x518730), tile-id bound and runtime watch.** The static reading of the open-list count (frame slot `esp+0x4105C`) is done,
  but the runtime check is not. A tile id of 0x8000 would alias the candidate records (index `0x105C + 8 * tile`) and the count slot,
  if terrain ids reach 0x8000. Whether they do depends on the tileset size and is not checked. Settle with a cdb watch on the count slot
  (s4-rebuild skill, debugging.md) and a tileset size check.
- **Config variable thunks** (99 of the unhooked "portable" functions): these are static-initialiser glue of `config/configvars.inc`,
  covered by the `CONFIG_VAR` hooks. Their count is too high in the scan.
- **Statistics graph procedures** 0x56C680 and 0x56AFC0 ran only when driven by hand.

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

## Slot calls and offsets that stay (2026-12-30)

No engine DLL is loaded and the `S4REBUILD_SKIP` routes of the wrappers are gone, so calls on the program's objects are
ordinary virtual calls and their fields are members. What is left, and why:

**Slot calls and raw vtables**
- `UnownedFunctions_Wave11.cpp` calls slot 2 of `SortedEntry` through its vtable pointer: nothing creates these entries, so
  the class cannot be told.
- `engine\gfxengine` and `engine\guiengine`: COM calls (DirectDraw, Direct3D) and the GUI engine's own dialog blobs and
  function tables.

**Offsets on memory that is no object of the program**
- Pixel, byte-grid and word-pool buffers: the tiling state's block arrays, `TileLinks`' word pools, the walk lists, the
  random map preview, `RowMaskConflict523020`.
- File, mapped-view, chunk and output buffers: `CFileEx`, `CMapFile*`, `PackedSort`, `CGfxManager`, `CTextManager`, the
  load records of piles, building lists, settlers and sparse maps, `SaveLoader`, `SaveGameWriter_Objects`.
- Structures of Windows, sockets and Lua; network packets (`CGameHost_Mid`, `CGameHost_Small`).
- Static tables read by address or stride (ring steps, cell offsets, walking cells, AI object tables), the stack frames of
  `AStarTilingFindPath`, `RangeTally` and the candidate records of `AStarTilingPaths`.

**Compiler and layout mechanics**
- The reference count of `msvc6` strings (`ptr - 1`, `ptr - 2`), the array cookie in `CRingBuffer_CEvn_Logic`, the
  virtual-base adjustments in `CFileEx`, `TreeColor` in `msvc6_map.h`, pool free lists.
- Owner from member (`CCatapultMixin`, `CWarShipMixin`), hook `this` adjustments (`CAIDarkTribe`,
  `CEcoManager_DestroyElementArrays`).
- Views the original's bugs need: the read of address 0x58 in `CEcoManager::RoleSumForKey`, the unbounded index into the
  42-byte record of slot 51, the sector constructor's clear loop that runs across several members.

The one-line `Call*` forwarders that the wrappers became (`CDarkTribe`, `CRandomMaps` and others) can be inlined.

## Assembly that stays (2026-12-30)

Short blocks are C++ now; float ones were compared side by side under the game's control word (24 bit, truncating). Left:
- SEH and `fs:0` code, `int3` sites, `cpuid` and `rdtsc` probes, the deliberate null read of the debug command, the
  `.drectve` export, empty compiler barriers, control word and MXCSR switches.
- The runtime stubs `_ftol`, `_CIpow`, `__chkstk`, `type_info`.
- Pixel loops and naked blitters (`Lists.cpp`, `GuiBlitA`, the grey blitters of `GuiBlitB`), long transcribed listings
  (0x57D810, the event dispatch of `CEntityEventDequeRecord`, `PerfTimer_Sweep7`, `CConfigManager_Wave11`).
- Float code whose result depends on 80 bit values or on the precision in force: `fistp` products and multi step chains of
  the map generator, the economy AI's scoring and `ScoreKeyedNode`, the engine's scale and compare helpers.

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

## Render flake on `2-building-test.map` (`S4REBUILD_MAP`)

About half of the runs with all hooks do not draw some buildings (mines, neighbours of the oil press) or the piles of
production buildings. The simulation is identical (seed trace), and the graphics files and building image calls match.
Leaving out only the hook of `CAIPlayerAI::Load` (0x50D520) drew everything in 8 of 8 runs, although `Load` never runs at
map start and its body matches the original. The cause is unknown. The pile slot 5 (`CPile::FillUpdateRecord`, 0x41A230)
has been hooked since; whether the flake is gone is not shown.

## Open access violations (2026-12-28)

Two intermittent ones were seen: after loading a save (a bad sprite index read in the graphics lookup) and on a random map
(a bad id reaching `game::ai::AttachRecord` 0x508400 from the AI event handler). Neither cause is proven; two related
defects were fixed and later load and random-map runs were clean.

A Gold+ installation reported a random map crashing at tick 5 with C0000005 in ntdll, the heap apparently overwritten with
text. That build predates the wrong-free fix in `EcoSectorAgent::RecomputeCellRecords` (2707a70d), the likely cause; not
reproduced. A recurrence with a later build is a new fault.
