# Landscape draw (GfxEngine.dll 0x18C230F0): findings

Branch `gfxengine-landscape`. Not pushed. Status: the draw is ported and hooked; the frame is **not** pixel-equal to the
original. Two visible defects are open: unwritten pixels (cyan streaks, dark dots) and black seams.

## 1. Port state

- Ported: prologue and view setup (`GfxLandscapeDraw.cpp`), the top function (`GfxLandscapeDrawTop.cpp`), the body from
  0x18C23568 (`GfxLandscapeBody.cpp`), the range blocks A, B, C1, C2, C3 (`GfxLandscapeRange*.cpp`), the helpers
  (`GfxLandscapeTile278C0.cpp`, `GfxLandscapeTile27AE0.cpp`, `GfxLandscapeTileBE80.cpp`,
  `GfxLandscapeTriangleE8CB.cpp`), and a dispatcher (`GfxLandscapeRun.cpp`) that runs one block at a time and follows the
  returned address (no recursion).
- Hook: `0x18C230F0` in `GfxEngineHooks.cpp` (`HookLandscapeDraw`), 5 bytes `81 EC F0 00 00` from pefile.
  Skippable with `S4REBUILD_SKIP=LandscapeDraw`.
- Unported jump targets found and fixed this session: a range-B label at 0x18C241F9; cases for 0x18C23C28 (A),
  0x18C24C2B, 0x18C24D43, 0x18C24FEA, 0x18C24FEE, 0x18C25300, 0x18C2549A (C3); labels for 0x18C24337, 0x18C24603 (C1);
  0x18C24944, 0x18C2494B (C2). Before these fixes the draw returned `false` and the frame was black.
- Recursion fixed: the body used to call itself per column (stack overflow); it now returns the next address.
- Infinite loop fixed: the body's entry switch lacked 0x18C23765.

## 2. Symbol names (applied)

| Address | Name | Evidence |
| --- | --- | --- |
| 0x18C38FC8 | `RenderConfig()` (`SGfxRenderConfiguration`) | struct layout in `IGfxEngine.hpp` |
| 0x18C38FCC bit 0 | `LandscapeHwBit()` = `flags & GFX_CFG_LANDSCAPE_HW` | the draw's Direct3D dispatch |
| 0x18C38FD8 / FDC | `RenderConfig().width` / `.height` | struct +0x10 / +0x14, defaults 640 x 480 |
| 0x18C38FE0 / FE4 | `RenderConfig().x` / `.y` | struct +0x18 / +0x1C (blit origin) |
| 0x18C39008 | `LayerMapSize()` | export `SetGfxLayerAccess` (0x18C05020) writes it |
| 0x18C3900C | `LayerCells()` | same export; the game's `Landscape::Bytes()` |
| 0x18C3906B | `LayerFullRedraw()` | same export sets it; the draw reads it |
| 0x18C664F4 | `GfxDevice::Current()` | existing name |
| 0x18C3A72C / 30 / 34 / 38 | `GridMode()` / `GridFlags()` / `GridWidth()` / `GridHeight()` | existing names (grid setter) |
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

- `tools\checkrets.py`: 3491 hooks, 0 mismatches.
- Seed trace romans1, landscape hook skipped (`seedrun.ps1 -Mission romans1 -Skip LandscapeDraw`): 11 of 11 lines
  identical on the last runs (one run compared 10 of 11 because of timing).
- Renames are behaviour-neutral by construction (same bytes read); the seed trace agrees.
- Commits on `gfxengine-landscape`: `2855d004` (port WIP, hook), `9cf2e349` (render config names), `62fbf9cd` (layer
  names), `8fdeb52d` (device and grid accessors), `9eac5ed5` (other files' names), `9e4e7bd5` (DirectX headers and typed
  fields), `ce508095` (GfxRenderTarget).

## 4. Visual defects

### 4a. Unwritten pixels (cyan streaks and dark dots), centre of the screen

