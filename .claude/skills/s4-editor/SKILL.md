---
name: s4-editor
description: Rebuild the map editor of The Settlers IV Gold (Editor\S4Editor.exe) as C++ in Exe\decomp\rebuild\editor (S4EditorRebuild). Use before analysing, porting, hooking, building, testing or committing anything of the editor, and before giving an agent an editor task. For the game itself use s4-rebuild.
---

# S4EditorRebuild

`editor\README.md` describes the layout. Paths here are relative to the repository. The goal is the same as for the game:
an editor of its own that runs no code of `S4Editor.exe`, in readable C++ classes. Coding rules: the `s4-coding` skill
(its layout, naming and class rules apply to `editor\src`; namespace `editor` for editor-only code).

## State now: the hybrid
`build\editor\S4EditorRebuild.exe` starts the original editor and loads `S4EditorRebuild.dll`, which jumps from each
rebuilt function's entry to the replacement. So original and rebuilt code run side by side:
- **Globals** of the editor (0x44F000 to 0x4AB18C) stay where they are while any original code uses them. Declare them in
  one header per area through `editor::OriginalGlobal<T>(address)` (`editor\src\Original.hpp`).
- **Calls into unported code** go through `editor::Original<Function>(address)`. Call a ported function directly.
- **Heap**: the DLL allocates on the editor's `MSVCRT.dll` heap (`EditorHeap.cpp`), so `malloc`/`free`/`new` may cross.
  `FILE *` of `fopen` does **not** cross: the functions that share a stream are ported and hooked together.
- **Exceptions** and `std::string` of MSVCP60 cross only with the `msvc6` types of `main\src`; if in doubt, do not hook.
- A hook needs the whole function, its convention (`ecx` = this; `ret N` = N/4 stack arguments) and the value it leaves in
  `eax`, also for "void" functions whose caller reads it.

## Porting
1. `python -I editor\tools\dump.py "..\..\..\Editor\S4Editor.exe" "..\..\S4_Main.exe" build\editor\listing` writes
   `functions.txt` and one annotated `<address>.asm` per function. Decompiled C (a hint only) is in
   `build\editor\decompiled\<address>.c` (`editor\tools\DecompileAll.java`, Ghidra headless on its own project in
   `build\editor\ghidra`). The listing decides.
2. A function with "same instructions in S4_Main.exe" is already ported: find the address in `main\src\GameStart.cpp`
   (`kHooks`), reuse that source through `editor\shared.txt` instead of writing it again. Equal instructions do not mean
   equal globals or callees: check both.
3. Own code goes to `editor\src\<area>\<Type>.hpp/.cpp` (one type per header). Source file names must be unique across
   `editor\src` and `shared.txt` (the objects lie in one folder).
4. Hooks go to `editor\hooks\<area>.txt`: `address | replacement | name`, after `!include "<header>"` lines for the
   declarations. The replacement is a free function with the original's convention. The expected bytes are read from the
   exe by `gen_hooks.py`; never type them.

## Build and test
```powershell
cmd /c "editor\build.cmd > build\editor-build.log 2>&1"; Select-String build\editor-build.log -Pattern 'error[: ]|undefined|^Built '
$env:S4REBUILD_EDITOR = (Resolve-Path ..\..\..\Editor\S4Editor.exe).Path
Start-Process build\editor\S4EditorRebuild.exe        # not -Wait: it waits for the editor too
```
Check `build\editor\S4EditorRebuild.log` for "N of N hooks installed". `S4REBUILD_EDITOR_HOOKS=0` runs the original for
comparison. Beep twice before starting it, do not start it while the user plays or edits, and stop only the process you
started. Save test maps to a scratch folder, never over a map of the game. A port is proven by doing what reaches it
(load, edit, save) with hooks on and off and comparing: a saved map must be byte-identical.

## Agents
Use Haiku agents for porting (Sonnet if a task is too big). Give each an address range that no other agent has, and tell
it to read `agent-checklist.md` next to this file. Agents do not build, start the editor or run git. Review each diff
against the listing before building: a test reaches only a part.

## Commit
Editor work is committed on branch **`editor`**, not on `main`; with the checkout on `editor`, commit and push as usual
(`git push origin editor`). Shared sources of `main\src` belong to `main`: take them over with `git merge main`.
If another session works in the checkout on `main`, do not switch; commit through a temporary index instead:
```bash
export GIT_INDEX_FILE="$(git rev-parse --git-dir)/editor-index"
git read-tree editor && git add editor .claude/skills/s4-editor
commit=$(git commit-tree "$(git write-tree)" -p editor -F <message file>)
git update-ref refs/heads/editor "$commit"; unset GIT_INDEX_FILE; git push origin refs/heads/editor
```
