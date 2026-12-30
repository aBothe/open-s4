---
name: s4-test
description: Run, drive and judge tests of S4Rebuild (The Settlers IV rebuild). Use before starting the game for any check, when choosing which routes and maps a change needs, clicking through menus or a mission in a script, comparing seed traces or screenshots, loading test saves, or deciding whether a run passed.
---

# Testing S4Rebuild

Paths are relative to the repository; those starting with `Exe\`, `Config\`, `Map\` or `Save\` are relative to the game
folder. The environment switches, the test maps, the chat cheats and the emulator tests are described in
`docs\testing.md`; the scripts are in `tools\test\`. Build first (`s4-rebuild`, "Build and check").

## Before a run
- Never start the game while someone is playing (`Get-Process S4_Main,S4Rebuild`).
- The scripts take over mouse and keyboard. Warn the user before a run; keys typed meanwhile end up in the game, and
  script input can end up in their windows if the focus changes.
- While the user works on the PC, set `S4TEST_POSTINPUT=1`: clicks and keys are posted to the game window, mouse,
  keyboard and focus stay theirs. Ctrl+S does not work that way (save through the Extras menu), and scripts take no
  screenshots; a posted `PrintScreen` (key `2C`) writes one to `Grab\`.
- The scripts back up and restore `Config\*.cfg`. `run.ps1` takes its backup when it starts, so a test that edits a
  config file before that must keep its own copy and restore it in `finally`.
- Never remove or rename `Exe\ddraw.dll`, never modify game files.
- `savetest.ps1` overwrites `Save\QuickSave.exe` and removes the file it wrote. Never delete other saves.
- `ShowVideos = 0` in `Config\Video.cfg`, otherwise the scripts time out on the intro. Leave it at 0 afterwards.
- After a temporary edit (trace, bisect revert), delete the object file or touch the source: `build.cmd` recompiles by
  timestamp and would keep the experiment in the build. Temporary `S4R_Log` traces are removed before a commit.

## What to run
1. **One short start first** (`loadsave.ps1` or one `seedrun.ps1`), then look for `CRASH` in `Exe\S4Rebuild.log`.
   Run the suite only if that start is clean, and stop it at the first crash.
2. **The usual set** is `routes.ps1 -Tag name`: save, load, seed runs on Romans 1 and the dark test map, a random map and
   the mouse test, with the wipe of the engine DLLs on. Then look at `build\test\nameload-game.png` and `selection-*.png`.
3. A random map belongs in every suite run: it has shown a black map on builds that passed everything else.

A change that leaves the compiled code identical needs no run.

| Changed | Also or instead run |
|---|---|
| Slaves (`CSlaveRole`) | only `seedrun.ps1 -Map "User\1-dark-test.map"` |
| Buildings, building roles, piles | `seedrun.ps1 -Map "User\2-building-test.map"` |
| Scripts or Lua | `run.ps1 -Map "Tutorial\Tutorial12.map"` with `S4REBUILD_LUACHECK=1`: `errors caught 4 of 4`, `ok 1782 bad 0`, `functions ok 170 bad 0`. The other maps barely run a script |
| Video playback | set `ShowVideos = 1` for the run, restore it; the game may need a forced close while a video plays |
| Hardware drawing of objects | `ObjectHardware = 1` and `LandscapeHardware = 1` in `Config\GameSettings.cfg` (with landscape at 0 the game resets the object flag); `Log\Trace*.txt` then says "Hardware object rendering enabled" |
| Screens no route reaches | `screens.ps1` |
| Rendering speed | full HD (`Screenmode = 2` in `GameSettings.cfg`), a large crowd (`User\6-big.map`); time whole frames, per-call timers inflate the result, and an idle mission is paced by the game tick |

A change no route reaches is compared with the listing and named as unverified in the commit message. Test maps are
copied from `tools\test\maps` to `Map\User` first.

## Waiting
Keep runs short: the user is usually waiting.
- Seed runs play 5 s (the default of `seedrun.ps1`); screenshots of a mission after 3-5 s are enough. For more trace
  lines lower `-Every`, not raise `-PlaySec`.
- Startup: 10 s through the menu (the default of `run.ps1`), `-TimeoutSec 5` for a direct map or save load.
- Menus: `click.ps1 -WaitFor <log line>` where a line exists, else about 500 ms. Read the screenshot, not the wait, to see
  which state was reached.

## Saves
- `savetest.ps1 -Name n` writes `build\test\n.exe`; `loadtest.ps1 -Save n` loads that file. Copy a save from
  `tools\test\savegames` to `build\test` to use it with `loadtest.ps1`.
- `loadsave.ps1 -Save n` and `env-load.ps1 -Save n` load `Save\n.exe` directly, without menus.
- `-FreeMaps` selects the Free Maps list, otherwise the campaign list; a save is only in one of them. `-Row` depends on
  what the list holds, so check that the log line `loading save '<name>'` names the intended save.

## Driving the game
- Command line and menu starts differ: a map on the command line skips the menu states. Check menu code with
  `menu.ps1` or `seedrun.ps1 -Menu`.
- End Statistics screen: leave it with the orange round button (about 612,545 at 800x600), or the game does not close
  and is killed after 20 s. `docs\testing.md` has the cheats that lead there. Winning Romans 1, 2 and 3 in a row (mission
  buttons 297,164 / 297,203 / 297,243, briefing OK 700,548) reaches the victory picture. `input.ps1` takes hex virtual
  key codes (Enter `0D`, Shift `10`, `1` is `31`, letters `41`-`5A`).
- Camera window following a soldier (Romans 1, 1280x1024): crosshair button (167,795), left-click a soldier (helmet and
  shield, not a carrier), left-click the same soldier again to select, then right-click the destination:
  `input.ps1 -Seq "lclick:167,795;sleep:500;lclick:460,612;sleep:700;lclick:460,612"`, then `-Seq "rclick:900,650"`,
  screenshots about 1.5 s apart.
- Another installation: `S4REBUILD_GAMEDIR`, `S4REBUILD_EXE`. An edition with a CD check needs its CD; do not bypass it.

## Judging a run
- **Exit codes are not enough.** `loadtest.ps1` can exit 0 after the game showed a fatal error. Search the copied log
  for `CRASH exception|error dialog`, require `loading save`, and look at the screenshot.
- `CRASH exception 0xE06D7363` at tick 0 of the dark test is its missing script (a caught exception). Elsewhere the same
  code can be a real failure.
- **Logs pass with broken drawing.** Seed traces and crash checks have passed with broken coast tiles, vanished trees and
  wrong names in a menu. Look at the screenshots every round and compare them with a run of the last good build. Read the
  content (names, icons, map area not black), not only whether two shots are equal.
- At the start of a mission the view is revealed, so a black or changed map is a failure.
- After a change to object drawing or frame teardown, take about 10 shots 100 ms apart: flicker hides in single shots.
- Do not judge graphics from one pair of shots. Romans 1 has shown random black water at the top of the start view, in
  the original game too.
- A large drawing change goes block by block: build, screenshot, commit each block that passes.
- A broken save often shows only when it is loaded ("It was not possible to start the game").
- A heap crash can be intermittent: repeat the same mission several times before calling it fixed or unrelated.
- Keep `Exe\S4Rebuild.log` of a crash before the next script overwrites it.

## Comparing with the original
There is no original mode: `S4Rebuild.exe` calls the rebuilt functions directly. Start `S4_Main.exe` yourself, or use a
build of an earlier commit. Make sure the two runs really are different programs, and that no picture is left over from
the earlier run (the lobby rewrites `Logo\Current\HerFig_*.png`). The original can also lag behind: in Romans 1 its idle
settler count takes about a minute to reach the value the rebuild shows within seconds.

**Engine DLL hooks** can still be left out (`-Skip`, `S4REBUILD_SKIP`, full hook name; check the `left out` line, a short
name skips nothing and the run compares the rebuild with itself).
- After porting part of a DLL, compare seed traces with **all** hooks of that DLL off, not only the new ones, over a few
  thousand ticks and on several maps with computer players. An older wrong port has shown only this way.
- On a difference, bisect by halves, and start again from the whole set after each fix: one fault can hide another.
- For a large drawing function, a temporary shadow run (original and port on the same memory, then compare what was
  written) finds what reading misses. Count what was written so that a match is not empty, and warn the user if it paints
  the screen.