- The streaks have exactly the back-buffer clear colour 90,255,255 (sky at (500,30) is the same).
- In a 150x150 centre square, about 33% of pixels differ from the no-hook frame.
- The gaps lie on the edge (488,314)-(500,303) of one triangle in the first draw's `DrawPrimitive` stream. The neighbouring
  triangle puts that corner at x=487. Both are captured in `scratchpad\dbg\`.
- Ruled out: the triangle routine `GfxLandscapeTriangleE8CB.cpp` matches the disassembly (entry, span rasteriser, edge
  setup, constants); the x87 control word (0x0C7F, truncation) does not change the vertices; the first draw's device
  calls and vertices are plausible.
- The first draw does not call the software triangle routine; it uses `DrawPrimitive` (TRIANGLELIST, FVF 0x1C4, 32-byte
  vertices, z 0.9, rhw 0.5). Six call sites: C1 (lines 302, 368), C3 (313, 365, 717, 847), Tile278C0:103, Tile27AE0:102.
- Not yet explained. The original's stream for the same frame was never compared at this site.

### 4b. Black seams and dark spots

- Horizontal period 192 px, confirmed by the dark-only pixels (dark in the hooked frame, not in the no-hook frame): peaks
  at x = 308, 500, 692, 884 (8 columns x 24 px). `0x18C3A508` = 24.0 is the cell width; `0x18C3396C` = 0.125 is the
  per-column step, applied to `|column| & 7` (`Mod8Fixup`).
- The port's column-block code matches the original listing line for line (0x18C2389E..0x18C2392B), including the
  `and 0x80000007` fix-up, the 0.125 step, the 0x18C33970 half-step and the `cl` branch.
- Vertical period about 22 px: **not confirmed**. The row peaks are irregular in the measurement.
- Height profile: **ruled out** as the cause. The vertex y values match the original at every seam (e.g. x=500: y 292,
  303, 314, 323; x=320: y 303, 327), and the irregular y profile is the same in both streams.
- Texture coordinates: at x=500 the port's u differs from the original's (the original 1.001953 / 0.000000 / 0.001953,
  the port 0.125 / 0.126953 / 0.0625 at some vertices). In the affected triangles the port's (a,b,c) equals the original's
  (a-b, a, c-b). 1665 vertices differ in u overall. At x=308 they match.
- **Dropped vertices (the likely cause of the black seams):** in about 40 of 400 draw calls the port submits 3 or 6 fewer
  vertices than the original (first at call 12: 90 vs 84). The missing vertices all lie on seam columns x = 308, 500, 692,
  884, 1076, i.e. x ≡ 20 mod 24. Holes there show as black.
- Hairline cracks: about 570 vertices at x ≡ 8 mod 24 are 1 px lower in the port (200 -> 199, 320 -> 319).
- Texture addressing is not the cause: no code in GfxEngine.dll calls `SetRenderState` (vtable offset 0xA0), so both use
  the default wrap mode.

## 5. Open questions and next steps

1. Find the record-building branch that emits the vertices for columns x ≡ 20 mod 24 (in `GfxLandscapeRangeC1.cpp` and
   `GfxLandscapeRangeC3.cpp`), and compare it with the disassembly. This is the most likely source of both the dropped
   triangles and the u error at x = 500.
2. Explain the cyan streaks by comparing the original's vertex stream for the same triangle (edge 488,314-500,303). The
   stream-diff runs so far used call-site breakpoints and did not finish the vertex-level comparison of that triangle.
3. Confirm or drop the vertical 22 px period (use a cleaner row measurement; the first attempt failed with a script error).
4. Name the remaining globals (0x18C3906A, the object layer, the view values) once their readers are checked.

## 6. Test environment notes

- The seed trace and the visual checks use the map route `S4REBUILD_MAP=1,1` (`run.ps1 -KeepRunning`). `S4REBUILD_MAP` is
  a rebuild switch; the original ignores it, so the original needs `mission.ps1 -Original`.
- Two agents left the game or the config in an odd state during tests. `Config\GameSettings.cfg` was left changed at
  03:27 and needs a restore from `build\test\cfgbak_235928` (not done: outside the test scripts' window).
