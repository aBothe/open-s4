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

## Layout
| file | content |
|---|---|
| `src/winmain.c` | WinMain (0x582800), including its C++ catch handlers emulated with SEH |
| `src/startup.c` | helpers called during startup: version and data directory, command line, system check, event engine, language, window class, config tables |
| `src/gamestate.c` | CGameStateHandler::Init (0x4EADF0), Shutdown, Cleanup, main loop tick (0x4EAB90) |
| `src/addons.c` | add-on detection (CMissionCD, CAddOn, CMissionCD2 = "Die Neue Welt", CMissionCD3), map add-on check, random races |
| `src/mainmenu.c` | GUI engine creation (0x4D6050) and the main screen builder (0x53F1D0) that decides which menu buttons are shown |
| `src/menustate.c` | main menu state (factory, constructor, destructor, Run, menu command handler), loading the start screens GUI set, the main screen dialog procedure, game setup dialog init, lobby session list |
| `src/s4.h` | addresses of game globals, imports, and the original functions that are still called |
| `src/msvc6.h` | MSVC6 ABI helpers: calling conventions, `std::string`, EH structures |
| `src/dllmain.c` | hook table: the original address, its expected first bytes, and the replacement |
| `launcher/launcher.c` | S4Rebuild.exe |

To rebuild another function:
1. Write it in C, noting the original address in a comment.
2. Add a line to `kHooks` in `dllmain.c`.
3. Compare the game's trace log with and without `S4REBUILD=0`.
