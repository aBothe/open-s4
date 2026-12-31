# engine/gfxengine: the rebuilt functions of GfxEngine.dll

Status: **rebuilt; the program does not load `GfxEngine.dll`.** The rebuilt functions live in this folder
(`common\engine\gfxengine`, namespace `engine::gfxengine`). The game and the map editor both use them; what differs between the two
programs is in `engine/GfxEngineHost.hpp` under each one's `src`. They are part of the main build: `build.cmd`
compiles every `.cpp` below `main\src` and `common`. Its float
arithmetic follows the game's mode (24-bit, truncating) in both programs: one `static_cast<float>` for each x87 operation
of the original. The file `Exe\GfxEngine.dll` must still be present: the cursors and the two
bitmaps of the engine are read from it.

Checked so far:
- `build.cmd` compiles with no errors; `tools\checkrets.py` 0 mismatches (it covers the game's own hook table).
- With all hooks on and off the tick traces of romans1 and the `GFX ENGINE:` trace lines were identical (measured while
  the original DLL was still loaded, with an early, smaller hook table).
- `tools\test\random-map.ps1`: the random map renders (landscape, buildings, HUD).

Not exercised on this machine: `GfxDevice::InitCommon` (0x18C0C5C0). The render setup takes the other device path
(`isNT4` false, so `GfxDevice::CreateRenderDevice` 0x18C0D140 runs; its trace line says "Interface 7", while the line of
0x18C0C5C0 says "Interface 3"). The code is built, but nothing has run it yet.
`CreateRenderDevice` was compared with the original by the descriptions of the eight surfaces it creates, the device
flags and the colour class, in software and hardware mode: identical. Its error paths, the `isNT4` surface targets and
the "already initialized" return have not run.

The functions were compared with the original ones by an emulator test while the DLL was still loaded (2026-12-23, up to
commit ea5cc483): the 73 hooks of the `RebuiltGfxEngine_*.cpp` files showed no difference (no proof, the state was random
and the callees stubs).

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
| `GfxSurfaceCreate.cpp` | the surface creation 0x18C04450 (rebuilt before, moved here) |
| `IGfxEngine.cpp` | the methods of `engine::IGfxEngine`, the game's side: each calls `RebuiltGfxEngine` |
| `GfxResources.*`, `PeResourceFile.*` | the cursors and bitmaps, read from the bytes of `GfxEngine.dll` (its resource directory is parsed here) |
| `GfxEngineGlobals.hpp` | the GfxEngine globals used by the rebuilt functions (the `SGfxRenderConfiguration` copy at 0x18C38FC8, the device pointer at 0x18C664F4, the helpers) |
| `GfxDevice.hpp` / `GfxDevice.cpp` | the 0x76C-byte device object at 0x18C664F4 (class name a guess, from its job) and the software DirectDraw creator 0x18C01950 |
| `GfxDevice_InitCommon.cpp` | 0x18C0C5C0, the common init of the DirectDraw surfaces, cursors and clippers ("GFX ENGINE: Begin common init") |
| `RebuiltGfxEngine.hpp` / `RebuiltGfxEngine.cpp` | `RebuiltGfxEngine`, the engine object as a class implementing `engine::IGfxEngine` (0x28 bytes, `game_new(0x28)`): the constructor 0x18C04F80, `InitEngine` 0x18C05220, the software probe 0x18C078B0, the render-object setup 0x18C0F5F0, and the accessors `IsGuiMode`, `GetGfxMode`, `GetOutputWidth`, `GetOutputHeight`, `IsGfxEngineRebuilded`, `GetCursorShape`, `EnableIconLayer`, and `IsCursorVisible`, `IsCursorFixed`, `IsHardwareEngine`, `IsHardwareRenderingPossible`, `IsSoftwareRenderingPossible`, and the callback registrations `SetIconCallbacks`, `SetReloadCallback`, `SetOwnerIDCallback`, `SetMiniMapColorCallback`, and the plain stores `SetWidthOfLeftGuiBorder`, `SetTickCounterAddress`, `ForceMiniMapRefresh`, `SetIndexWave1`, `SetIndexBorderstone`, `SetFoggingUpdateMode`, `SetFoggingFadingStep` (its fog path is not exercised by romans1; the trace check does not cover it), `GetRenderHeight` (writes no trace line, so the trace check cannot show whether the game calls it), `SetCursorShape` and `FixCursor` (no trace line either; ShowCursor, SetCursor and the cursor box are not traced, so they are checked only by the build and the run not crashing), `IsResolutionPossible` (`__stdcall` like the other exports: it returns with `ret 8`; the render target at +0x34 has a `__stdcall` `EnumModes` slot: declared thiscall, DirectDraw got the flags as the object and crashed in `DDRAW.dll` at game start), `ShowFrame` (it runs every frame: the random-map screenshot shows the frame is drawn; the non-surface path (`videoModeActive` clear) calls the original 0x18C0EA50 and is not exercised) |
| `RebuiltGfxEngine_*.cpp` | more `IGfxEngine` exports by topic: `Setters`, `Camera`, `Coordinates`, `GuiSurfaces`, `GuiAccess`, `PlayerUi`, `Objects`, `Frame`, and `RenderFrame` (0x18C055C0, the caller of the three landscape draws) |
| `landscape\` | the landscape draw (0x18C230F0) and grid setter (0x18C2E89A), namespace `engine::gfxengine::landscape`: `Draw` (entry, view setup), `Body` (the blocks, `Body_*.cpp`), `TextureBatch`, `TileTriple`, `SoftwareTriangle`, `Grid`; `Globals.hpp`, `BodyMath.hpp`, `Triangles.hpp`. Findings: `docs\LandscapeDraw-findings.md` |
| `GfxDevice_InitHardware.cpp` | 0x18C0DEA0, the hardware init ("GFX ENGINE: Begin hardware init."): texture surfaces, the two triangle renderers (`opengl\hardware\TriangleRenderer`, where the original has Direct3D devices), the object cache |
| `landscape\VertexBuffer.cpp`, `landscape\VertexTemplates.cpp` | the vertex buffer 0x18C2BA60, the texture coordinate templates 0x18C27780 and the slot reset 0x18C27890 |
| `delta\` | the landscape delta draw (0x18C25610), namespace `engine::gfxengine::delta`: `DeltaBody`, one file per address range; it redraws the cells with bit 0x40 of byte 3 set, in the row range [0x18C39080, 0x18C39084] |
| `camera\` | the camera window draw (0x18C2C240), namespace `engine::gfxengine::camera`: `CameraDraw` and `CameraBody`, a copy of the landscape draw with its own globals and stack layout; it uses the landscape `TextureBatch`, `TileTriple` and `SoftwareTriangle` |
| `GfxSurface.hpp`, `GfxSurfaceNonNt4.*`, `GfxSurfaceNt4.*` | the abstract surface class and its two wrappers around the DirectDraw surface (virtual methods in the slot order of the original vtables 0x18C33214 and 0x18C331C0; the second name is a guess) |
| `GfxCacheManager.*`, `GfxRecordTable.*`, `GfxGlobalSetters.*` | the cache manager's entry and lock methods, the 16-byte record list at 0x18C60F28, and small global setters (the last two names are guesses) |
| `objectdraw\` | the seven software object draws (0x18C160A0, 0x18C1D060, 0x18C1EF70, 0x18C17350, 0x18C1E790, 0x18C22550, 0x18C16B70; slots 0..6, namespace `engine::gfxengine::objectdraw`, `ObjectDrawSlot<n>`, names are guesses); the seven hardware draws (`ObjectDrawHardwareSlot<n>`); the helpers (`ObjectDrawHardwareCachedPicture`, `ObjectDrawHardwareBlit`, `ObjectDrawCacheEntry`) |
| `docs\InitEngine-chain.md` | the call chain from `DDRAW!DirectDrawCreate` to `IGfxEngine::InitEngine`: both routes, every function on them, the stack conventions, what is verified and what is not |
| `docs\InitEngine-chain.asm.txt` | the full annotated disassembly of those functions (`tools\disasm.py`, string and IAT annotations) |
| `tools\gfxchain.py` | the call-graph search: `python -I tools\gfxchain.py <GfxEngine.dll> InitEngine 0x18c2fedc --dump` |

## How the program reaches the engine

The game calls `engine::IGfxEngine` (`engine\IGfxEngine.hpp`); `IGfxEngine.cpp` forwards to `RebuiltGfxEngine`, whose
object the game allocates and `IGfxEngine::Construct` constructs. `GfxStaticInit::RunOnce`, called before that, does what
loading the DLL did: it fills the functions of `GfxImports` and runs the static initializers. The DLL's `DllMain` only
stored its module handle, which nothing read, and its two `atexit` functions were empty.

`GfxResources` reads the cursors and bitmaps with `PeResourceFile`; the file is never loaded as a module.

Checks: the `GFX ENGINE:` lines of `Log\TraceNNN.txt`, seed traces and `tools\test\random-map.ps1`.

## Comparing the object draws

The in-game comparisons against the original (`S4REBUILD_DRAWDIFF`, `HELPERDIFF`, `OBJDIFF`) were removed with their
`*Shadow` files: the original code cannot run any more since the engine's variables moved to C++. The last state with
them is the git tag `gfxengine-vars-in-dll`. The runs named below were made with them.

## Open

- Object draws: 0x18C22550 (slot 5) draws the building-spot markers, so plain map runs never call it. The placement
  test (`tools\test\selection.ps1`) runs it: 758 calls, no mismatches, when the since-removed `S4REBUILD_DRAWDIFF` and `S4REBUILD_DRAWDIFF_SLOT` switches compared it. In 0x18C1EF70 only the unscaled main draw was
  seen running; in 0x18C17350 the shade scale, the first record, the mode 0xFFFF and scaled modes, the groups of
  info+0x220 and info+0x68, the fallback to the info+0x58 record when info+0 is empty, the second draw and the queue write of entry 20 did not run. These are checked by reading
  the listing only.
- Hardware object draws: compared without mismatches on the maps 1,1, 2,1, 3,1 and 2-building-test. Slot 5
  (0x18C0AB30) is compared by the placement test as above (10709 calls, 6614 helper calls, no mismatches). Slot 2
  (0x18C0A3E0) made few helper calls; which of their branches ran was not
  counted.
- Hardware helpers: compared without mismatches on the same maps with zooming. A run count of 0 in a picture stream
  writes nothing in the ports, where the original's loop would run on through memory.
- `DrawObjects` (0x18C11BB0) is rebuilt in `drawobjects/` (`DrawObjects`). Its pieces: `Setup`, `Ground`,
  `CellObjects`, `Lists`, `Fill` and `Finish` (`Pieces.hpp`), sharing the stack slots of the original in `Frame`.
  Compared with `S4REBUILD_OBJDIFF`: No mismatches on software and hardware runs.
- Not reached by any run, checked against the listing only: the hardware loops of the three groups in `Fill` (the queues
  were empty in every hardware frame), queue C altogether, the software pixel copies and the byte-size (-2) entries of
  `Lists`, the edge-of-map checks of `Ground` and its early return for flag 0x40, the variant -1 and unknown-variant
  draws and the out-of-range kind of `CellObjects`, and in `Finish` the end of the icon list (0xFF), the clamps of the
  selection rectangle and, in hardware mode, its surface lock and unlock. `Fill.cpp` is still one statement per instruction: every instruction of
  0x18C13FF5..0x18C15753 is present in order, with the same constants, registers and jumps (compared by script).
  To do: merge its three groups and replace the emulated registers and flags with plain C++.
- The delta draw calls the rebuilt software rasteriser directly; 0x18C2E8CB itself has no function of its own.
- The hardware object branches of `InitHardware` have not run in the counted runs (`ObjectHardware = 0` there). The hardware object draws above come from other runs, so check which setting they used.

- The routes in the chain doc are named by what the code does: route 1 (`IsSoftwareRenderingAvailable`) is a capability
  probe that runs only when `mmx` is set; route 2 (`InitEngine` through `InitRenderObject`) is the real init. The choice
  between the common init 0x18C0C5C0 and the helper 0x18C0D140 depends on `isNT4`, which the trace of a normal run shows
  (the "Begin common init" line appears in the logs of this machine).
- The HRESULT error report 0x18C0FC80 is a bare `ret` in this DLL. The heap functions are msvcrt's, as they were for
  the DLL, and `DirectDrawCreate` is the program's backend (`GfxImports`).
- The hardware probe (0x18C01000, with its callback 0x18C01F20) is gone: it asked DirectDraw, which is the program's own
  now. Hardware rendering is taken as available; `SoftwareOnlyQuirk` draws in software on OpenGL drivers that cannot.
- `GfxCacheManager::AddRecord` (0x18C03DF0) was compared with the original, vertex buffer and result, on hardware
  runs without mismatches. No run passes it a fraction, so its strip path was compared with fraction values forced by
  the temporary harness.
