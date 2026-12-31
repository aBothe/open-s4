---
name: s4-editor
description: Rebuild the map editor of The Settlers IV Gold (Editor\S4Editor.exe) as C++ in Exe\decomp\rebuild\editor (S4EditorStandalone). Use before analysing, porting, building, testing or committing anything of the editor, and before giving an agent an editor task. For the game itself use s4-rebuild.
---

# The map editor rebuild

`editor\README.md` describes the layout. Paths here are relative to the repository. The goal is the same as for the game:
an editor of its own that runs no code of `S4Editor.exe`, in readable C++ classes. Coding rules: the `s4-coding` skill
(its layout, naming and class rules apply to `editor\src`; namespace `editor` for editor-only code).

## State now
`build\editor\S4EditorStandalone.exe` is the only build (`editor\standalone` and `editor\src`); it runs no code of
`S4Editor.exe`. The hybrid that hooked the rebuilt functions into the running original was removed on 2026-12-31 (git
history has it). Names from that time remain in the sources: `editor::OriginalGlobal<T>(address)` is a global that was
moved into the sources, known by its old address.

## Porting
1. `python -I editor\tools\dump.py "..\..\..\Editor\S4Editor.exe" "..\..\S4_Main.exe" build\editor\listing` writes
   `functions.txt` and one annotated `<address>.asm` per function. Decompiled C (a hint only) is in
   `build\editor\decompiled\<address>.c` (`editor\tools\DecompileAll.java`, Ghidra headless on its own project in
   `build\editor\ghidra`). The listing decides.
2. A function with "same instructions in S4_Main.exe" is already ported: find the address in `main\src\GameStart.cpp`
   (`kHooks`), reuse that source instead of writing it again: from `common\` it is already in the editor's
   library; a source still in `main\src` moves to `common\` first (rules in `common\README.md`). Equal instructions do not mean
   equal globals or callees: check both.
3. Own code goes to `editor\src\<area>\<Type>.hpp/.cpp` (one type per header). The build compiles only what changed
   (`tools\incremental.ps1`, shared with the game).
4. Check against the original by running `S4Editor.exe` itself.

## Build and test
```powershell
cmd /c "editor\build.cmd > build\editor-build.log 2>&1"; Select-String build\editor-build.log -Pattern 'error[: ]|undefined|^Built '
$env:S4REBUILD_EDITOR = (Resolve-Path ..\..\..\Editor\S4Editor.exe).Path     # only says where the game's folder is
Start-Process build\editor\S4EditorStandalone.exe
```
It starts a second process of the same name, which owns the window; the log is `build\editor\S4EditorStandalone.log`.
Beep twice before starting it, do not start it while the user plays or edits, and stop only the process you started.
Save test maps to a scratch folder, never over a map of the game. A change is checked by doing what reaches it (load,
edit, save) and comparing with the original or with a build of the last commit, using
`python -I editor\tools\compare_maps.py <first>.edm <second>.edm`: the saved files differ byte by byte even between two
runs of the original, their data chunks must not. Also leave it idle for half a minute, and move the mouse over the map:
the water keeps moving.

Clicks in the map view from a script:
- The button-down handler places at `GetCursorPos`, not at the message's coordinates (move and button-up use the
  message's). Put the real cursor on the point (`SetCursorPos`), post move, down and up with the same coordinates, and
  check that the cursor is still there after the click. Part 1 of the status bar shows the map cell under the move
  (`SB_GETTEXT` needs a buffer in the editor's memory). Do not hold the button: the timer keeps painting.
- Painting is random: the sequence is seeded from `GetTickCount` (seed 0x48ED50, draw count 0x48ED54; the log names the
  addresses they were moved to). Write both before each click. Even then the original has given two different results for
  the same clicks (cause unknown), so run each side at least twice and require that every result of the rebuild also
  comes from the original.

## Agents
Use Haiku agents for porting (Sonnet if a task is too big). Give each an address range that no other agent has, and tell
it to read `agent-checklist.md` next to this file. Agents do not build, start the editor or run git. Review each diff
against the listing before building: a test reaches only a part.

## Commit
Editor work is committed on `main`, like the game's (the former `editor` branch is merged). Files by name, e.g.
`git add editor .claude/skills/s4-editor`.
