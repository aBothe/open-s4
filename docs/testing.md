# Testing: switches, maps and saves

The build and the test procedure are in `.claude\skills\s4-rebuild\SKILL.md`; the scripts are in `tools\test\`.

## Environment switches
These are for testing. None is part of the original game.

| Variable | What it does |
|---|---|
| `S4REBUILD=0` | Installs no hooks; the original code runs. |
| `S4REBUILD_SKIP=name,name` | Leaves out the hooks with these full `kHooks` names; the original code runs for them. Short names skip nothing. Rebuilt code calls hooked functions directly, so only calls that come from exe code or through a wrapper reach the original. |
| `S4REBUILD_GFXWIPE=0` | Keeps the original code of GfxEngine.dll. By default it is overwritten with `int3` after the hooks are installed (not with `S4REBUILD_SKIP`), so original code that still runs stops the game (`main/src/engine/gfxengine/README.md`). |
| `S4REBUILD_GUIWIPE=0` | Keeps the original code of GuiEngine2.dll. By default it is overwritten with `int3` after the hooks are installed (not when `S4REBUILD_SKIP` leaves out a GuiEngine hook). The rebuilt code keeps the GUI state in its own variables, so a mix of rebuilt and original GuiEngine functions (`S4REBUILD_SKIP`) no longer shares state: compare against a whole `S4REBUILD=0` run. The game's `GuiEngine2.dll` imports are pointed at the rebuilt functions in memory (log: `34 of 34 redirected`); the wipe then fills those export entries too. Windows still loads the DLL, because the exe's import table names it. |
| `S4REBUILD_TRAP=0` | Leaves out the trampolines that log assumed-unused hooks (see below). |
| `S4REBUILD_TRACESEED=N` | Logs the random seed, the random counter and checksums of two map layers, of the statistics object and of the player colours every N game ticks. |
| `S4REBUILD_TICKMS=N` | Milliseconds per game tick (the original uses 71 ms at normal speed). |
| `S4REBUILD_LOAD=<name>` | Loads the save `Save\<name>.exe` at startup, without the menus (`loadsave.ps1 -Save <name>`). The save is read in place, so it is not copied, changed or removed. |
| `S4REBUILD_COUNT=1` | Counts the calls of every hook; the log gets a `hits <n> <name>` line for each hook that was called. |
| `S4REBUILD_WATCH=1` | A debug watch on soldiers (`CGameRun.cpp`, `CWarriorBehavior.cpp`). |
| `S4REBUILD_QUIET=1` | Changes how message boxes are shown in test runs (`util\MessageBox.cpp`; the text is always logged). |
| `S4REBUILD_LUACHECK=1` | A check of the Lua libraries after they are registered (`CGameScriptManager.cpp`). |
| `S4REBUILD_FORCE_ADDONS=name,name` | Reports the named add-ons as installed (`CExtraCD.cpp`). |
| `S4REBUILD_ATTACK_GATE_DIV=N`, `S4REBUILD_ATTACK_GATE_OFF=1` | Shorten or skip the time gates of the Dark Tribe attack agent. |
| `S4REBUILD_ENCTEST=1`, `S4REBUILD_DECTEST=1`, `S4REBUILD_MAPTEST=1`, `S4REBUILD_SELFTEST=name` | Self tests of the test build (`build.cmd test`, `main\test`). `MAPTEST` (the codec of `MapAccess.dll`) is run twice, with and without the `MapAccess::MapAccess...` hooks; the `mapaccess codec:` log lines must be identical. |

**Determinism check.** The game is deterministic without input, so two runs of a mission, one with a group of hooks skipped and one without, must give the same `S4REBUILD_TRACESEED` lines. This is how `CLogic.cpp` and `CStateGame_Input.cpp` were checked, with the first mission of each race of "The Three Races" (Romans 1, Vikings 1, Mayans 1).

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

## Assumed-unused hooks
The entries of `kHooks` with `assumedUnused` set (`true` as last field, 1620 of them, counted 2026-12-28) are original functions that the static analysis of the callers found unused: no call, vtable or data reference from code that is still original (call sites inside hooked functions do not count; the boundaries of those functions are estimated from the padding). Each has a trampoline that logs `ASSUMED UNUSED HOOK CALLED` at its first call and counts the calls. The counts are logged at detach as `assumed unused hook called N times` and in the summary `assumed unused hooks: N in the table, M called in this run`. The rebuilt function still runs, and nothing is shown on screen.

Each run is a statistic of its own path: a function not called in one run is not proven unused, and a called one is a hook that the analysis missed (its callers must be found, or the hook kept). The test runs called the three `CAStar64` constructors, `CObjectList::Register` and nine more (input processor commands, `CAStar64::ResetOpen`, `AIMapCell::EnemyInArea`, `GfxGetSettlerImage2`, `MsvcListHead::Init`), so those are no longer flagged.

## Debug dumps (emulator)

The emulator tests are in `tools\test\emu\`. They share their cases among 2 processes at idle priority; `-j N`
changes the number and `-j 1` runs in one process.

`python -I tools\test\emu\dump_diff.py` runs every rebuilt debug dump (vtable slot 1) on a fake object, once as the original
and once rebuilt, and compares what reaches the stream operators. It needs `pefile` and `unicorn`; no game is started. The game
tests do not reach these functions. A new dump needs an entry in `FIXTURES` that builds what it dereferences.

## Emulator tests of the building roles and draw methods

`python -I tools\test\emu\panel_diff.py` does the same for slot 22 of the building roles: it compares the virtual calls, the sent
event and the selection panel's records.

`python -I tools\test\emu\step_diff.py` does the same for slot 3, the building roles' logic step: the virtual calls, the event
registrations and the object memory must match. Roles whose step is not rebuilt are listed as "not hooked".

`python -I tools\test\emu\draw_diff.py` runs the StepAndDraw methods (virtual slot 5) on fake objects, original against rebuilt,
and compares the callee calls, the objects and the draw record afterwards. Run it after changing one of them; the seed traces
do not see the drawing.

`tools/test/screens.ps1 [-Name n]` reaches screens no other route does: the credits, a mission won by the chat cheats,
the end statistic and a player's details. Compare its screenshots with a run of the build before the change.

## Without the exe as a program (`S4REBUILD_NOEXE=1`)

Only the exe's entry point is redirected, and its code and data sections are closed (`PAGE_NOACCESS`) when our entry
runs: any remaining use of them crashes with a log line `the exe image was used`. Set it before a test script; the
routes, saves and seed traces must be the same as without it (checked 2026-12-30).
