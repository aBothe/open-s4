# S4Rebuild: rebuilt code for S4_Main.exe

These are C++ rewrites of functions of *The Settlers IV* (S4_Main.exe V2.50.1516, timestamp 0x3F8BE5BB): startup and shutdown, the main menu, the configuration, and the single-player path from "Single Player" through a campaign mission and its statistics back to "Exit". Everything else stays original machine code. The C++ is compiled for the MSVC ABI, so the rebuilt classes use the original class names (from the RTTI) and the same layout and calling conventions as the game.

## Use
1. Run `build.cmd`. It needs `zig` on PATH, or the Python package `ziglang`.
2. Copy `build\S4Rebuild.exe` and `build\S4Rebuild.dll` next to `S4_Main.exe`.
3. Start `S4Rebuild.exe`. Command-line arguments are passed on to the game.

The launcher starts the game suspended and loads `S4Rebuild.dll` into it. The DLL then redirects the original functions to the rebuilt ones. `S4_Main.exe` itself is never modified, and starting it directly runs the original code.

Setting the environment variable `S4REBUILD=0` installs nothing, so the original code runs. This is useful for comparing `Log\TraceNNN.txt` between the two.

What the DLL does is logged to `S4Rebuild.log` next to it.

## Compatibility fix
The game ships `DbgHelp.dll` 5.0 from Windows 2000. Current AMD drivers import `MiniDumpWriteDump` from dbghelp, and when they get the old copy the game stops with an "entry point not found" dialog while the graphics engine starts. To avoid this, `S4Rebuild.dll` loads the system `dbghelp.dll` first. It does so even when `S4REBUILD=0` is set.

## Bugs and quirks of the original
Found while rebuilding. Unless noted, the rebuilt code **keeps** the behaviour so the game behaves exactly as before; the source marks each place with a comment. New findings are added here.

| # | where | finding | rebuild |
|---|---|---|---|
| 1 | ReadSettings 0x4E8490 (`config.cpp`) | After reading `MISCDATA1.TipsURL`, the "is it empty?" check tests the **manual** URL (`0x7B8E10`) instead of the tips URL (`0x7B8E50`), so a missing TipsURL is never reported. | kept |
| 2 | ReadSettings 0x4E8490 (`config.cpp`) | The trace messages for `ManualURL` and `TipsURL` say "Check 'Web.cfg'!", but both are read from `MiscData1.cfg`. Some messages name the member variable (`m_strNormURLenglish`) instead of the key. | kept |
| 3 | CountCommandLineArgs 0x5833C0 (`startup.cpp`) | After a run of spaces the first character of the next argument is skipped, so a quote at the start of an argument is not seen and the count can be wrong. | kept |
| 4 | DbgHelp.dll in the game folder | Version 5.0 from Windows 2000 lacks `MiniDumpWriteDump`; current graphics drivers bound to it fail with "entry point not found". | **fixed** (see Compatibility fix) |
| 5 | CGameStateHandler::Init 0x4EADF0 (`gamestate.cpp`) | Leftover network test code: `-nettest` and `-videoplay` are read, and the results are never used. | kept (harmless) |
| 6 | 0x4EBF10 | Dead function (no callers): resets the config entries `Fullscreen`, `MusicEnabled` and `ShowVideos`. | not rebuilt |
| 7 | UpdateLobbyList 0x532E70 (`menustate.cpp`) | Builds an empty `std::string` through two temporaries and never uses it. | kept (harmless) |
| 8 | CStateBriefing, OK handler 0x4C1640 (`singleplayer.cpp`) | A campaign map that is not a campaign or release map is reported with a hard-coded English text, "Error reading Campaign Map File!", instead of one of the text table. | kept |
| 9 | CStateBriefing, OK handler 0x4C1640 (`singleplayer.cpp`) | When the campaign map is found but fails to load, the trace says "Campaign map '%s' not found!". | kept |
| 10 | dialog procedures 0x533DE0 (dialog 8) and 0x534570 (dialog 0xA) (`singleplayer.cpp`) | The hover sound is chosen by bit 16 of the third argument (`param`); dialogs 0, 7 and 0xD test the second (`ctrl`), as GuiEngine2 sets it. | kept |
| 11 | CStateEndStatistic::HandleEvent 0x4C40A0 (`singleplayer.cpp`) | Esc as event 0x0B sends command 0x5D, which no case of this state handles, so it does nothing (Esc as event 0x0D closes the screen). | kept |
| 12 | GetCampaignProgress 0x4E9470 (`singleplayer.cpp`) | Campaign 0 reads before the decrypted data, and 25 or higher reads past it. | kept |
| 13 | CStateBriefing constructor 0x4C1310 (`singleplayer.cpp`) | Tests campaign 4 separately before "campaign != 0", which already includes it (dead code). | kept |

