# Known issues: details

The short list is in the README ("Known issues"). Bugs of the original game are in [BUGS.md](../BUGS.md); this file covers issues seen in the rebuilt game and their investigation.

## Pink water (not fixed)
With hardware landscape rendering (`LandscapeHardware = 1` in `Config\GameSettings.cfg`), water areas turn flat pink (RGB FF B6 FF) about 20 seconds into a mission, for example at the top of the start view of Romans mission 1. At the start of the mission the water is blue. The original code does the same (also with `S4REBUILD=0`), so the rebuild does not cause it. It was seen with the bundled DirectDraw wrapper (`ddraw.dll`, which the game needs; without it the game stops with "not able to initialize 3d rendering") on an AMD Radeon Vega 8.

Findings so far:
- With `LandscapeHardware = 0` (software landscape) the water is drawn correctly. Use this as a workaround.
- GfxEngine.dll logs "Available vid mem for cache is -21544584": the free texture memory (about 4 GB on current drivers) minus 0x118C30 is tested as a signed number at 0x18C0E6B4, so the texture cache for the hardware landscape is not created. Making this test unsigned did not remove the pink, so it is not the (only) cause.
- Probably the animated water texture pages are not uploaded correctly through the D3D7 emulation; not checked further.

## Slow menu after a mission (not fixed, not checked against the original)
After a mission has been left through Extras, Beenden and the end statistic, each frame of the main menu takes about 320 ms (19 frames, average 323 ms; at launch 3.3 ms per frame, 194 frames). The menu frames are drawn by the same GfxEngine call (`RenderFrame`) that draws the mission map, which takes about 410 ms per frame during a mission.

Hypothesis: the map layers set in `CStateGame::SetupMapLayers` (`SetGfxLayerAccess`, `SetObjectLayerAccess`, the minimap and icon callbacks) are still active after the mission, so the menu draws the map each frame. The original code calls `SetGfxLayerAccess` only in `SetupMapLayers` and nowhere clears it.

Not tested: the correct arguments to clear the layers on game end, and whether the original build is slow in the same way.

## Sawmill disappears (open, not reproduced)
After some time in a game the sawmill vanishes, leaving only the grass-less ground site. Suspects: the object-code commits 93fd5bd (per-cell object lists), 96df94a (LoadObjectByKind), 0339c15 (ReleaseObjectTasks) and 601fadd (ReleaseTaskLists). Not suspected: the hook listing (the assumed-unused flag only marks entries; the trap only logs) and the release and callback changes 30d8354, 8e2eead and aa7a806, which call the functions the hooks already jumped to. To reproduce: run a mission (romans1 or a sawmill map) with the current build, then bisect the object commits.

## Building-spot markers are slow on large maps (open, to optimise later)
Reported by the user for the original game: the frame rate drops severely on large maps when the markers are about to be shown. Not measured here yet, so the cause is open. The markers are drawn per cell by object draw slot 5 (software 0x18C22550, hardware 0x18C0AB30), and `DrawObjects` asks the game for each cell's icon through `S4R_GfxIconGet` (0x402F30), which walks its sorted list from the start on every call. That walk is a candidate, as are the game's computation of the markers and the drawing itself.

## Save and load (open)
`savetest.ps1 -Name rt2` on romans1 wrote a save; the script then printed "TIMEOUT waiting for 'starting the game'", a wait marker that did not appear. The save itself was made, and the wait is not yet checked against the script. `loadtest.ps1 -Save rt2` loaded it: "loading save 'S4RLoadTest'", "the state for the loaded game is pushed", normal exit, no fatal exception. The loaded game screenshot shows a correct mission. Open: the "file could not be loaded: Gfx\9.p24" line appears in the load log and is not yet compared with the original.

One truncated quick save (2026-12-23, open): in one of 34 `savetest.ps1` runs on the build with 4323 hooks, the save was 374204 bytes instead of about 415000, ended in the middle of the data, and loading it gave "loading failed: invalid map exception". The file timestamps (inferred: the line was cut from the output) point to the game hanging during the save and being killed by `Stop-Game` after 20 s, which also explains why `QuickSave.exe` was still locked. The other 33 runs saved and closed normally, 20 of them in a loop that would have left a hung game running for a debugger. Cause unknown; not tried against the original or the previous build. If it recurs, capture thread stacks with the `s4-debug` skill before the game is killed.

## Fixed: crash on a random map (tile links)
A random map (512x512, `tools\test\random-map.ps1`) crashed the game with an access violation at 0x0051EE3E, about one second after the start, and once at 0x005210B3 (the code before `CTiling::RelabelSector`). The cause was the rebuilt `game::map::TileLinks::AddWord` (0x51F100): when the list was full it allocated `count` entries and then appended one more, so the write went past the block. The original allocates `count + 1`. With the fix, 4 random maps and 1 romans1 mission ran without a fatal exception. The crash at 0x005210B3 was seen only before the fix and was not logged with its timing, so it is assumed to have the same cause.

