# State of the rewrite

As of 2026-12-06. What of S4_Main.exe (V2.50.1516) runs as rebuilt C++, and what could come next. The
details of each part (addresses, quirks of the original) are in `README.md`.

## Coverage

| | |
|---|---|
| code in S4_Main.exe | 7443 functions, about 1.12 MB (Ghidra) |
| rebuilt | about 99 KB of original code, **about 9 %** |
| hooks | 491: 272 functions + 219 static initializers of the config variables |

Measured with `tools/ghidra.ps1 Funcs.java <out> 0x401000 0x5A0000` (function sizes), summed over the
addresses in `kHooks` (`src/dllmain.cpp`). Inlined code that the rebuild replaces together with its caller
is not counted, so the real share is a little higher. Ghidra has no functions for some members of the load
states and for the dialog procedures at 0x53xxxx; their sizes were taken from the listing (up to the next
function, jump tables included).

Original bytes replaced, per file:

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

## What is still original (candidates for the next steps)

1. **The Mission CD and Mission CD 2/3 menus**: rebuilt (2026-12-10, checked in game against the original): the hub
   CStateMDCampaigns (factory 0x4D9DB0, its dialog 0x5462B0 and InitButtons 0x5461F0), the briefing CStateMDBriefing, and
   the four campaign screens CStateMDCampaignRoman (0x4D99E0, dialog 1), CStateMDCampaignMayan (0x4D9610, dialog 2),
   CStateMDCampaignViking (0x4DA750, dialog 3) and CStateMDCampaignsEcoConflict (0x4DA2F0, dialog 4), each with its
   factory, ctor, dtors, Run, HandleEvent, Open, InitButtons and dialog procedure. Checked in game: the first and second
   missions of each campaign reached through the win cheats (campaign 5, 6, 7, 8 and 9 briefings), the mission gating by
   progress, Esc through each level, and the screens and briefings identical to the original. Still original:
   CStateMDRandomMapParameters (steps 1-3a rebuilt 2026-12-10, the map preview 0x4DBC90 and 0x4DBD20 included: factory 0x4DAB20, constructor 0x4DAB80 with the state block
   0x7B8860, deleting dtor 0x4DAEF0 and body 0x4DAF10, Run 0x4DBC00, Open 0x4DBC70, checked in game against the original;
   still original: HandleEvent 0x4DAF60 (3 KB, step 3b, not rebuilt yet), the dialog procedure
   0x548070 (4.8 KB) and the helpers 0x5472F0 and neighbours, which read the state block), CStateMD2Briefing/Campaigns (0x4D67B0, 0x4D7910) and
   CStateXMD3Briefing/Campaigns (0x4DE9B0, 0x4DF980). The back buttons of the campaign screens (controls 0x77B, 0x76D,
   0x79D, 0x794) are rebuilt but their clicks were not tested (Esc was); the Mission CD's own ShowStartScreen /
   ShowMainScreen, the GUI, sound and graphics engines and the error dialog 0x53EF70 stay original.
2. **What the loader calls**: the settings from a save header (0x4E69F0), the network object (CNetGame,
   0x57C6B0 / 0x57C730 are rebuilt; the helpers it calls are not) and the in-game save dialog (0x55E480 ...),
   which uses the same save list. Seed traces can check these.
3. **The script library**: the library walkers the script init calls (0x4875F0, 0x487750) and the Lua command
   library at 0x47F900-0x487440 (see `game/script`).
4. **Larger blocks** (unchanged): animals (about 17 KB, `game/animals` has the first parts), network (CSimpleNet,
   CGameHost, CClient; needs multiplayer tests), the in-game GUI dialog procedures (about 130 KB, 7.5 KB done),
   and the core simulation: settlers and their roles, buildings, path finding (CWalking*, CAStar64*) and the AI
   (CAI*, about 60 classes).

The coverage numbers in the table above are from 2026-12-06 and have not been measured again; more hooks were
added since then (the items above), so the real share is higher.

Larger blocks for later: script (the script registry CScriptManager and most of the script code are rebuilt; still
original: the library walkers the init calls (0x4875F0, 0x487750), plus the Lua command
library at 0x47F900-0x487440), animals (about 17 KB), network (CSimpleNet,
CGameHost, CClient, about 20 KB; needs multiplayer tests), the in-game GUI dialog procedures (about 130 KB,
7.5 KB done), and the core simulation: settlers and their roles, buildings, path finding (CWalking*,
CAStar64*) and the AI (CAI*, about 60 classes).