Differences of the rebuild itself (not bugs of the original): where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak. `catch(...)` blocks are emulated with SEH, which catches the same exceptions.

## Layout
| file | content |
|---|---|
| `src/winmain.cpp` | WinMain (0x582800), including its C++ catch handlers emulated with SEH |
| `src/startup.cpp` | helpers called during startup: version and data directory, command line, system check, event engine, language, window class, config tables |
| `src/gamestate.cpp` | CGameStateHandler::Init (0x4EADF0), Shutdown, Cleanup, main loop tick (0x4EAB90) |
| `src/addons.cpp` | add-on detection (CMissionCD, CAddOn, CMissionCD2 = "Die Neue Welt", CMissionCD3), map add-on check, random races |
| `src/mainmenu.cpp` | GUI engine creation (0x4D6050) and the main screen builder (0x53F1D0) that decides which menu buttons are shown |
| `src/menustate.cpp` | main menu state (factory, constructor, destructor, Run, menu command handler), loading the start screens GUI set, the main screen dialog procedure, game setup dialog init, lobby session list |
| `src/singleplayer.cpp` | single player: CStateLocalType ("Single Player", dialog 7), CStateCampaign3X3 ("The Three Races Campaign", dialog 8), CStateBriefing (mission briefing, dialog 0xA; OK loads the map and starts the game), CStateEndStatistic (statistics, dialog 0xD), their dialog procedures, the campaign progress in `MiscData2.cfg` |
| `src/ingame.cpp` | leaving a game: the in-game "Extras" dialog (0x56F1D0), the quit confirmation (0x564390), and CStateGame's game end (0x4C5B90) that queues the statistics and the menu to return to. The rest of CStateGame (Run 0x4C54A0, HandleEvent 0x4C75F0) is original |
| `src/runtime.cpp` | what the MSVC C++ ABI needs without a C++ runtime: `new`/`delete` (the game's), `_purecall`, `__chkstk` |
| `src/config.cpp` | configuration: manager singleton (GetConfig), the `CConfigVar<int>` class, the static initializers of all 219 config variables, loading `Config\*.cfg` (incl. `Video.cfg` -> `[ADVGAMESETTINGS]`, `ShowVideos`), ReadSettings (command-line overrides, player name, AI names, web URLs), saving `GameSettings.cfg` |
| `src/configvars.inc` | generated table of the 219 config variables (section, key, default, address); `ShowVideos` is entry 178 |
| `src/s4.h` | addresses of game globals, imports, and the original functions that are still called |
| `src/msvc6.h` | MSVC6 ABI helpers: calling conventions, `std::string`, EH structures |
| `src/dllmain.cpp` | hook table: the original address, its expected first bytes, and the replacement |
| `launcher/launcher.cpp` | S4Rebuild.exe |
| `tools/` | analysis helpers, incl. `checkrets.py` (compares the stack cleanup of every hook in the built DLL with the original), (Python with `pefile`, `capstone`; Ghidra headless scripts), see `.claude/skills/s4-rebuild/SKILL.md` in the game folder |

To rebuild another function:
1. Write it in C++, noting the original address in a comment.
2. Add a line to `kHooks` in `dllmain.cpp`.
3. Run `tools/checkrets.py S4_Main.exe build/S4Rebuild.dll`, then compare the game's trace log with and without `S4REBUILD=0`.
4. If the original has a bug or quirk, keep it, mark it with a comment and add it to "Bugs and quirks of the original".
