# editor/src/engine - copy of the game's engine code

This folder is a copy of `main/src/engine` (the gfxengine tree and the headers it includes, and `ScreenMode.cpp`) so that
`S4EditorStandalone.exe` can use the rebuilt GfxEngine without loading `Editor\GfxEngine.dll`.

- Copied from commit `79db671868ab9f614f3116d98b0315c25c698e9885d45b2431d507e269592def` (`git rev-parse HEAD` when copied).
- Not copied: `docs/` and `.asm.txt` listings. `s4.h` is replaced by `EditorEngineSupport.hpp` (the names the copy uses),
  and the cheat flag `game/cheats/PlayerManacoptersFlag.hpp` by an editor-side header.
- `ScreenMode.cpp` is the editor's version (no game configuration; kConfigured is 1600x1200).
- `EngineRuntime.cpp` has the array forms of `operator new[]` / `delete[]`.

The copy is meant to be merged into `common/` later. Until then, changes to the game's engine go to `main/src/engine` and
must be copied here again (or the copy is removed when `common/` has the code).

Rules of the copy: no `s4.h`, no game globals, no `main/src` includes. The DirectDraw calls go to the OpenGL
`DirectDrawBackend`, so the copy never loads `ddraw.dll` or `dxwrapper.dll`.
