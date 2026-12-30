---
name: s4-rebuild
description: Work on S4Rebuild, the C++ rebuild of The Settlers IV Gold (S4_Main.exe V2.50.1516 and the game's own DLLs) in Exe\decomp\rebuild - make it independent of the original binaries (real C++ classes instead of exe vtables, globals and constants in the sources, own imports and executable, replaced engine DLLs), analyse disassembly, port what is left, build and test. Use for any change of behaviour or structure of the rebuild, when asked to decompile, rewrite, hook or test something of the game, and to catch or reproduce a crash (0xC0000005) under the cdb debugger (debugging.md).
---

# S4Rebuild: independent of the original binaries

Repository: `A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild` (this folder). The game is two levels up; paths below
starting with `Exe\`, `Config\` or `Log\` are relative to it, the others to the repository.
Read `DEVELOPMENT.md` first. The state of the independence work is in `docs\independence.md`, open items in
`docs\open-points.md`, bugs of the original in `BUGS.md`. Before writing or changing C++ in `main\src`, load the
`s4-coding` skill.

## The goal
The game's binaries become data files only: none of the code of `S4_Main.exe` or of the game's own DLLs runs, the
program keeps no state in their memory, the classes are readable C++, and at the end `S4Rebuild.exe` starts without
loading the exe as a program. Third-party libraries stay (mss32, binkw32, ddraw, DbgHelp, the Microsoft runtime).
The porting of the exe's functions is finished (0 calls into unhooked exe code), so the work now is to **restructure**
what is rebuilt, and to port only what the DLLs still run.

Order:
1. Exe: classes (no exe vtables), globals and constants in the sources, runtime and imports, own executable.
2. DLLs, smallest first: `VideoEngine`, `EventEngine`, `BB_Support`, `MapAccess`, `GuiEngine2`, `MapGenerator`,
   `EconomyAI`, the rest of `GfxEngine`, and `S4_BBGCClient`, `RTComp`, `Utility`. `SoundEngine` is replaced already.

Rules: saves stay compatible (where a class's new layout differs from its saved form, a load/save adapter reads and
writes the original format; removing exe vtables matters more than identical objects), seed traces stay identical,
bugs of the original are kept, constants may be copied into the sources, RTTI data is not copied.

## Measure
```powershell
python -I tools\independence.py --update "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" > <scratch>\ind.txt      # what is still taken from the exe
python -I tools\enginedependence.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" --update                     # the DLLs
python -I tools\independence_doc.py <scratch>\ind.txt "<one sentence on what changed>"                          # the table in docs\independence.md
```
No figure may rise; `--update` refuses a rise. `independence.py --list vtable|constant|written|read|address` names the
places.

## Converting a class hierarchy (the main work)
Before editing:
- List the family and its slots: `tools\rtti.py <exe> <name>`, `tools\vtcmp.py <exe> <base class>`.
- List every creation, vtable store or comparison, raw `VFUNC`, raw vptr read, `memset`/`memcpy` over an object,
  **`msvc6::RTDynamicCast` with the family as source**, save/load use, and DLL that receives the object.

While editing:
- The whole family converts in one change. A half-converted vtable breaks the game.
- Virtual methods in the original slot order. Keep slot order and calling convention exactly where a DLL still calls
  the object; otherwise the order is free but keep it unless there is a reason.
- A compiled vtable has no type locator (`-fno-rtti`), so a runtime cast on a converted object fails: replace it with
  a virtual (`AsLobbyConnect()`) or a type id with the same accept set (the class and everything derived from it).
- Real constructors and destructors; no `SetVtableOnly`, no vtable member. Grep for the callers of every member that
  is removed or renamed (`Construct`, `Destruct`, `ScalarDtor`).
- The DLL runs no dynamic initialisers. A global object is raw storage plus placement new:
  `alignas(8) static uint8_t s_storage[N];` with `alignas` on the declaration **and** the definition.
- A hook thunk that calls a virtual member calls it qualified (`self->Class::Method()`) and ends with
  `S4R_NO_TAIL_JUMP()`, else `checkrets.py` reports a mismatch.
- `main\src\startup\InitialiserList.inc` is generated: a constructor without a hook row goes into `CONSTRUCTORS` in
  `tools\gen_initialisers.py`, then regenerate. Never edit the `.inc` by hand.
- `static_assert` field offsets and size of saved or shared classes.

## Replacing a DLL
1. `tools\enginedependence.py <exe> --exports <DLL>` and the hook table in `main\src\engine\<dll>\`: what is used,
   what is rebuilt, what is open. `tools\dllfuncs.py <dll> --hooks <Hooks.cpp> --out <folder>` lists and dumps the
   open functions; `tools\checkdllrets.py` checks the hooks.
2. Port every function that can be reached; data and resources inside the DLL move into the sources or are read
   from the file as data.
3. Compare with the original: seed traces (EconomyAI, MapGenerator), identical random maps and saves, screenshots
   for drawing.
4. Take the DLL out: remove its `main\imports\*.def` import from the link (`build.cmd`, `CMakeLists.txt`) and call the
   replacement. Check the module list
   of the running game (32-bit PowerShell: `(Get-Process -Id n).Modules`), and test with the file removed only on a
   copy of the game folder.

## Porting a function that is left
Analyse with `tools\disasm.py`, `rets.py`, `findstr.py`, `findptr.py`, `funcinfo.py`, `ghidra.ps1` (headless, on
`Exe\decomp\S4.gpr`). The listing is authoritative, not decompiled C.
- Confirm the start address; read to the last `ret`; take the convention from `ret N` and the call sites.
- Check offsets against the class header; on a conflict stop and write it in the header.
- A hook row's five expected bytes come from the binary with pefile, never typed by hand. Labels have no commas.
- Rewrite the nested functions of the same subsystem with it.
- `tools\excluded.txt` lists what is not ported.

## Agents
Use Haiku agents for porting and conversion, Sonnet when a task is too big for Haiku. Tell a Haiku agent to read
`agent-checklist.md` next to this file. What has gone wrong before, so say it in the prompt:
- **One owner per class.** Check the RTTI base lists before splitting: two agents on overlapping families
  (CBuildingInfo is a CInfoExchange) overwrite each other. Give exact class names that exist.
- The agent does not build, test or run git; it changes only its own lines in shared files (`GameStart.cpp`).
- It converts its whole family or nothing. An agent that stops with a doubt usually needs the decision and a resume,
  not a new agent. An unfinished conversion is finished or reverted before anything is built.
- A report is a claim: read the diff, check `ret` sizes and offsets, and review every change no test reaches.

## Build and check (PowerShell)
`build.cmd` does nothing from Bash. Bash is for `git` and edit scripts.
```powershell
cmd /c ".\build.cmd > build\build.log 2>&1"; Select-String build\build.log -Pattern 'error[: ]|undefined|compilation failed|^Built '
python -I tools\checkrets.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" build\S4Rebuild.exe      # 0 mismatches
python -I tools\checkcalls.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe"                         # after adding a call of an original address
```
If Python lacks `pefile`, `capstone` or `ziglang`, set `$env:PYTHON` to a venv that has them.

## Debugging
A crash that must be reproduced by hand runs under cdb: see `debugging.md` next to this file.

## Test
Do not start the game while the user plays (`Get-Process S4_Main,S4Rebuild`). The test scripts back up and restore
`Config\*.cfg`; change a config only inside such a window. Never remove or rename `Exe\ddraw.dll`, never modify game
files.
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\routes.ps1 -Tag name
```
runs save, load, both seed runs, a random map and the mouse test with the wipe of the engine DLLs on. Then:
- look at `build\test\nameload-game.png` and `selection-*.png`: logs pass with broken drawing;
- expected lines and the other scripts (`run.ps1`, `mission.ps1`, `seedrun.ps1 -Skip`, `click.ps1`, `input.ps1`) are
  in `docs\testing.md`;
- after script or Lua changes load tutorial 12 (`run.ps1 -Map "Tutorial\Tutorial12.map"`) with `S4REBUILD_LUACHECK=1`:
  `errors caught 4 of 4`, `ok 1782 bad 0`, `functions ok 170 bad 0`. Never name a `lua::` hook in `S4REBUILD_SKIP`;
- a change no route reaches is compared with the listing and named as unverified in the commit message. Widen the
  routes when a path matters (`docs\open-points.md`, section 1).

Traps of the tests: `-Skip` and `S4REBUILD_SKIP` match the full hook name; a `catch (T&)` body reads a copy; shots of
a mission after 3-5 s are enough; a `CRASH exception 0xE06D7363` at tick 0 of the dark test is the missing script.

## Document and commit
- Header comment of the source file; differences brought by the rebuild in `docs\rebuild-differences.md`; bugs of the
  original as a row in `BUGS.md` (verified against the binary) and in the reply.
- Commit and push at milestones, on `main`, files by name (`git add main/src docs tools BUGS.md .claude/skills`).
  The working tree may hold the user's own changes (`dev.txt`): leave them. Never commit anything from `Save\`.

## Landmarks
- How it works: `S4Rebuild.exe` is the game's process, built from `main\src` alone. `WinMain` (`EntryPoint.cpp`) checks
  the files and the engine DLLs; `S4R_RunGame` (`GameStart.cpp`) reads `S4_Main.exe` as data (`engine::ExeFile`; never
  mapped as a program), hooks the engine DLLs that are not rebuilt and calls `S4R_EntryPoint`, the rebuilt C runtime
  start-up, which calls the rebuilt `WinMain`. `kHooks[]` in `GameStart.cpp` patches nothing: it lists every rebuilt
  function with its original address, for `checkrets.py` and `independence.py`. The exe is linked at 0x10000000 and
  `tools\patch_pe.ps1` sets the header fields of S4_Main.exe (no DEP, no dynamic base, 1 MB stack).
- Logs: `Exe\S4Rebuild.log`, `Log\TraceNNN.txt` (graphics file load order, render configuration).
- Single player: CStateMainMenu 0x4D4A40, CStateGame 0x4C4850 (tick CGameRun::Run 0x4E5030); WinMain 0x582800.
  Menu buttons (800x600): Single Player 630,254; Three Races 440,170; Romans 1 297,164; OK 700,548.
- Config manager `GetConfig` 0x5994E0; config variables `main\src\config\configvars.inc` (generated by
  `tools\cfgvars.py`, `cfgvars2.py`, `gen_configvars.py`).
- Save game: `CSavegame.cpp` (WriteSave 0x4E5D10); loader 0x4D5C50.
