# State of the rewrite

As of 2026-12-14 (coverage figures; the narrative sections keep their own dates). What of S4_Main.exe (V2.50.1516) runs as rebuilt C++, and what is still to rewrite. The
details of each part (addresses, quirks of the original) are in `README.md`.

## Coverage

| | |
|---|---|
| code in S4_Main.exe | 7443 functions, 1,123,435 bytes (Ghidra) |
| rebuilt | 297,929 bytes of original code, **26.5 %** (1425 functions by entry; the config thunks add no bytes here) |
| hooks | 2153 entries in `kHooks` (`src/dllmain.cpp`), 2152 distinct addresses |

Measured 2026-12-14 with `tools/ghidra.ps1 Funcs.java <log> <out> 0x401000 0x5A0000` (function sizes; the sum of the
function bytes is 1,123,435, the 7443 functions above), summed over the distinct addresses in `kHooks`
(`src/dllmain.cpp`) that are a function entry. 727 hook addresses have no function in Ghidra's table and add no bytes
here (not checked one by one), so the share is a lower bound. Inlined code that the rebuild replaces together with its caller
is not counted, so the real share is a little higher. Ghidra has no functions for some members of the load
states and for the dialog procedures at 0x53xxxx; their sizes were taken from the listing (up to the next
function, jump tables included).

Original bytes replaced, per file (measured 2026-12-06, not measured again; the menu files added since are in the README rows):

| file | hooks | bytes | what |
|---|---:|---:|---|
| `CGfxManager.cpp` | 48 | 15.4 K | CGfxManager: graphics files, index lists, images of settlers, buildings, objects |
| `CStateGame_Input.cpp` | 1 | 11.9 K | CStateGame::HandleEvent: all input of a running game |
| `CGameSettings.cpp` | 10 | 10.6 K | CGameSettings (CGameType.cpp): map loading, briefing texts, players |
| `CStateLocalType.cpp` | 36 | 8.4 K | single player menus, campaign 3x3, briefing, end statistics |
| `CStateLoadGame.cpp` | 24 | 7.6 K | "Load Game": CStateLoadType, CStateLoadGame, their dialogs, the save list, the loader |
| `CSoundManager.cpp` | 25 | 5.7 K | CSoundManager and the sound engine setup |
| `CStateMainMenu.cpp` | 2 | 5.0 K | GUI engine creation, main screen builder |
| `CConfigManager.cpp` | 12 (+219) | 4.9 K | configuration manager and variables |
| `CGameStateHandler_Render.cpp` | 13 | 4.6 K | render setup, resolutions, GfxEngine map callbacks |
| `CStateMainMenu.cpp` | 14 | 4.1 K | main menu state, start screens |
| `startup.cpp` | 19 | 3.3 K | startup helpers |
| `CFile.cpp` | 23 | 3.1 K | BaseLib CFile / CFileEx |
| `CStateGame_Run.cpp` | 5 | 3.0 K | CStateGame::Run, Extras dialog, quit, game end |
| `CGameStateHandler.cpp` | 4 | 2.7 K | game state handler init, main loop tick |
| `CGameRun.cpp` | 9 | 2.3 K | CGameRun::Run, camera, eco sector timer, player colours, statistics step |
| `CLogic.cpp` | 7 | 1.8 K | CLogic::Update and helpers |
| `winmain.cpp` | 1 | 1.6 K | WinMain |
| `CSavegame.cpp` | 1 | 1.5 K | writing a save game |
| `CExtraCD.cpp` | 18 | 1.2 K | add-on detection |

## Class coverage (2026-12-16)

Measured from the binary's RTTI (`tools\rtti.py ..\..\S4_Main.exe`, 338 distinct class names) and the source tree
(`class` or `struct` definitions under `main\src`). Approximate: the RTTI also lists library and template classes
(MSVC runtime, BaseLib and the CRT helpers, for example `CRingBuffer`, `TSparseMap`, `BadClassID`), which are not game
classes and are counted in the 79 below.

| | classes |
|---|---:|
| distinct class names in the binary (RTTI) | 338 |
| declared in the source (rebuilt, or declared for a rebuilt function) | 259 |
| named in a hook (`kHooks`) | 248 |
| not declared in the source (the rest: library classes, and game classes not rebuilt yet) | 79 |

