# State of the rewrite

As of 2026-12-10. What of S4_Main.exe (V2.50.1516) runs as rebuilt C++, and what is still to rewrite. The
details of each part (addresses, quirks of the original) are in `README.md`.

## Coverage

| | |
|---|---|
| code in S4_Main.exe | 7443 functions, 1,123,435 bytes (Ghidra) |
| rebuilt | 199,992 bytes of original code, **17.8 %** (747 functions by entry; the 219 config thunks add no bytes here) |
| hooks | 1120 entries in `kHooks` (`src/dllmain.cpp`) and the config table: 901 functions and 219 static initializers of the config variables |

Measured with `tools/ghidra.ps1 Funcs.java <out> 0x401000 0x5A0000` (function sizes), summed over the
addresses in `kHooks` (`src/dllmain.cpp`). Inlined code that the rebuild replaces together with its caller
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

## What is still to rewrite (2026-12-10)

Menu states: the binary has 41 state classes (`tools\rtti.py`); 25 have hooks, 16 do not, and the random map
parameters menu is partly rebuilt.

- **Add-On (AO) menus, 7, not started**: CStateAOBriefing, CStateAOCampaignBonus, CStateAOCampaignMayan,
  CStateAOCampaignRoman, CStateAOCampaignTrojan, CStateAOCampaignViking, CStateAOCampaignsSettle. The hub
  CStateAOCampaigns and the Mission CD screens are the pattern.
- **Lobby (multiplayer), 5, not started**: CStateLobbyConnect, CStateLobbyGameSettings, CStateLobbyLoadMP,
  CStateLobbyMapSettings, CStateLobbyMultiplayerType. Needs network tests (two sessions).
- **MD2 and XMD3 menus, 4, not started**: CStateMD2Briefing, CStateMD2Campaigns, CStateXMD3Briefing,
  CStateXMD3Campaigns.
- **Random map parameters** (CStateMDRandomMapParameters): steps 1 to 3b rebuilt (factory, constructor, dtors,
  Run, Open, the map preview 0x4DBC90 and 0x4DBD20, and the message handler HandleEvent 0x4DAF60 with all its
  cases). Still original: the dialog procedure 0x548070 (4.8 KB) with its helpers around 0x5472F0, and the calls
  into other subsystems that HandleEvent makes (map generator 0x4D3160 and 0x4D3170, LoadMap 0x4EE590, net game
  0x57C6B0 and 0x57C730, the refresh 0x5478F0, the callbacks 0x4CD040 and 0x4D18F0, the queue helpers 0x4C0200 and
  0x4C0230, 0x4C1EB0, 0x4F1530, 0x57D390).
- **Mission CD campaign screens**: rebuilt and checked against the original, back buttons included (2026-12-10).
- **Not run in the latest tests**: the Dark Tribe, load menus, credits, tutorial, slideshow, statistics and victory
  states (see their README rows for what was checked when).

Outside the menus (the larger blocks, unchanged):

1. **What the loader calls**: the settings from a save header (0x4E69F0) and the in-game save dialog (0x55E480 ...).
   Seed traces can check these.
2. **The script library**: the walkers 0x4875F0 and 0x487750, and the Lua command library at 0x47F900-0x487440.
3. **Animals, roles and buildings**: animals about 17 KB (`game/animals` has the first parts); path finding (CWalking*: still original are the state machine 0x523EA0, the neighbour scan 0x524700, the SetPosition setter 0x523A20, the switches 0x524CC0 and 0x524BD0, 0x524D00, and the subclass overrides; the base methods and the destructors are rebuilt, see the README CWalking rows; CAStar64*) and the AI (CAI*, about 60 classes). The AI manager CAIMain (the object at 0x7D8FE0) has its constructor,
 destructor body, Start, Stop, IsActive, tick, the player slots 7 to 10, the creator, the event (slot 11), the load and the save rebuilt (`game/ai/`, README).
 The base of the agent family, CAIAgent (vtable 0x5F5990: constructor, destructor, Load and Save, the no-op slot 2) and the
 scheduler's list helpers (CAIScheduler: Detach, Unlink, InsertSorted, SetKey) are rebuilt too. Still original: the subclasses of
 the agents (the DarkTribe agents: the lifecycle of all eight rebuilt (CAIAgentDarkTribeAttack's constructor, destructor, Init, Load and Save; the seven others' destructors and bodies, ManakopterHalls' Load and Save; their constructors are inline in the original 0x511040), and their ticks rebuilt in milestone 2 (Recruitment with its scale helper 0x5048E0; SquadManager with AttachMembers 0x5049A0, LinkNodes 0x504A80 and MarkObjects 0x504B00; Shamans, DarkGardeners, MushroomFarms, ManakopterHalls and the Manakopters' stub), the Attack tick (0x502BC0) and 15 of its helpers (0x501D50 to 0x5027A0) rebuilt in milestone 3, with the targets search 0x5020F0, the attack's start 0x5023F0 and the attack's check 0x502840 still original (called as calls; the Dark Tribe family is not complete until those three are rebuilt); and the other agent classes; the evaluation agents CAIAgentEvaluation, CAIAgentEvalDefence and CAIAgentEvalOffence are rebuilt; the attack agents CAIAgentAttack, CAIAgentIntruderCombat, CAIAgentSquads, CAIAgentGlobalSuicideMission, CAIAgentSuicideMissions, CAIAgentThieves and CAIAgentTowerOccupation have their constructors, destructors, bodies, and the save and load of Attack and GlobalSuicideMission rebuilt, with the ticks of Thieves, TowerOccupation and SuicideMissions rebuilt too, and the intruder tick with its three helpers, the global suicide tick with its search FindTarget, and the attack tick with its helpers 0x503730 to 0x503EE0 (the list helpers and the target helpers), except AssignAttackers 0x503B00, which stays original (BUGS 111); the squad tick (0x506F80) is rebuilt with its helpers 0x506E20 and 0x506F00 and the list and table helpers 0x50B560 to 0x50BA50 (2026-12-10; the owner-side calls stay original); the other ticks still original), the scheduler's constructor, Init and tick, the
 task forces (the 13 CAITaskForce classes), the player and sector AIs (CAIPlayerAI, CAINormalPlayerAI, CAIDarkTribePlayerAI,
 CAISectorAI and its subclasses) and the other AI classes. Entities (branch `entities`): CSettler's destructors and the settler pool's free are rebuilt (`game/CSettler.cpp`); its creation constructor and Save stay original; CBuilding's constructors, destructor and the object pool's alloc and free are rebuilt (`game/CBuilding.cpp`, `game/CObjectLists.cpp`; its save, its slots 0 and 3 to 5 and the creator stay original; the role at +0x58 is an IBuildingRole, see CBuilding.hpp), the about 40 role classes,
   CPile is rebuilt (`game/CPile.cpp`: the creation and load constructors, the destructor body, the scalar deleting destructor, the pile pool's free; its save, getter and sub-object at +0x5C stay original; the role at +0x58 is an IPileRole whose slot 19 frees it, the same owned-pointer shape as CBuilding and CSettler; the shared addresses are in `game/EntityConstants.hpp`); CVehicle and their info classes are still original.
4. **Network**: CSimpleNet, CGameHost, CClient, about 20 KB; needs multiplayer tests.
5. **In-game GUI dialog procedures**: about 130 KB, 7.5 KB done.

Estimate: 6696 of the 7443 functions (7443 - 747 by entry) and 923,443 of the 1,123,435 bytes are still original, by
the same measurement as the coverage table.
