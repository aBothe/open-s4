# S4Rebuild: rebuilt startup code for S4_Main.exe

These are C rewrites of the startup and shutdown functions of *The Settlers IV* (S4_Main.exe V2.50.1516, timestamp 0x3F8BE5BB). Everything else stays original machine code.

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
| 1 | ReadSettings 0x4E8490 (`config.c`) | After reading `MISCDATA1.TipsURL`, the "is it empty?" check tests the **manual** URL (`0x7B8E10`) instead of the tips URL (`0x7B8E50`), so a missing TipsURL is never reported. | kept |
| 2 | ReadSettings 0x4E8490 (`config.c`) | The trace messages for `ManualURL` and `TipsURL` say "Check 'Web.cfg'!", but both are read from `MiscData1.cfg`. Some messages name the member variable (`m_strNormURLenglish`) instead of the key. | kept |
| 3 | CountCommandLineArgs 0x5833C0 (`startup.c`) | After a run of spaces the first character of the next argument is skipped, so a quote at the start of an argument is not seen and the count can be wrong. | kept |
| 4 | DbgHelp.dll in the game folder | Version 5.0 from Windows 2000 lacks `MiniDumpWriteDump`; current graphics drivers bound to it fail with "entry point not found". | **fixed** (see Compatibility fix) |
| 5 | CGameStateHandler::Init 0x4EADF0 (`gamestate.c`) | Leftover network test code: `-nettest` and `-videoplay` are read, and the results are never used. | kept (harmless) |
| 6 | 0x4EBF10 | Dead function (no callers): resets the config entries `Fullscreen`, `MusicEnabled` and `ShowVideos`. | not rebuilt |
| 7 | UpdateLobbyList 0x532E70 (`menustate.c`) | Builds an empty `std::string` through two temporaries and never uses it. | kept (harmless) |

Differences of the rebuild itself (not bugs of the original): where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak. `catch(...)` blocks are emulated with SEH, which catches the same exceptions.

## Layout
| file | content |
|---|---|
| `src/winmain.c` | WinMain (0x582800), including its C++ catch handlers emulated with SEH |
| `src/startup.c` | helpers called during startup: version and data directory, command line, system check, event engine, language, window class, config tables |
| `src/gamestate.c` | CGameStateHandler::Init (0x4EADF0), Shutdown, Cleanup, main loop tick (0x4EAB90) |
| `src/addons.c` | add-on detection (CMissionCD, CAddOn, CMissionCD2 = "Die Neue Welt", CMissionCD3), map add-on check, random races |
| `src/mainmenu.c` | GUI engine creation (0x4D6050) and the main screen builder (0x53F1D0) that decides which menu buttons are shown |
| `src/menustate.c` | main menu state (factory, constructor, destructor, Run, menu command handler), loading the start screens GUI set, the main screen dialog procedure, game setup dialog init, lobby session list |
| `src/config.c` | configuration: manager singleton (GetConfig), the `CConfigVar<int>` class, the static initializers of all 219 config variables, loading `Config\*.cfg` (incl. `Video.cfg` -> `[ADVGAMESETTINGS]`, `ShowVideos`), ReadSettings (command-line overrides, player name, AI names, web URLs), saving `GameSettings.cfg` |
| `src/configvars.inc` | generated table of the 219 config variables (section, key, default, address); `ShowVideos` is entry 178 |
| `src/s4.h` | addresses of game globals, imports, and the original functions that are still called |
| `src/msvc6.h` | MSVC6 ABI helpers: calling conventions, `std::string`, EH structures |
| `src/dllmain.c` | hook table: the original address, its expected first bytes, and the replacement |
| `launcher/launcher.c` | S4Rebuild.exe |
| `tools/` | analysis helpers (Python with `pefile`, `capstone`; Ghidra headless scripts), see `.claude/skills/s4-rebuild/SKILL.md` in the game folder |

To rebuild another function:
1. Write it in C, noting the original address in a comment.
2. Add a line to `kHooks` in `dllmain.c`.
3. Compare the game's trace log with and without `S4REBUILD=0`.
4. If the original has a bug or quirk, keep it, mark it with a comment and add it to "Bugs and quirks of the original".
