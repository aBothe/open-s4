# Landscape draw (GfxEngine.dll 0x18C230F0): findings

Branch `gfxengine-landscape`. Status (2026-12-22): the draw is ported and hooked. The three faults behind the
visible artifacts are fixed (section 4); the first full-redraw frame of `0-hunt-test.map` and Romans 1 sends the same
triangles as the original (hardware path).

## 1. Port state

- Ported, in `landscape\` (namespace `engine::gfxengine::landscape`): `Draw` (`Draw.cpp`: prologue, view setup, top
  function), `Body` (the body from 0x18C23568, one `Body_*.cpp` per block method; `Body::Run` in `Body.cpp` runs one
  block at a time and follows the returned address), `TextureBatch` (0x18C278C0, 0x18C27AE0), `TileTriple`
  (0x18C2BE80), `SoftwareTriangle` (0x18C2E8CB) and `Grid` (0x18C2E89A). The blocks are still transliterations of the
  original: registers as locals, the stack as `BodyState::S`, gotos for the jumps.
- Hook (while the DLL was loaded; the table is gone): `0x18C230F0`, `HookLandscapeDraw`, 5 bytes `81 EC F0 00 00` from pefile.
  It was skippable with `S4REBUILD_SKIP=LandscapeDraw`.
- Unported jump targets found and fixed this session: a range-B label at 0x18C241F9; cases for 0x18C23C28 (A),
  0x18C24C2B, 0x18C24D43, 0x18C24FEA, 0x18C24FEE, 0x18C25300, 0x18C2549A (C3); labels for 0x18C24337, 0x18C24603 (C1);
  0x18C24944, 0x18C2494B (C2). Before these fixes the draw returned `false` and the frame was black.
- Recursion fixed: the body used to call itself per column (stack overflow); it now returns the next address.
- Infinite loop fixed: the body's entry switch lacked 0x18C23765.

## 2. Symbol names (applied)

| Address | Name | Evidence |
| --- | --- | --- |
| 0x18C38FC8 | `RenderConfig()` (`SGfxRenderConfiguration`) | struct layout in `IGfxEngine.hpp` |
| 0x18C38FCC bit 0 | `LandscapeHardwareActive()` = `flags & GFX_CFG_LANDSCAPE_HW` | the draw's Direct3D dispatch |
| 0x18C38FD8 / FDC | `RenderConfig().width` / `.height` | struct +0x10 / +0x14, defaults 640 x 480 |
| 0x18C38FE0 / FE4 | `RenderConfig().x` / `.y` | struct +0x18 / +0x1C (blit origin) |
| 0x18C39008 | `LayerMapSize()` | export `SetGfxLayerAccess` (0x18C05020) writes it |
| 0x18C3900C | `LayerCells()` | same export; the game's `Landscape::Bytes()` |
| 0x18C3906B | `LayerFullRedraw()` | same export sets it; the draw reads it |
| 0x18C664F4 | `GfxDevice::Current()` | existing name |
| 0x18C3A72C / 30 / 34 / 38 | `Grid::s_target` / `s_pitch` / `s_width` / `s_height` | moved into C++ (grid setter) |
| 0x18C40958 | `DirectDrawGlobal()` | existing name |

Not named (guesses or unknown): the view and scroll values 0x18C39008.. (partly named above), the clip origins
0x18C38FF0/FF4, the tile flags and counts, 0x18C3906A (set by the same export; readers not checked), the object layer
(0x18C39054, 0x18C39058, 0x18C7675C from `SetObjectLayerAccess` at 0x18C05090), the tables 0x18C33868, 0x18C76C18,
0x18C3398C.

Types (applied):
- `engine::directx::IDirectDraw7` (`directx/IDirectDraw7.hpp`) for `GfxDevice::dd`: slots 4, 8, 11, 20, 21 pinned.
- `engine::directx::IDirectDrawClipper` (`directx/IDirectDrawClipper.hpp`) for the clippers: slot 8 (SetHWnd).
- `engine::directx::IDirectDrawSurface7` (`directx/IDirectDrawSurface7.hpp`) for `surface10`, `surface14`: slot 2 (Release).
- `GfxSurface` (`gfxengine/GfxSurface.hpp`) for the eight surface wrappers. Slot names are guesses from the call sites.
  The wrapper holds the inner IDirectDrawSurface7 at +0x08.
- `GfxRenderTarget` (`gfxengine/GfxRenderTarget.hpp`), an invented type for `surface34` (+0x34). Slot 8 (EnumModes,
  thiscall) is called with the EnumDisplayModes arguments; slot 2 is Release. Its real interface is unknown.

## 3. Verification (all commits build; checkrets 0 mismatches each time)

- `tools\checkrets.py` (2026-12-22): 3491 hooks, 0 mismatches.
- Seed trace romans1, landscape hook skipped (`seedrun.ps1 -Skip LandscapeDraw`): 11 of 11 lines
  identical on the last runs (one run compared 10 of 11 because of timing).
- Renames are behaviour-neutral by construction (same bytes read); the seed trace agrees.
- Commits on `gfxengine-landscape`: `2855d004` (port WIP, hook), `9cf2e349` (render config names), `62fbf9cd` (layer
  names), `8fdeb52d` (device and grid accessors), `9eac5ed5` (other files' names), `9e4e7bd5` (DirectX headers and typed
  fields), `ce508095` (GfxRenderTarget).

## 4. Visual defects (fixed)

Found by recording the `DrawPrimitive` and `SetTexture` calls of the original and of the port for the same frame (a
temporary patch of the D3D device's vtable, slots 0x64 and 0x8C) and comparing the vertices. Each fix was also tested
alone; counts are from the hunt map (8975 triangles).

| Artifact | Cause | Fix |
| --- | --- | --- |
| hairline cracks: 3988 to 4228 vertices 1 px to the left | `colStart` / `rowStart` were `(W - arg2) >> 1`; `cdq` overwrites edx before the `sub`, so they are `W / 2` | `Draw.cpp` |
| wrong u (streaks), 480 original triangles missing and 240 extra in the port (no split at the texture wrap) | x87 order at 0x18C27A30: `fld A; fld B; fadd st(1)` leaves st0 = A + B, st1 = A | `TextureBatch_First.cpp` |
| black spikes every 192 px: diffuse 0x000000FF | byte loads went to the separate `al`/`cl`/`dl` variables, the sums read `eax`/`ecx`/`edx` | `Body_EmitSecondTriangle.cpp` |
| after scrolling: terrain offset from the buildings, smeared coasts | column halving at 0x18C237B7: `cdq; sub eax,edx; sar` is `ebx / 2`, the port subtracted 0x18CA11F4 | `Body_BeginColumn.cpp` |
| software mode: checkered grass, thin black lines (e.g. beside the hunt map's tower) | the threads run with MXCSR round toward zero; 0x18C2E8CB loads its own control word (nearest), the SSE port did not | `SoftwareTriangle.cpp` (`NearestRounding`) |

The black water and coast at the top of the Romans 1 start view is not from this draw: it appears at random in the
untouched original too.

## 5. Open questions and next steps

1. Software path: 4000 triangles of the hunt map compared call by call (pixels and vertices) and the first frame's
   screenshot are equal to the original. A port of a routine that loads its own FPU control word must set MXCSR too.
2. Scrolling on the hardware path: the recorded frames that both runs share (3, of which 2 partial redraws) send the same
   triangles. Most scroll frames differ in timing between runs and were only checked by eye.
3. Check `Body_SelectFirstTexture.cpp` for the partial-register pattern (`al = ...` followed by a use of `eax`); no compared
   frame shows a fault there, but they may not reach all of its branches.
4. Name the remaining globals (0x18C3906A, the object layer, the view values) once their readers are checked.

## 6. Test environment notes

- The seed trace and the visual checks use the map route (`run.ps1 -KeepRunning -Map "Campaign\roman01.map"`). The map
  argument is a rebuild feature; the original ignores it, so the original needs `mission.ps1 -Original`.
- Two agents left the game or the config in an odd state during tests. `Config\GameSettings.cfg` was left changed at
  03:27 and needs a restore from `build\test\cfgbak_235928` (not done: outside the test scripts' window).
