# engine/gfxengine: the rebuilt functions of GfxEngine.dll

Status: **rebuilt, built, hooked.** The rebuilt functions of `GfxEngine.dll` live in this folder
(`main\src\engine\gfxengine`, namespace `engine::gfxengine`). They are part of the main build: `build.cmd`
compiles every `.cpp` below `main\src`, so the files here go into `S4Rebuild.dll` with no build change.

Checked so far:
- `build.cmd` compiles with no errors; `tools\checkrets.py` 0 mismatches (it covers only the game's own hook table,
  not the five GfxEngine hooks, which are checked by the trace comparison below).
- `tools\test\seedrun.ps1 -Mission romans1`: 33 of 33 GfxEngine hooks installed (0 of 33 with the skip list); the tick trace is identical (6/6). One run before that gave 6 / 5 (the skip run had one tick line fewer, a timing difference of the short mission); the script prints IDENTICAL on the lines it compares, so a count mismatch is only visible in the first line of its output.
- The `GFX ENGINE:` trace lines of the all-hooks run and of the `S4REBUILD_SKIP` run (the original code) are identical
  (75 lines); only the window handle values differ.
- `tools\test\random-map.ps1`: the random map renders (landscape, buildings, HUD).

Not exercised on this machine: `GfxDevice::InitCommon` (0x18C0C5C0). The render setup takes the other device path
(`isNT4` false, so `GfxDevice::CreateRenderDevice` 0x18C0D140 runs; its trace line says "Interface 7", while the line of
0x18C0C5C0 says "Interface 3"). The hook is installed and the code is built, but nothing has run it yet.
`CreateRenderDevice` was compared with the original by the descriptions of the eight surfaces it creates, the device
flags and the colour class, in software and hardware mode: identical. Its error paths, the `isNT4` surface targets and
the "already initialized" return have not run.

`tools\test\emu\gfx_diff.py` runs every hook of the table twice in a CPU emulator from the same random state (original code
and rebuilt trampoline, callees and imports stubbed) and compares the engine's data, the memory, the calls, the return
value and the stack. The 73 hooks of the `RebuiltGfxEngine_*.cpp` files show no difference (2026-12-23). It is no proof:
the state is random, so some branches are rarely reached, and the callees are stubs. The older hooks have not been run
through it.

Each hook runs in its own process, 2 at a time (`-j N` to change it), at idle priority, so the machine stays usable. `PARTLY` marks
a hook whose test ran under 70% of the original instructions: it is only weakly tested.
`tools\checkgfxrets.py` checks the `ret N` and the 5 expected bytes of every GfxEngine hook in the built DLL.

