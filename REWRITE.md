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
| `gfxmanager.cpp` | 48 | 15.4 K | CGfxManager: graphics files, index lists, images of settlers, buildings, objects |
| `gameinput.cpp` | 1 | 11.9 K | CStateGame::HandleEvent: all input of a running game |
| `gamesettings.cpp` | 10 | 10.6 K | CGameSettings (CGameType.cpp): map loading, briefing texts, players |
| `singleplayer.cpp` | 36 | 8.4 K | single player menus, campaign 3x3, briefing, end statistics |
| `loadgame.cpp` | 24 | 7.6 K | "Load Game": CStateLoadType, CStateLoadGame, their dialogs, the save list, the loader |
| `sound.cpp` | 25 | 5.7 K | CSoundManager and the sound engine setup |
| `mainmenu.cpp` | 2 | 5.0 K | GUI engine creation, main screen builder |
| `config.cpp` | 12 (+219) | 4.9 K | configuration manager and variables |
| `render.cpp` | 13 | 4.6 K | render setup, resolutions, GfxEngine map callbacks |
| `menustate.cpp` | 14 | 4.1 K | main menu state, start screens |
| `startup.cpp` | 19 | 3.3 K | startup helpers |
| `file.cpp` | 23 | 3.1 K | BaseLib CFile / CFileEx |
| `ingame.cpp` | 5 | 3.0 K | CStateGame::Run, Extras dialog, quit, game end |
| `gamestate.cpp` | 4 | 2.7 K | game state handler init, main loop tick |
| `gamerun.cpp` | 9 | 2.3 K | CGameRun::Run, camera, eco sector timer, player colours, statistics step |
| `logic.cpp` | 7 | 1.8 K | CLogic::Update and helpers |
| `winmain.cpp` | 1 | 1.6 K | WinMain |
| `savegame.cpp` | 1 | 1.5 K | writing a save game |
| `addons.cpp` | 18 | 1.2 K | add-on detection |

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

1. **`file.cpp`, CFile / CFileEx** (23 hooks). Everything that loads a file now goes through rebuilt code;
   checked with seed traces (Romans 1) and identical game trace logs. Four new quirks (README 47-51).
2. **The rest of the game tick** (`gamerun.cpp`, 8 hooks): camera (x87 code compared instruction by
   instruction with the original), play time reminder, eco sector timer, player colours, CStatistic::Update
   and its three loops. Seed traces identical (Vikings 1, Mayans 1); the camera matched an original run in a
   screenshot. Following an object was not exercised.
3. **Writing a save game** (`savegame.cpp`, WriteSave 0x4E5D10). The two catch handlers were not triggered
   in a test.
4. **"Load Game"** (`loadgame.cpp`, 23 hooks): CStateLoadType and CStateLoadGame, their dialog procedures,
   the list rows, and the save list (0x4CB080, 0x4CB520, 0x4CB560, 0x4CB600 with its `catch (...)`). Lists
   and the loaded game compared with the original; seed traces of the loaded save identical with and
   without these hooks; Esc paths, an empty list and a quick save (which rebuilds the list) checked. Five
   new quirks (README 53-57). The `catch (...)` of 0x4CB600 was not triggered in a test.
5. **The loader** (`loadgame.cpp`, 0x4D5C50): the save's header into new game settings, the network object and
   the next state. Seed traces identical with and without it; a save that is gone gives the same error
   screen (`loadtest.ps1 -DeleteBeforeOk`, the `CBBFileException` catch). `catch (T&)` bodies can now read the
   caught object (`CatchTypeFrame::thrown`). Two new quirks (README 58, 59). A network game and the
   invalid-map catch were not exercised.

## Candidates for the next steps

In order of fit with what is done:

1. **What the loader calls**: the settings from a save header (0x4E69F0), the network object (CNetGame,
   0x57C6B0 / 0x57C730) and the in-game save dialog (0x55E480 ...), which uses the same save list.
2. **The original parts still called every tick**: the per-player statistics 0x4B9CE0 (with 0x4B72F0,
   0x4B74D0), the eco sector work 0x4A1190 (1.1 KB), the play time message 0x4F5F40. All can be checked
   with seed traces.
3. **Text and message output** (0x4F4E00-0x4F7000, about 6.7 KB): CTextManager, ShowText, ShowMessage,
   ShowChat, called about 25 times from rebuilt code (Trace 0x4F69B0 is already rebuilt).
4. **CScreenManager and the scrollers** (0x572000, about 2.9 KB), used by `gameinput.cpp` and `ingame.cpp`.
5. **The other menu states**: CStateTutorial, CStateMessageBox, CStateCredits, CStateVideo,
   CStateEcoStatistic, CStateVictoryScreen and the add-on campaign paths (CStateMD*, CStateAO*,
   CStateXMD3*, CStateMD2*, CStateMDRandomMapParameters). Same pattern as `singleplayer.cpp`; each needs a
   click route in the test scripts.

Larger blocks for later: script (CScriptManager, about 12 KB), animals (about 17 KB), network (CSimpleNet,
CGameHost, CClient, about 20 KB; needs multiplayer tests), the in-game GUI dialog procedures (about 130 KB,
7.5 KB done), and the core simulation: settlers and their roles, buildings, path finding (CWalking*,
CAStar64*) and the AI (CAI*, about 60 classes).
