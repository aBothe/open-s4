---
name: s4-rebuild
description: Rebuild (decompile to C++) functions of S4_Main.exe (The Settlers IV Gold, V2.50.1516) into the S4Rebuild hook DLL in Exe\decomp\rebuild. Use when asked to decompile, rewrite, rebuild or hook a function or subsystem of the game, to analyse its disassembly, or to test the rebuilt DLL.
allowed-tools: Agent
---

# S4Rebuild: rewriting S4_Main.exe in C++

Project: this repository, `Exe\decomp\rebuild\` in the game folder (the game is two levels up: `A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe`;
paths below starting with `Exe\`, `Config\` or `Log\` are relative to the game folder, the others to the repository).
Read `DEVELOPMENT.md` first ("Source files": the layout and where each file's details are; "Documentation": the other documents). The bugs found so far are in `BUGS.md`.

## Coding rules: load `s4-coding`
Before writing or changing C++ in `main\src`, load the `s4-coding` skill (Skill tool;
`.claude\skills\s4-coding\SKILL.md`). It holds the rules for namespaces, classes and members, globals, constants,
pointers, the MSVC6 ABI and the traps that compile and then break the game. An agent that writes or reviews code is
told to read that file.

## Agents
Agents (the Agent tool) may always be used with this skill, without asking first. Tell an agent to report only (no edits,
no game starts) and verify its key claims in the disassembly (see "Porting methodology").

## Shell: always PowerShell for build and test
- Run every build, test and tool command through the PowerShell tool, never Bash: `build.cmd`, `tools\test\*.ps1`,
  `tools\checkrets.py`, the Python tools, the screenshot and log checks. Use Bash only for `git`.
- Write the commands in PowerShell syntax from the start: `cmd /c .\build.cmd`, `Get-Process`, `Get-Content`,
  `Select-String`, `Copy-Item`, `Set-Content -Encoding ascii` for the config. No `&&`, no `$(...)`, no `/tmp` paths.
- Build: `$env:PYTHON = '<scratchpad>\venv\Scripts\python.exe'; cmd /c .\build.cmd` in the repository folder.
  The venv (pefile, capstone, ziglang) lives in the session scratchpad; create it with
  `python -m venv` and `pip install pefile capstone ziglang` if it is missing.
- Python tools: `& $env:PYTHON -I tools\disasm.py ...` (the `-I` flag stays).

## How it works
- `S4Rebuild.exe` starts `S4_Main.exe` suspended and injects `S4Rebuild.dll` (CreateRemoteThread + LoadLibraryA).
  The DLL loads before the CRT static initializers run, so those can be hooked too.
- `src\dllmain.cpp` `kHooks[]`: `{original address, {first 5 bytes}, replacement, name}`. The DLL checks the
  5 bytes, then writes `E9 rel32` at the original entry. `S4REBUILD=0` installs nothing (original runs).
- S4_Main has no relocations: game globals and functions are fixed addresses (how to declare them: `s4-coding`).
- Log: `Exe\S4Rebuild.log`; game trace: `Log\TraceNNN.txt`.

**Do not port what `tools/excluded.txt` lists:** replaced library code (the old statically linked XML parser; the
game uses AdvXMLParser). Check an address there before analysing it, also when a list of candidates names it.

## Workflow for a new function
**Nested functions:** always rewrite the nested functions too. When a function calls original helpers of its own
subsystem (the functions it calls that are part of the same work: a file lookup's helpers, a Lua command's
handler lists, a check's sub-check), rewrite those in the same change, one after the other, each with its hook.
Stop only at a function that is outside the subsystem or that is part of the external API (the Lua C API, BaseLib's
imports, the GUI and graphics engines), and list those as the boundary in the header comment of the source file. Do not leave a rewritten
function calling a nested original that could be rewritten.

1. **Analyse.** Tools in `Exe\decomp\rebuild\tools\` (Python needs `pefile`, `capstone`; run with `-I`):
   - `disasm.py <exe> <start> <end>` - disassembly with string and IAT annotations (start and end are separate args)
   - `rets.py <exe> <addr>...` - `ret N` of each function (stack cleanup = calling convention); `tbl:addr,n` dumps a vtable
   - `findstr.py <exe> <text>...`, `findptr.py <exe> <hexvalue>...`, `strs.py`, `funcinfo.py`, `pedis.py`
   - `vtcmp.py <exe> <class>...` - the vtables of a class and its subclasses side by side; says per slot whether a direct
     call is safe (`DIRECT`: one body) or the slot is overridden (`virtual`). Run it before replacing a `VFUNC` call.
   - `ghidra.ps1 <Script.java> <log> <args>` - headless, read-only Ghidra on `Exe\decomp\S4.gpr`:
     `Decomp.java` (decompile with callees), `Listing.java`, `Xrefs.java` / `XrefsAll.java` (callers), `Strs.java`,
     `Funcs.java <out> <start> <end>` (the functions of an address range with size, `ret` size and callers).
     Ghidra misses calls through jumps and dead code: scan `.text` for `E8`/`E9` rel32 to a target as well.
     `JAVA_HOME` / `GHIDRA_HOME` override the install paths.
   Ghidra's C is a guide only; the instruction listing is authoritative (argument order, `ret` size, inlined
   `std::string` code, EH state numbers).
2. **Write C++** by the rules of `s4-coding`, in the matching `main\src\<folder>\`.
3. **Hook.** Add a `kHooks` line; take the 5 expected bytes from the exe with pefile, never type them by hand.
   Replace calls from already rebuilt code to the original with direct calls to the new function.
4. **Build:** `build.cmd` (zig cc, `-target x86-windows.win7-gnu`; `ziglang` Python package works).
   Then check the stack cleanup of all hooks: `tools\checkrets.py S4_Main.exe build\S4Rebuild.dll` (must report 0 mismatches).
   If zig is not on PATH, set `PYTHON` to a Python that has `ziglang`, `pefile` and `capstone`.
5. **Install and test:** copy `build\S4Rebuild.dll` next to `S4_Main.exe` and follow "Testing rules" below.
6. **Document:** the header comment of the source file; open items in `docs/open-points.md`; the bug list (below).

## Porting methodology: checks before a function is written
- Confirm the start address. A window that begins mid-instruction gives a wrong listing: step back to the previous
  boundary and disassemble again. Two windows can disagree (0x434930 is a plain `ret 8`; the copy is at 0x4348F0 and
  0x434940), so the start is confirmed by a second window, not by one listing.
- Read the body to its last `ret`, not only the prologue. A getter can hide a side effect at its end (a call, a store
  to a global).
- Take the convention from `ret N` and from the call sites: the first pushed argument is the last parameter. Check the
  argument order at each caller before writing the signature.
- Check every field offset against the class header and its `static_assert`s. When an offset conflicts with the
  header (the military slot 6 port: `+4` read as a vector begin where the header names it `serial`), stop that function,
  write the conflict in the class header comment, and port the next one. Do not guess a layout to get the port done.
- An unmapped callee is called through its original address with an ORIG cast, named by its address and what is known
  about it (`((void (CC_THISCALL *)(void *, int32_t, int32_t))0x00432AE0)(this, difference, 0);`). Do not port a
  callee only to port its caller.
- A subagent's mapping of callees is a read-only report: verify its key claims (the `ret` size, the arithmetic) in
  the disassembly before relying on them.
- Each hook's 5 expected bytes come from the exe with pefile. Labels in `kHooks` contain no commas.
- Before writing an access, the traps of `s4-coding` (pointer or array, signedness, return value in `eax`, slot index,
  buffer sizes) are checked against the listing. A passing test does not clear them.
- A port that reads a global only in one branch is checked on a route that takes that branch, or the branch is
  named as unverified in the commit message.

## Checks from batches 16 to 28: what the thunk table does not show
- Read the member's source against the disassembly at the same address, not only the thunk's name. A thunk can be
  named after a member that does something else. Compare the callees, the stores (vtable, flag bytes) and the order.
- Scalar deleting destructors share one shape: `push esi; mov esi, ecx; call <body>; test byte [esp+8], 1; je; push
  esi; call <delete>; mov eax, esi; ret 4`. The body call and the bit-0 test are the two facts to confirm. CFileEx,
  CAnimal, ExtraCD and CGameState all matched; CGameState writes its base vtable directly and calls no body.
- Do not hook a CRT or allocator helper as if it were a member. `0x5AFEF6` is the operator delete used by every class
  (the OPERATOR_DELETE macros in the sources); `0x5B062E` is `free`. Hooking them changes every free in the game. A
  shared helper like that stays original and is called by its address.
- A `printf`-style trace is checked through its format strings: the push of each string address must match the source
  text exactly (CAITaskForce::CheckGlobalCount, 0x66002C and 0x65FFF0). The trace function is called by address.
- A field-stride check: `lea` chains that compute `eax * 549 * 8` are `player * 0x1128`, the CStatistic stride. Write the
  product out before trusting the offset.
- A thunk is counted only when its header is included in `dllmain.cpp`. Batches 20 and 22 failed to build because the
  header for the new thunk was missing; the build error names the missing symbol, so add the include and rebuild.
- Before a batch is registered, `tools/checkrets.py` must report 0 mismatches on the new hook bytes. The bytes are the
  first five bytes at the address; a thunk that starts with `mov eax, [esp+4]` has `8B 44 24 04` and one more byte.
- Entries that are not members (the GFX, WINSOCK, MSVCP and MSVCRT imports, the SIMPLENET data) are skipped by
  `find_thunks.py`; they are not part of the rebuild.

## Testing rules

- **Lua** is the upstream library in `dependencies\lua-3.2.1`, not the exe's copy. Never name a `lua::` entry hook in
  `S4REBUILD_SKIP`: original callers would then run the exe's library with another heap on the same state. After script
  or Lua changes, load tutorial 12 (`run.ps1 -Map "Tutorial\Tutorial12.map"`) with `S4REBUILD_LUACHECK=1` and expect `errors caught 4 of 4`,
  `ok 1782 bad 0` and `functions ok 170 bad 0`.
Test scripts in `tools\test\` (PowerShell; they find the game from their own location and write screenshots,
config backups and copied logs to `build\test\`, which git ignores). They follow the rules below:
- `run.ps1 [-Original] [-KeepRunning] [-Shot n] [-Map file]` - check that the game is not running, back up `Config\*.cfg`,
  copy the built DLL and launcher next to the game, start it and wait for the main menu.
- `menu.ps1 -Mission romans1|vikings1|mayans1 [-Original]` - from the main menu into that mission.
- `mission.ps1 -Mission m [-Original] [-Shots 4] [-Name n]` - a whole run with screenshots `n-<sec>.png`
  seconds after the game start; closes the game and restores the config even when something fails.
- `seedrun.ps1 -Map file -Skip "hook,hook"` - two short seed-trace runs (all hooks / those left out), compared. `-Skip` and `S4REBUILD_SKIP` match the FULL kHooks name, the whole text in quotes in src\dllmain.cpp, e.g. `"CTiling::BuildBlocks (0x5202F0; cdecl; no arguments)"`; a short name matches nothing and the run is then the rebuilt code against itself. Check the log line "N left out by S4REBUILD_SKIP=..." with N = the hooks you named. A skip removes the address hook only: a routine that other rebuilt code calls directly still runs rebuilt. The map is named on the launcher's command line (no menu clicks), as an absolute path or relative to the game's `Map` folder (default `Campaign\roman01.map`; `docs/testing.md`); `-Menu romans1` clicks through the main menu instead.
- `savetest.ps1 -Name n [-Original]` - a mission, ctrl+S after 3 s, the quick save copied to `build\test\n.exe` and removed from `Save\` again (stops if a `QuickSave.exe` exists: that would be the user's). To load a save in the
  original: main menu "Spiel laden" 630,394, then single player saves 555,190, the first entry 360,120, OK 700,548.
- `loadtest.ps1 [-Save saveR] [-Original] [-FixedWaits]` - copies `build\test\<Save>.exe` (from savetest) into `Save\`
  as `S4RLoadTest.exe`, loads it through "Spiel laden", screenshots and log copy, removes it again. `-FixedWaits` for
  runs with `S4REBUILD_SKIP` of the load states (their log lines are missing then); `-DeleteBeforeOk` removes the
  save before OK to test the loader's error path.
- `emu\priority_selftest.py` - offline differential test of CBuildingSupplyPriority (with its map helpers), CGoodTransportPriority and the priority functions of CEcoSector: the exe and the
  built DLL in a CPU emulator (pefile, unicorn; no game is started), original against hooked. Run it after changing those files.
- `screens.ps1 [-Name n]` - the credits, a mission won by the chat cheats, the end statistic and its details; screenshots `build\test\<n>-<stage>.png`. Run it after changes to those screens or their globals and compare with the build before.
- `selection.ps1 [-Skip "hook,hook"]` - mouse test of the in-game input handlers on romans1 1 (box select, group store and recall, move order, building select, working area, placement, demolish); screenshots `build\test\selection-<n>-<stage>.png`. Run it after changes to CInputProcessor and look at the screenshots.
- `click.ps1 -X -Y [-WaitFor text] [-Shot n]`, `input.ps1 -Seq "key:1B;wheel:-120;ldrag:x1,y1,x2,y2"`, `"down:11;key:53;up:11"` = ctrl+S (key codes
  in hex) - single inputs to the running game. `common.ps1` holds the paths, button positions, `Stop-Game`,
  `Restore-Config` and `Save-Screenshot`.

Safety and the user's files:
- Do not start the game while the user is playing: check `Get-Process S4_Main` first and stop if it runs.
- Close the game from the test script: `CloseMainWindow`, `WaitForExit(20000)`, kill only as a last resort.
- Back up `Config\*.cfg` before a run and restore it afterwards (the game rewrites them), also when the run
  fails (`try`/`finally`). A test setting such as `LandscapeHardware = 0` is changed only inside that backup window.
- Never remove or rename `Exe\ddraw.dll` (the DirectDraw wrapper): without it the game stops with
  "not able to initialize 3d rendering". Do not modify game files; patches go in the DLL.
- If the user interacts with the game during a test, ask before drawing conclusions about exits or input.

Batch rule (every three additions):
- Test after every 3 new rebuilt functions, not after each one. The reduced set, in this order: `savetest.ps1 -Name n`,
  `loadtest.ps1 -Save n -Name m` (alone, nothing else running), `seedrun.ps1` (romans1),
  `seedrun.ps1 -Map "User\1-dark-test.map"`, `random-map.ps1`, with `$env:S4REBUILD_COUNT='1'`.
- Pass: no `C0000005` in `Exe\S4Rebuild.log` and a normal exit of each step. Known noise: "TIMEOUT waiting for
  'starting the game'". Missing files are asked for with `io::CanOpenFile` before the open and only log "file could not be
  loaded"; a `CRASH exception 0xE06D7363` is a throw to look at (the game also throws C++ exceptions of its own).
- Use `dark-test` for residence buildings (`-Map "User\1-dark-test.map"`).

Keep runs short:
- In a mission, take screenshots or traces a few seconds (about 3-5 s) after "starting the game", not 20 s or
  more. This applies to runs of the original (`S4REBUILD=0`) as well.
- Seed traces: `S4REBUILD_TRACESEED=10` and about 5 s of play (a line every 10 ticks) instead of long runs.
- Menu clicks wait for the next screen's log line (`click.ps1 -WaitFor`), not a fixed time. Only the original
  writes no such lines; there use fixed waits (start 3 s, then 2.5 s per click).

Comparing with the original:
- Compare each change with an `S4REBUILD=0` run (or `S4REBUILD_SKIP=<hook names>` for a group of hooks) with
  the same clicks and the same timing, and look at both screenshots before calling a difference a regression.
- Simulation: rebuilt vs skipped hooks must give identical "tick N: seed ..." lines; a mission without input is
  deterministic (checked: Romans 1, Vikings 1, Mayans 1).

Pitfalls of the test scripts:
- Pink landscape or water (flat FF B6 FF) was an artifact of the old DirectDraw path, also seen in original runs
  (`S4REBUILD=0`). In a rebuilt run treat it as a regression.
- `System.Windows.Forms.Screen` keeps the screen size from its first use in a PowerShell process (a first
  screenshot in the 800x600 menu made later in-game ones 800x600 crops); `Save-Screenshot` reads the size with
  GetSystemMetrics on every call instead.
- PowerShell variable names ignore case: `$s` overwrites `$S`.
- Build from PowerShell (`cmd /c .\build.cmd`); from the Bash tool it silently does nothing. After each run
  check "N of N rebuilt functions installed" in `Exe\S4Rebuild.log`.

## Bugs of the original: always report them
Whenever analysis shows a bug, quirk, dead code or misleading message in the original:
1. Keep the original behaviour in the rebuild (unless the user asks for a fix) and mark it with a comment
   such as `/* bug of the original kept: ... */`.
2. Add a row to the table in `Exe\decomp\rebuild\BUGS.md`
   (number, function and address, finding, `kept` / `fixed` / `not rebuilt`). Verify claims against the
   binary (strings with `findstr.py`, references with `Xrefs.java`) before writing them down.
3. Mention new findings in the reply to the user.
Differences introduced by the rebuild itself go in `docs/rebuild-differences.md`, not in the bug list.

## Finding code
- Linear disassembly with `disasm.py` stops at data inside `.text`; disassemble with capstone `skipdata = True` to cover all of it.
- Ghidra has no functions in parts of 0x52xxxx-0x57xxxx (in-game GUI dialog procedures): find their start by the
  `mov eax, fs:[0]` prologue at a 16-byte boundary, and jump tables by reading the dwords after `jmp [eax*4 + table]`.
- An event's type is the dword after the `CEvn_Event` vtable store; a constant stored to `[esp + big offset]` right
  before `SendAMessage` is usually the EH state, not the type.

## Known landmarks
- Single player: CStateLocalType 0x4D4560, CStateCampaign3X3 0x4C2A10, CStateBriefing 0x4C0EB0, CStateGame 0x4C4850
  (Run 0x4C54A0, game end 0x4C5B90, HandleEvent 0x4C75F0 and the tick CGameRun::Run 0x4E5030 rebuilt), CStateEndStatistic 0x4C3ED0; in-game Extras 0x56F1D0,
  quit confirmation 0x564390. Button coordinates (menus 800x600): Single Player 630,254; Three Races 440,170;
  Romans 1 297,164; Vikings 1 507,124; Mayans 1 257,404; OK 700,548; in game (1280x1024) Extras 20,62. Clicks should not wait a fixed time: `click.ps1 -WaitFor "<log text of the next screen>"` waits for that line (then 300 ms), e.g. "single player state created", "three races campaign state created", "briefing state created", "starting the game"; `tools\test\menu.ps1` does the whole path into a mission in about 5 s.
- CStateGame::HandleEvent: unhandled events return false (0x4C9EFB); many key cases end at 0x4C92A8 (Tab check, else unhandled). Event types 0x191-0x1E8 and 0x1389-0x13BC go to the GUI controller at this+0xB0. The trace ring is at *0x65D588 (0x41EDD0 returns the next 0x18-byte entry, NULL when off). In-game input tests: `tools\test\input.ps1 -Seq "key:1B;wheel:-120;ldrag:x1,y1,x2,y2;rdrag:..."` works (unlike clicks on the Extras icon).
- Simulation checks: `S4REBUILD_SKIP=<hook names>` + `S4REBUILD_TRACESEED=10` (short runs, see "Testing rules"), a mission without input is deterministic; compare the "tick N: seed ..." log lines (`tools\test\seedrun.ps1 -Map file -Skip ...` runs and compares both). Build from PowerShell (`$env:PYTHON=...; cmd /c .\build.cmd`): started from the Bash tool, build.cmd silently does nothing, so check the "N of N rebuilt functions installed" count.
- Render (`CGameStateHandler_Render.cpp`): render configuration at 0x7B9398 (`SGfxRenderConfiguration`, 0x28 bytes, by value to GfxEngine), resolution table 0x665B40; GfxEngine traces "Requested render configuration" for each InitEngine / RebuildRenderEnvironment, so compare `Log\TraceNNN.txt` of a rebuilt and an original run. GfxEngine map callbacks are `__fastcall` (`CC_FASTCALL`).
- Sound (`CSoundManager.cpp`): CSoundManager at `g_pMusic` (0x4F3380-0x4F4E50), ISoundEngine of SoundEngine.dll at `g_pSoundEngine`; GUI sounds 0x5723D0; Update 0x4F4C60 per tick. Audio cannot be heard in tests: check the engine handles with a temporary `S4R_Log` instead.
- Graphics files (`CGfxManager.cpp`): CGfxManager at `g_pGfxManager` (0x583AA0-0x587EA0); its trace lines "GfxManager.cpp: Enabling / Disabling GfxFile n" in `Log\TraceNNN.txt` give the load order to compare with an original run.
- Game settings (`CGameSettings.cpp`, CGameType.cpp): `CGameSettings` at `CGameSettings::Current()` (0x4ED920-0x4EFF60); LoadMap 0x4EE590 fills the briefing texts (+0x320..+0x350), so compare briefing screenshots (`mission.ps1 -MenuShots`) with the original.
- Files (`CFile.cpp`): CFile (0x588EF0-0x5890E0) and CFileEx (0x589F50-0x58A6B0; `this` = the IFileEx subobject at
  +0x50) are rebuilt; call `S4R_CFile_*` / `S4R_CFileEx_*` from rebuilt code. The archive (file system object at
  0xA32D10) and BaseLib's tracked fopen (0x59ED00) are original. Errors are thrown as CBBFileException through the
  game's `_CxxThrowException` (0x5B0280, throw info 0x60D930).
- Save game (`CSavegame.cpp`, WriteSave 0x4E5D10): the chunks are written by the original parts.
- Load Game (`CStateLoadGame.cpp`): CStateLoadType 0x4CB930 (dialog 5), CStateLoadGame 0x4CAB50 (dialog 6), the save list
  0x4CB080 (table 0x7B6618, count 0x7B65F8, chosen name 0x7B65FC; also rebuilt after each in-game save) are rebuilt;
  the loader 0x4D5C50 too (`S4R_LoadSave`). Log lines "load type state created", "load game state created", "loading save", "loading failed".
  `catch (T&)` bodies read the caught object from `CatchTypeFrame::thrown` (a copy), not from the thrown object.
- Tick (`CGameRun.cpp`): the seed trace line also has a checksum of the statistics object (0x795938, 0x9A70 bytes)
  and the player colours (0x7D1410). The camera (0x4E4BD0) is x87 code copied instruction by instruction; compare
  the FPU instruction sequences of the built DLL with the original's (capstone) after changing it.
- WinMain 0x582800; CGameStateHandler::Init 0x4EADF0; main loop tick 0x4EAB90; main menu state 0x4D4A40.
- Config manager: `GetConfig` 0x5994E0, `g_pConfig` 0xA32A34. Vtable slots: 3 GetInt, 5 GetString, 6 GetEntry,
  9 Save, 12 Register, 16 LoadFile. Config variables: `src\config\configvars.inc` (generated by
  `tools\cfgvars.py` + `cfgvars2.py` + `gen_configvars.py`; do not edit by hand).
- `Config\Video.cfg` = section `ADVGAMESETTINGS`; `ShowVideos` value at 0x7B8E28 (`g_cfgPlayIntro`).