The per-class list, with each class's status, is in `docs/class-coverage.md` (247 declared and hooked, 12 declared only, 79 not declared, of 338 distinct names).

By family (the RTTI counts of game classes): menu states 41, of which 36 have hooks; AI classes 59, of which the
manager, the base, the evaluation, attack, Squads and Dark Tribe families are declared (see the AI item above); entities
about 55 (CSettler, CBuilding and CPile are declared; the vehicles, their info classes and about 40 role classes are not yet).

## What works end to end

- Start, main menu, configuration, graphics and sound setup, shutdown.
- Single player: "The Three Races" campaign into a mission and back via the statistics.
- A running game: frame loop, all input, the tick order, logic step, camera, sound, statistics step.
- Writing a save game. A save of the rebuild loads in the original game (`tools/test/savetest.ps1`).
- "Load Game" from the main menu up to the loaded game (`tools/test/loadtest.ps1`), the loader included.

Checks used: `tools/checkrets.py` (stack cleanup of every hook, 0 mismatches), seed traces of a mission with
groups of hooks left out (`seedrun.ps1`, identical; the trace line also covers the statistics object and the
player colours), screenshots compared with original runs, and the game's own trace log.

## Added in this round

1. **`CFile.cpp`, CFile / CFileEx** (23 hooks). Everything that loads a file now goes through rebuilt code;
   checked with seed traces (Romans 1) and identical game trace logs. Four new quirks (README 47-51).
2. **The rest of the game tick** (`CGameRun.cpp`, 8 hooks): camera (x87 code compared instruction by
   instruction with the original), play time reminder, eco sector timer, player colours, CStatistic::Update
   and its three loops. Seed traces identical (Vikings 1, Mayans 1); the camera matched an original run in a
   screenshot. Following an object was not exercised.
3. **Writing a save game** (`CSavegame.cpp`, WriteSave 0x4E5D10). The two catch handlers were not triggered
   in a test.
4. **"Load Game"** (`CStateLoadGame.cpp`, 23 hooks): CStateLoadType and CStateLoadGame, their dialog procedures,
   the list rows, and the save list (0x4CB080, 0x4CB520, 0x4CB560, 0x4CB600 with its `catch (...)`). Lists
   and the loaded game compared with the original; seed traces of the loaded save identical with and
   without these hooks; Esc paths, an empty list and a quick save (which rebuilds the list) checked. Five
   new quirks (README 53-57). The `catch (...)` of 0x4CB600 was not triggered in a test.
5. **The loader** (`CStateLoadGame.cpp`, 0x4D5C50): the save's header into new game settings, the network object and
   the next state. Seed traces identical with and without it; a save that is gone gives the same error
   screen (`loadtest.ps1 -DeleteBeforeOk`, the `CBBFileException` catch). `catch (T&)` bodies can now read the
   caught object (`CatchTypeFrame::thrown`). Two new quirks (README 58, 59). A network game and the
   invalid-map catch were not exercised.

## Status of the earlier candidates (checked 2026-12-10 against `kHooks` in `main\src\dllmain.cpp`)

The earlier list of next steps (from 2026-12-06) is mostly done:

- **Per-tick statistics** (0x4B9CE0 `CStatistic::PlayerStat`, 0x4B72F0 and 0x4B74D0 stat values, 0x4BA040
  `UpdatePlayers`, 0x4BA070 / 0x4BA0B0 `UpdateValues` / `UpdateLand`, 0x4BA120 `Update`): hooked.
- **Play time message** (0x4F5F40 `CTextMsgHandler::ShowPlayerMessage`): hooked.
- **Text and message output** (the whole CTextMsgHandler range 0x4F5650-0x4F6730: Add, ShowChat, ShowText,
  ShowMessage and its variants, Age, Clear, Activate, Refresh, HandleEvent; Trace 0x4F69B0): hooked.
- **CScreenManager and the scrollers** (0x572480-0x5727A0 and beyond: Get, Reset, Destroy, Construct, Show,
  Current, CTextScroller::Init and Up): hooked.
- **Menu states** CStateTutorial, CStateMessageBox, CStateCredits, CStateVideo, CStateEcoStatistic,
  CStateVictoryScreen, CStateAOSplash, CStateSlideshow, CStateAOCampaigns and CStateCampaignDark: source files
  exist under `main\src\game\states`.

