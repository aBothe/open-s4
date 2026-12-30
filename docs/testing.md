# Testing: switches, maps and saves

The build is described in `.claude\skills\s4-rebuild\SKILL.md`, the test procedure in `.claude\skills\s4-test\SKILL.md`; the scripts are in `tools\test\`.

## Environment switches
These are for testing. None is part of the original game.

The game runs in `S4Rebuild.exe`; `S4_Main.exe` is only read as data, so there is no original mode. To compare with the
original, start `S4_Main.exe` yourself or use a build of an earlier commit. `S4REBUILD_EXE=<name>` names another exe of
the game in the same folder; `S4REBUILD_GAMEDIR` makes the scripts use another installation.

| Variable | What it does |
|---|---|
| `S4REBUILD_SKIP=name,name` | Leaves out the hooks of the engine DLLs with these names; the DLL's original code runs for them. The `kHooks` entries cannot be left out: the program calls the rebuilt functions directly. |
| `S4REBUILD_GFXWIPE=0` | Keeps the original code of GfxEngine.dll. By default it is overwritten with `int3` after the hooks are installed (not with `S4REBUILD_SKIP`), so original code that still runs stops the game (`main/src/engine/gfxengine/README.md`). |
| `S4REBUILD_TRACESEED=N` | Logs the random seed, the random counter and checksums of two map layers, of the statistics object and of the player colours every N game ticks. |
| `S4REBUILD_TICKMS=N` | Milliseconds per game tick (the original uses 71 ms at normal speed). |
| `S4REBUILD_LOAD=<name>` | Loads the save `Save\<name>.exe` at startup, without the menus (`loadsave.ps1 -Save <name>`). The save is read in place, so it is not copied, changed or removed. |
| `S4REBUILD_WIPE=1` or `learn` | The wipe test of the hooked engine DLLs (`independence.md`, "Wipe test"). |
| `S4REBUILD_NETLOG=1` | Network log (`DEVELOPMENT.md`, "Network log"). |
| `S4REBUILD_AUDIOTRACE=1` | Logs every effect that is played. |
| `S4MILES=1` | Keeps the original sound engine. |
| `S4REBUILD_MAPLOG=1` | Logs the results of all queries of every map opened (`game/MapReadingLog.cpp`). |
| `S4REBUILD_TRACEMAPGEN=1`, `S4REBUILD_MAPGENSEED=N` | Hashes of the map generator's blocks; a fixed seed for random maps (`CRandomMaps.cpp`). |
| `S4REBUILD_COUNT=1` | Counts the calls of the engine DLL hooks; the log gets a `hits <n> <name>` line for each hook that was called. |
| `S4REBUILD_WATCH=1` | A debug watch on soldiers (`CGameRun.cpp`, `CWarriorBehavior.cpp`). |
| `S4REBUILD_QUIET=1` | Changes how message boxes are shown in test runs (`util\MessageBox.cpp`; the text is always logged). |
| `S4REBUILD_LUACHECK=1` | A check of the Lua libraries after they are registered (`CGameScriptManager.cpp`). |
| `S4REBUILD_FORCE_ADDONS=name,name` | Reports the named add-ons as installed (`CExtraCD.cpp`). |
| `S4REBUILD_ATTACK_GATE_DIV=N`, `S4REBUILD_ATTACK_GATE_OFF=1` | Shorten or skip the time gates of the Dark Tribe attack agent. |
| `S4REBUILD_ENCTEST=1`, `S4REBUILD_DECTEST=1`, `S4REBUILD_MAPTEST=1`, `S4REBUILD_SELFTEST=name` | Self tests of the test build (`build.cmd test`, `main\test`). |

**Determinism check.** The game is deterministic without input, so two runs of a mission (two builds, or engine DLL hooks off and on) must give the same `S4REBUILD_TRACESEED` lines. The usual missions are the first mission of each race of "The Three Races" (Romans 1, Vikings 1, Mayans 1).

**A map file on the command line** starts that map at once, without the menus: `S4Rebuild.exe <map file>` (also what opening a `.map` file associated with `S4Rebuild.exe` does), in the scripts `run.ps1 -Map <map file>` and `seedrun.ps1 -Map <map file>`.
- The path is absolute (inside or outside the game folder) or relative to the game's `Map` folder (`Campaign\roman01.map`, `User\1-dark-test.map`). The `.map` extension is required, and the path used must be shorter than 260 characters.
- The map starts as a free map, not as a campaign mission: winning it does not advance a campaign, and a quick save is listed under "Free Maps". An editor map without the campaign or release flags starts too.
- A map that cannot be started is reported in a message box, and the game goes on to the main menu.

The menu states are not created on this route, so use the menu start (`menu.ps1`, `seedrun.ps1 -Menu`) for final checks.

Speed: with `S4REBUILD_TICKMS=10`, a test mission runs about 58 ticks per second instead of about 14; the first 63 trace lines of the hunt map are identical to the default run. With 2 ms the speed is about the same (119 lines in 20 s), so the limit is the work per tick, not the timer.

**Test maps** (copy to `Map\User` first):
- `tools\test\maps\0-hunt-test.map`: a hunter's hut and forest; animals appear after about 20 s, a hunt by about 75 s. Start with `run.ps1 -KeepRunning -Map "User\0-hunt-test.map"`.
- `tools\test\maps\3-trade-pile-test.map`: the trade test map.

**Test saves** are in `tools\test\savegames\`. A save written by a build before a save-format fix can fail to load and has to be saved again.

**Testing shortcut.** Any single-player mission, and so every campaign (e.g. the Dark Tribe missions), can be won in the game with the chat cheats `!incubation2` and then `!win`. Chat opens with Enter: type the text, then Enter. The game then shows "Sie haben gewonnen!" and the quit confirmation (thumb at 58,437), and then the end statistic (orange button at 612,545). This reaches the next mission and the victory screen without playing the mission. With the cheats on, `!holymoly` (added by the rebuild) gives the local player 100 mana.

## Emulator tests

The emulator tests are in `tools\test\emu\` (their state: `open-points.md`, 5.2). They share their cases among 2 processes at idle priority; `-j N`
changes the number and `-j 1` runs in one process.

`python -I tools\test\emu\dump_diff.py` runs every rebuilt debug dump (vtable slot 1) on a fake object, once as the original
and once rebuilt, and compares what reaches the stream operators. It needs `pefile` and `unicorn`; no game is started. The game
tests do not reach these functions. A new dump needs an entry in `FIXTURES` that builds what it dereferences.

`python -I tools\test\emu\panel_diff.py` does the same for slot 22 of the building roles: it compares the virtual calls, the sent
event and the selection panel's records.

`python -I tools\test\emu\step_diff.py` does the same for slot 3, the building roles' logic step: the virtual calls, the event
registrations and the object memory must match. Roles whose step is not rebuilt are listed as "not hooked".

`python -I tools\test\emu\draw_diff.py` runs the StepAndDraw methods (virtual slot 5) on fake objects, original against rebuilt,
and compares the callee calls, the objects and the draw record afterwards. Run it after changing one of them; the seed traces
do not see the drawing.

`tools/test/screens.ps1 [-Name n]` reaches screens no other route does: the credits, a mission won by the chat cheats,
the end statistic and a player's details. Compare its screenshots with a run of the build before the change.