## Black bands with hardware landscape (worked around)
With `LandscapeHardware = 1`, Windows' Direct3D 7 layer can lose the first triangles of a full landscape draw, which leaves a black band at the top of the view (seen on the Romans 1 start view; the original shows it too). The rebuild waits for the render target every 100 draw calls (`landscape\TextureBatch.cpp`), which adds about 18 ms to a full draw there. See [rebuild-differences.md](rebuild-differences.md).

## Fixed for 2D offscreen surfaces: slow frames in a mission
Color-keyed blits from video-memory offscreen surfaces were the cause (`DDBLT_KEYSRC` from `OFFSCREENPLAIN | VIDEOMEMORY`). In `GfxSurfaceCreate.cpp` the 2D offscreen surfaces of the sizes these blits use are created in system memory; textures stay in video memory. A frame drops from about 350 ms to about 80 ms of blit time. Open: hover tooltips and the left menu still drop for keyed blits of sizes that are not in the list (296x98, 250x20).

### Fix
In `GfxSurfaceCreate.cpp` every 2D offscreen surface (not 3D, not flip, not texture) is created in system memory, even when the engine asks for video memory. Those surfaces are the sources of the color-keyed blits into the back buffer (`DDBLT_KEYSRC`), which are slow from video memory (about 0.9 µs per source pixel). Romans 1 tooltip, left menu and eyecatcher drops are gone and the picture is correct. Textures stay in video memory: moving them too drew the landscape and objects black.

### Before the fix
A frame of a Romans 1 mission takes about 410 ms in `CStateGame::DrawGame` (`RenderTime`). Measured (average of 30 frames each):
- the GfxEngine's own code is about 1% of the samples; about 75% of the time is in the system `ddraw.dll` and about 20% in `win32u.dll` (GDI), so the cost is in the DirectDraw path, not in the object drawing (the object draw calls take about 0.1 ms per frame);
- the GDI `BitBlt` is not called in `RenderFrame` (0 calls per frame);
- `LandscapeHardware = 0`: about 340 ms per frame (about 20% faster);
- `ForceBlit = 1`: about 391 ms per frame (no clear change);
- the game's `GfxEngine.dll` in the Exe folder differs from `GfxEngine orig.dll` only in one resolution entry at 0x18C1068E (1920x1080 instead of 1024x768). With the original DLL, a frame takes about 262 ms (49 frames). Measured at three resolutions (Romans 1, about 40 frames each): 1024x768 about 262 ms, 1280x1024 about 332 ms, 1920x1080 about 415 ms per frame. So the frame time is not proportional to the pixels: a straight line fits it with about 170 ms fixed per frame and about 119 ms per megapixel;
- the surfaces created with system memory (the surface creation at 0x18C04450 in GfxEngine.dll, which the rebuild implements in `engine/gfxengine/GfxSurfaceCreate.cpp` with the same behaviour): asking for video memory for them instead made the frame about 970 ms.

The wrapper `Exe\ddraw.dll` loads the system `ddraw.dll` (its `ddraw.log`), so the frame goes through DirectDraw's own emulation.

### Per-call timings
The shim in `tools\ddraw-timing` (1920x1080, Romans 1, windows of 30 frames, inclusive of wrapper and system ddraw): a frame of 320-390 ms has 290-360 ms inside ddraw calls, and almost all of that is `Blt` into the back buffer (7.6-8.8 calls per frame, 283-350 ms). `Lock`, `Unlock`, `GetDC`, `ReleaseDC` and `Flip` together take less than 8 ms per frame (the 349 `Lock` / `Unlock` pairs per frame on the 512x512 system-memory texture pages take 2.3 ms per frame in total).

The slow blits are the color-keyed ones (`DDBLT_KEYSRC`, flags 0x8000) from the video-memory offscreen surfaces (`ddsCaps` 0x4040: `OFFSCREENPLAIN | VIDEOMEMORY`, 16-bit 565) into the back buffer: per call 124 ms for 400x400, 49 ms for 281x210, 36 ms for 240x160 and 31 ms for 1071x98. The square sources fit about 0.75 µs per source pixel plus about 8 ms fixed, but the 1071x98 strip takes only about 0.3 µs per pixel, so the cost is not simply per pixel. The unkeyed blit from the 1920x1080 3D-device surface takes about 11 ms per call, and the menu's unkeyed 800x600 blit to the same back buffer 3.6 ms.

Forcing system memory for all 2D offscreen surfaces cut the frame to about 80 ms, but the picture was wrong (landscape and objects missing). Only the seven source sizes of the keyed blits were then moved (400x400, 210x168, 210x256, 210x40, 281x210, 1071x98, 240x160): the frame is about 78 ms and the Romans 1 picture looks correct. This is kept as a rebuild difference (`IsKeyedSourceSize` in `GfxSurfaceCreate.cpp`, see [rebuild-differences.md](rebuild-differences.md)). 800x600 and 32x32 were also tested and left out, because the frame time did not change.

The rule matches by size, so a different surface of the same size would also move. The back buffer is created by the primary surface's flip chain (`ddsCaps` 0x2218, one back buffer) and its memory type is not visible from the creation flags.

The timing shim is in `tools\ddraw-timing`.