## What is still to rewrite (2026-12-10, on main at 695fce7)

Merged into main: the AI manager (CAIMain: constructor, Start, Stop, IsActive, the creator, the player slots, the event,
save and load), the base CAIAgent and CAIScheduler, the evaluation agents, the attack family (lifecycle, ticks and helpers;
CAIAgentAssignAttackers 0x503B00 stays original, BUGS 111), the Squads tick and its helpers, the Dark Tribe lifecycle, the
small Dark Tribe ticks, and the Dark Tribe attack tick with 15 helpers; the entities CSettler (destructors and the pool),
CBuilding (constructors, destructor, pool) and CPile (constructors, destructor, pool). Test switches (off by default):
S4REBUILD_ATTACK_GATE_DIV and S4REBUILD_ATTACK_GATE_OFF (the Dark Tribe attack gate).

**Menu states**: the binary has 41 state classes; all 41 have hooks, and the random map parameters menu is
partly rebuilt (HandleEvent is rebuilt; the dialog procedure 0x548070 and its helpers around 0x5472F0 stay original,
as do the calls into other subsystems that HandleEvent makes). Added in this round: the Add-On menus (7: CStateAOBriefing,
CStateAOCampaignBonus, CStateAOCampaignMayan, CStateAOCampaignRoman, CStateAOCampaignTrojan, CStateAOCampaignViking,
CStateAOCampaignsSettle; shared code in campaigns/AOCampaignCommon) and the MD2 and XMD3 menus (4: CStateMD2Briefing,
CStateMD2Campaigns, CStateXMD3Briefing, CStateXMD3Campaigns). Checked in game: the Add-On campaigns menu, the Roman,
Mayan, Trojan and Viking screens and the Viking and Roman briefings (same screenshots as the original), Esc paths. Not
reached here: Settle, Bonus, and the MD2/XMD3 screens (the add-on files are missing; tested only with the bypass switch
S4REBUILD_FORCE_ADDONS, where both the rebuilt and the original code draw the same corrupt screen). The lobby (5 classes, CStateLobbyConnect, CStateLobbyGameSettings, CStateLobbyLoadMP, CStateLobbyMapSettings, CStateLobbyMultiplayerType) is hooked. Checked in game: the Multiplayer screen, the Connect screen and the Map Settings screen (reached by Create) are identical to the original screenshots. GameSettings and LoadMP are hooked but not run in game (they need a network session, and the path to them is not mapped yet). The
Mission CD campaign screens and their back buttons are rebuilt and checked against the original (2026-12-10).
Not run in the latest tests: the Dark Tribe, load menus, credits, tutorial, slideshow, statistics and victory states
(see their README rows for what was checked when).

**AI** (game::ai; 59 classes in the binary): the economy agents are rebuilt (Gardeners, Geologists, MovingHome,
Recruitment, and Pioneers since 2026-12-15, `CAIAgentPioneers`; CAIWatchTowers since 2026-12-15, all eight slots, not reached in the tests; CAIEcoSectorAIEx since 2026-12-15, both slots, the body 0x507BA0 still original; CAIEventQueue since 2026-12-15, Front and Save, Load still original; CAIGoalCache since 2026-12-15, both slots, not run in game; CAIPlayerAI since 2026-12-15, Load and Save, sub-objects original, not run in game; CAINormalPlayerAI since 2026-12-15, Load and Save, base and list objects original, not run in game; CAIDarkTribePlayerAI since 2026-12-15, Load and Save, base and list object original, not run in game; CAISectorAI since 2026-12-15, Load and Save (slots 5 and 6), the other slots original, not run in game; CAINormalSectorAI since 2026-12-15, Load and Save (slots 5 and 6), the other slots original, not run in game; CAIDarkTribeSectorAI since 2026-12-15, Load and Save (slots 5 and 6), the other slots original, not run in game); not started: the 13 task forces (CAITaskForce*), the player AIs (CAIPlayerAI, CAINormalPlayerAI,
CAIDarkTribePlayerAI), the sector AIs (CAISectorAI, CAINormalSectorAI, CAIDarkTribeSectorAI, CAIEcoSectorAIEx), the
config classes (CAIConfigInt, CAIConfigIntEx), and the
singletons (CAIDarkTribe, CAIEventQueue, CAIGoalCache, CAIScripting, CAIWatchTowers, CAIShaman). The IAI interfaces
are pure virtual and need only their boundary. Still original in the rebuilt families: the Dark Tribe attack helpers
0x5020F0 (targets search), 0x5023F0 (attack start) and 0x502840 (attack check), called as calls. In game, the attack
on 1-dark-test starts only with the gate switch: it reaches CHECK and stays there, because the targets search returns 0
on every tick (cause not found). Bug 115 (the finder flag stored as a byte) is open. Also still original: the other
ticks of the other agent families, and the owner-side calls of the rebuilt ticks.