`gfx_diff.py` gives the `GfxSurface*` hooks a fake `IDirectDrawSurface7`, so their calls and arguments are compared too.
Known harness artifacts: `GfxTable40ED8::Reset` (the original's callee is stubbed, the port does the clearing inline) and
`GfxSurface::InitSolidFills` (the port calls a rebuilt member directly, so no call is recorded).

## Target

- `Exe\GfxEngine.dll` (the game's graphics engine, image base 0x18C00000, 109 exports of `IGfxEngine`, imports from
  `DDRAW.dll`, `GDI32`, `USER32`, `KERNEL32`, `MSVCRT`, `BB_Support.dll`).
- `Exe\GfxEngine.dll` is the file the game loads. It differs from `Exe\GfxEngine orig.dll` only in one resolution entry
  (0x18C1068E, 1920x1080 instead of 1024x768). Both are analysed as the same code.
- The game's side of the engine (its calls and the callbacks it gives the engine) is in `engine\IGfxEngine.hpp`
  and `game\CGameStateHandler_Render.cpp`.

## Layout

| Path | What |
|---|---|
| `GfxSurfaceCreate.cpp` | the surface creation 0x18C04450 (rebuilt before, moved here); `S4R_GfxInstallRenderHooks` installs the hooks below |
| `GfxEngineGlobals.hpp` | the GfxEngine globals used by the rebuilt functions (the `SGfxRenderConfiguration` copy at 0x18C38FC8, the device pointer at 0x18C664F4, the original helpers) |
| `GfxDevice.hpp` / `GfxDevice.cpp` | the 0x76C-byte device object at 0x18C664F4 (class name a guess, from its job) and the software DirectDraw creator 0x18C01950 |
| `GfxDevice_InitCommon.cpp` | 0x18C0C5C0, the common init of the DirectDraw surfaces, cursors and clippers ("GFX ENGINE: Begin common init") |
| `RebuiltGfxEngine.hpp` / `RebuiltGfxEngine.cpp` | `RebuiltGfxEngine`, the engine object as a class implementing `engine::IGfxEngine` (0x28 bytes, `game_new(0x28)`): the constructor 0x18C04F80, `InitEngine` 0x18C05220, the software probe 0x18C078B0, the render-object setup 0x18C0F5F0, and the accessors `IsGuiMode`, `GetGfxMode`, `GetOutputWidth`, `GetOutputHeight`, `IsGfxEngineRebuilded`, `GetCursorShape`, `EnableIconLayer`, and `IsCursorVisible`, `IsCursorFixed`, `IsHardwareEngine`, `IsHardwareRenderingPossible`, `IsSoftwareRenderingPossible`, and the callback registrations `SetIconCallbacks`, `SetReloadCallback`, `SetOwnerIDCallback`, `SetMiniMapColorCallback`, and the plain stores `SetWidthOfLeftGuiBorder`, `SetTickCounterAddress`, `ForceMiniMapRefresh`, `SetIndexWave1`, `SetIndexBorderstone`, `SetFoggingUpdateMode`, `SetFoggingFadingStep` (its fog path is not exercised by romans1; the trace check does not cover it), `GetRenderHeight` (writes no trace line, so the trace check cannot show whether the game calls it), `SetCursorShape` and `FixCursor` (no trace line either; ShowCursor, SetCursor and the cursor box are not traced, so they are checked only by the build and the run not crashing), `IsResolutionPossible` (`__stdcall` like the other exports: it returns with `ret 8`; the render target at +0x34 has a `__stdcall` `EnumModes` slot: declared thiscall, DirectDraw got the flags as the object and crashed in `DDRAW.dll` at game start), `ShowFrame` (it runs every frame: the random-map screenshot shows the frame is drawn; the non-surface path (`renderSetupFlag` clear) calls the original 0x18C0EA50 and is not exercised) |
| `RebuiltGfxEngine_*.cpp` | more `IGfxEngine` exports by topic: `Setters`, `Camera`, `Coordinates`, `GuiSurfaces`, `GuiAccess`, `PlayerUi`, `Objects`, `Frame`, and `RenderFrame` (0x18C055C0, the caller of the three landscape draws) |
| `landscape\` | the landscape draw (0x18C230F0) and grid setter (0x18C2E89A), namespace `engine::gfxengine::landscape`: `Draw` (entry, view setup), `Body` (the blocks, `Body_*.cpp`), `TextureBatch`, `TileTriple`, `SoftwareTriangle`, `Grid`; `Globals.hpp`, `BodyMath.hpp`, `Triangles.hpp`. Findings: `docs\LandscapeDraw-findings.md` |
| `GfxDevice_InitHardware.cpp` | 0x18C0DEA0, the Direct3D init ("GFX ENGINE: Begin hardware init."): texture surfaces, the two Direct3D devices and their render states, the object cache |
| `landscape\VertexBuffer.cpp`, `landscape\VertexTemplates.cpp` | the vertex buffer 0x18C2BA60, the texture coordinate templates 0x18C27780 and the slot reset 0x18C27890 |
| `delta\` | the landscape delta draw (0x18C25610), namespace `engine::gfxengine::delta`: `DeltaBody`, one file per address range; it redraws the cells with bit 0x40 of byte 3 set, in the row range [0x18C39080, 0x18C39084] |
| `camera\` | the camera window draw (0x18C2C240), namespace `engine::gfxengine::camera`: `CameraDraw` and `CameraBody`, a copy of the landscape draw with its own globals and stack layout; it uses the landscape `TextureBatch`, `TileTriple` and `SoftwareTriangle` |
| `GfxSurfaceVTables.cpp` | the two surface vtables, defined here: the wrappers no longer use the DLL's, so `S4REBUILD_SKIP` of a surface hook does not reach calls through a vtable |
| `GfxSurface.cpp`, `GfxSurfaceNonNt4.*` | the two surface wrappers around the DirectDraw surface (vtables 0x18C33214 and 0x18C331C0; the second name is a guess) |
| `GfxCacheManager.*`, `GfxRecordTable.*`, `GfxGlobalSetters.*` | the cache manager's entry and lock methods, the 16-byte record list at 0x18C60F28, and small global setters (the last two names are guesses) |
| `objectdraw\` | the seven software object draws (0x18C160A0, 0x18C1D060, 0x18C1EF70, 0x18C17350, 0x18C1E790, 0x18C22550, 0x18C16B70; slots 0..6, namespace `engine::gfxengine::objectdraw`, `ObjectDrawSlot<n>`, names are guesses) and `DrawShadow`, their hook entries with the in-game comparison against the original; the seven hardware draws (`ObjectDrawHardwareSlot<n>`), their hook entries `HardwareShadow` and the helper addresses `HardwareHelpers`; the helpers (`ObjectDrawHardwareCachedPicture`, `ObjectDrawHardwareBlit`, `ObjectDrawCacheEntry`), their hook entries `HelperShadow` and their callee addresses `CacheCalls` |
| `GfxEngineHooks.cpp` | the hook table (5 bytes each, checked before patching) and the installer |
| `docs\InitEngine-chain.md` | the call chain from `DDRAW!DirectDrawCreate` to `IGfxEngine::InitEngine`: both routes, every function on them, the stack conventions, what is verified and what is not |
| `docs\InitEngine-chain.asm.txt` | the full annotated disassembly of those functions (`tools\disasm.py`, string and IAT annotations) |
| `tools\gfxchain.py` | the call-graph search: `python -I tools\gfxchain.py <GfxEngine.dll> InitEngine 0x18c2fedc --dump` |

## How the hooks work

`Exe\GfxEngine.dll` is not replaced and stays untouched (it is a game file). The rebuilt functions are installed into
the loaded GfxEngine at its original entry addresses: `S4R_GfxInstallRenderHooks` (called before `InitEngine` in
`CGameStateHandler_Render.cpp`) calls the installer in `GfxEngineHooks.cpp`, which checks that the module is at
0x18C00000 (the rebuild uses absolute addresses), checks the 5 expected bytes of each entry, writes `E9 rel32`
with `VirtualProtect`, and logs how many were installed. `S4REBUILD_SKIP=<name>` leaves a hook out, as for the
game's hooks, so a rebuilt function can be compared with the original.

Verification plan:
1. `tools\checkrets.py` only covers the game's hooks; the GfxEngine hooks are checked against the `ret N` of the
   originals in `docs\InitEngine-chain.md` (0x3C, 0, 8, 0, 0).
2. The `GFX ENGINE:` lines of `Log\TraceNNN.txt` from an `S4REBUILD=0` run and a rebuilt run must match
   (same text, same order); the `swError`, `hwError` and `hwInfo` values must match too.
3. A menu-to-mission run and `tools\test\random-map.ps1`.

## Comparing the object draws

The ports are live. `S4REBUILD_DRAWDIFF=N` compares every Nth call of each draw: the original runs, the memory it
wrote is put back (for draw 3 also the list entries and count it appends on its caller's stack), the port runs, and the data sections, the surface between its clip limits, the object record and
the result are compared. Mismatches are logged and the original's result is kept. `S4REBUILD_DRAWDIFF_SLOT=0..6`
compares one draw only; use it for the rare ones, because comparing every draw makes frames so slow that they get
few calls. `S4REBUILD_SKIP=ObjectDraw<n>` leaves a port out. `tools\test\seedrun.ps1` does not see drawing errors.

The hardware draws run only with both `LandscapeHardware = 1` and `ObjectHardware = 1` in `GameSettings.cfg`. With the
same setting `HardwareShadow` compares them at the helper calls: the three helpers are replaced by recorders for one
run of the original and one of the port, and the calls, their arguments, the scratch blocks, the data sections, the
object record, the list of draw 3 and the result are compared. The original with the real helpers then draws the
picture. `S4REBUILD_SKIP=ObjectDrawHardware<n>` leaves a port out.

`S4REBUILD_HELPERDIFF=N` does the same for the three helpers: the cache and record functions of `CacheCalls.hpp` are
replaced by recorders and a private buffer stands for the locked texture, which is compared too. Zoom during the run:
the scaled pass of 0x18C0AC40 runs only then. `S4REBUILD_SKIP=ObjectDrawCachedPicture`, `ObjectDrawBlit` or
`ObjectDrawCacheEntry` leaves a port out.

## Open

- Object draws: 0x18C22550 (slot 5) draws the building-spot markers, so plain map runs never call it. The placement
  test (`tools\test\selection.ps1`) with `S4REBUILD_DRAWDIFF=1` and `S4REBUILD_DRAWDIFF_SLOT=5` does: 758 calls, no
  mismatches. In 0x18C1EF70 only the unscaled main draw was
  seen running; in 0x18C17350 the shade scale, the first record, the mode 0xFFFF and scaled modes, the groups of
  info+0x220 and info+0x68, the fallback to the info+0x58 record when info+0 is empty, the second draw and the queue write of entry 20 did not run. These are checked by reading
  the listing only.
- Hardware object draws: compared without mismatches on the maps 1,1, 2,1, 3,1 and 2-building-test. Slot 5
  (0x18C0AB30) is compared by the placement test as above (10709 calls, 6614 helper calls, no mismatches). Slot 2
  (0x18C0A3E0) made few helper calls; which of their branches ran was not
  counted.
- Hardware helpers: compared without mismatches on the same maps with zooming. A run count of 0 in a picture stream
  writes nothing in the ports, where the original's loop would run on through memory.
- `DrawObjects` (0x18C11BB0) is rebuilt in `drawobjects/` (hook `DrawObjects`). Its pieces: `Setup`, `Ground`,
  `CellObjects`, `Lists`, `Fill` and `Finish` (`Pieces.hpp`), sharing the stack slots of the original in `Frame`.
  `S4REBUILD_OBJDIFF=N` runs the original and the port on every Nth frame and compares the object draw calls and the
  result, and with software object drawing also the data section and the surface pixels
  (`S4REBUILD_OBJDIFF_CONTROL=1` compares the original with itself). No mismatches on software and hardware runs.
- Not reached by any run, checked against the listing only: the hardware loops of the three groups in `Fill` (the queues
  were empty in every hardware frame), queue C altogether, the software pixel copies and the byte-size (-2) entries of
  `Lists`, the edge-of-map checks of `Ground` and its early return for flag 0x40, the variant -1 and unknown-variant
  draws and the out-of-range kind of `CellObjects`, and in `Finish` the end of the icon list (0xFF), the clamps of the
  selection rectangle and, in hardware mode, its surface lock and unlock. `Fill.cpp` is still one statement per instruction: every instruction of
  0x18C13FF5..0x18C15753 is present in order, with the same constants, registers and jumps (compared by script).
  To do: merge its three groups and replace the emulated registers and flags with plain C++.
- The delta draw calls the rebuilt software rasteriser directly; 0x18C2E8CB itself is not hooked.
- The hardware object branches of `InitHardware` have not run (`ObjectHardware = 0` in every test).

- The routes in the chain doc are named by what the code does: route 1 (`IsSoftwareRenderingAvailable`) is a capability
  probe that runs only when `mmx` is set; route 2 (`InitEngine` through `InitRenderObject`) is the real init. The choice
  between the common init 0x18C0C5C0 and the helper 0x18C0D140 depends on `isNT4`, which the trace of a normal run shows
  (the "Begin common init" line appears in the logs of this machine).
- The HRESULT error report 0x18C0FC80 is a bare `ret` in this DLL; the runtime stubs (new, free, DirectDrawCreate) are
  called through the DLL's import table. Of the DLL's code, rebuilt code still calls the CRT's atexit (0x18C2FF3E,
  `DdBltFx.cpp`) at its address.
- `HardwareProbe::Run` (0x18C01000, with its callback 0x18C01F20) was compared with the original by its result, flags,
  adapter data and trace lines on this machine, where it succeeds: identical. None of its failure paths has run.
- `GfxCacheManager::AddRecord` (0x18C03DF0) was compared with the original, vertex buffer and result, on hardware
  runs without mismatches. No run passes it a fraction, so its strip path was compared with fraction values forced by
  the temporary harness.

## Testing without the original code

`S4REBUILD_GFXWIPE=1` overwrites the original code of GfxEngine.dll with `int3` after the hooks are installed (the jumps,
the import stubs and the CRT stay). Original code that still runs shows up as `CRASH exception 0x80000003`; original
data kept among the code shows up as wrong behaviour. Run it after changing what still comes from the DLL.
It also overwrites the read-only constants and tables that are C++ now (`WipeMovedData`:
`GfxConstants.hpp`, `landscape/TextureTables.hpp` and the tables of the classes), so a reader left on them shows up.
It does not cover the rest of the DLL's data sections (strings, variables, resources).

The wipe also zeroes what the 21 static initializers wrote and rebuilds it with `GfxStaticInit::Run`, which gave the
same bytes as the original initializers (compared 2026-12-25).