**Entities** (game::simulation and game::roles): not started: CVehicle and CVehicleInfoMgr (the info records of the
vehicles and buildings are done: game::info, 35 fixed-address records, constructors and size functions hooked, readers
original; see the README rows), and the about 40 role classes. Still original in the rebuilt classes: the creation
constructor and Save of CSettler, the save, the creator and slots 0 and 3 to 5 of CBuilding, and the getter and save of
CPile. The role pointer question (CBuilding +0x58, CPile +0x58 and CSettler +0x64 hold an owned ISettlerRole-like
pointer) is open: the barrack role constructor has not been traced.

**Open: the connect screens and network games** (lobby and net, not finished): the five lobby classes are hooked, but
their network parts are not. CStateLobbyConnect: HandleEvent 0x4CC4A0 (the keys and the join, create and search commands)
stays original. CStateLobbyMapSettings: HandleEvent 0x4D2690 and the map scanner 0x4D1DF0 (called by the ctor) stay original.
CStateLobbyGameSettings: the ctor 0x4CD0A0, body 0x4CD690, HandleEvent 0x4CE550 and slots 3 and 4 (0x4CDB60, 0x4D0EF0)
stay original. CStateLobbyLoadMP: the ctor 0x4D1180 and slot 4 0x4D14C0 stay original. GameSettings and LoadMP have
never run in the game: the path to them is not mapped and they need a network session. The network layer (CSimpleNet,
CGameHost, CClient, about 20 KB) is original; CNetGame's constructor, start and tick (0x57C6B0, 0x57C730, 0x57C860) are
called by address. Every open network part needs a multiplayer test (two game instances, or a host and a client on one
machine) before it is called done.

**Outside the menus, AI and entities** (unchanged): the save-header loader calls (0x4E69F0, the in-game save dialog
0x55E480 ...); the script library (0x4875F0, 0x487750, and the Lua command library at 0x47F900-0x487440); animals
(about 17 KB); path finding (CWalking: the state machine 0x523EA0, the neighbour scan 0x524700, the position setter
0x523A20, the switches 0x524CC0 and 0x524BD0, 0x524D00, and the subclass overrides; the base methods and the destructors
are rebuilt, see the README CWalking rows; CAStar64*); network (CSimpleNet, CGameHost, CClient, about 20 KB, needs
multiplayer tests); the in-game GUI dialog procedures (about 130 KB, 7.5 KB done).

Coverage numbers above were measured on 2026-12-14 (class counts: 2026-12-16): the class counts with `tools\gen_class_coverage.py` (the RTTI names, the source declarations and the kHooks names; it writes docs\class-coverage.md), the byte and function counts with `Funcs.java`. The earlier figures of 2026-12-10 and 2026-12-11 came from the same tools. The per-file table
is the 2026-12-06 measure.

## Open bugs

- **Sawmill invisible after a while (reported 2026-12-14).** After some time in a game the sawmill building disappears, leaving only the grass-less ground site. Not reproduced yet; build, mission and time into the game are unknown. Suspects: the earlier object-code commits (per-cell object lists 93fd5bd, LoadObjectByKind 96df94a, ReleaseObjectTasks 0339c15, ReleaseTaskLists 601fadd). Not suspected: the hook listing (the assumed-unused flag only marks entries; the trap only logs) and the release and callback changes 30d8354, 8e2eead, aa7a806, which call the functions the hooks already jumped to. To reproduce: run a mission (romans1 or a sawmill map) with the current build, then bisect the object commits by building each and checking for the disappearing sawmill.
