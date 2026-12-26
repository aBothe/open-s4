# Known issues: details

The short list is in the README ("Known issues"). Bugs of the original game are in [BUGS.md](../BUGS.md); this file covers issues seen in the rebuilt game and their investigation.

## Pink water (not fixed)
With hardware landscape rendering (`LandscapeHardware = 1` in `Config\GameSettings.cfg`), water areas turn flat pink (RGB FF B6 FF) about 20 seconds into a mission, for example at the top of the start view of Romans mission 1. At the start of the mission the water is blue. The original code does the same (also with `S4REBUILD=0`), so the rebuild does not cause it. It was seen with the bundled DirectDraw wrapper (`ddraw.dll`, which the game needs; without it the game stops with "not able to initialize 3d rendering") on an AMD Radeon Vega 8.

Findings so far:
- With `LandscapeHardware = 0` (software landscape) the water is drawn correctly. Use this as a workaround.
- GfxEngine.dll logs "Available vid mem for cache is -21544584": the free texture memory (about 4 GB on current drivers) minus 0x118C30 is tested as a signed number at 0x18C0E6B4, so the texture cache for the hardware landscape is not created. Making this test unsigned did not remove the pink, so it is not the (only) cause.
- Probably the animated water texture pages are not uploaded correctly to the hardware renderer; not checked further.

## Slow menu after a mission (not fixed, not checked against the original)
After a mission has been left through Extras, Beenden and the end statistic, each frame of the main menu takes about 320 ms (19 frames, average 323 ms; at launch 3.3 ms per frame, 194 frames). The menu frames are drawn by the same GfxEngine call (`RenderFrame`) that draws the mission map, which takes about 410 ms per frame during a mission.

Hypothesis: the map layers set in `CStateGame::SetupMapLayers` (`SetGfxLayerAccess`, `SetObjectLayerAccess`, the minimap and icon callbacks) are still active after the mission, so the menu draws the map each frame. The original code calls `SetGfxLayerAccess` only in `SetupMapLayers` and nowhere clears it.

Not tested: the correct arguments to clear the layers on game end, and whether the original build is slow in the same way.

## Sawmill disappears (open, not reproduced)
After some time in a game the sawmill vanishes, leaving only the grass-less ground site. Suspects: the object-code commits 93fd5bd (per-cell object lists), 96df94a (LoadObjectByKind), 0339c15 (ReleaseObjectTasks) and 601fadd (ReleaseTaskLists). Not suspected: the hook listing (the assumed-unused flag only marks entries; the trap only logs) and the release and callback changes 30d8354, 8e2eead and aa7a806, which call the functions the hooks already jumped to. To reproduce: run a mission (romans1 or a sawmill map) with the current build, then bisect the object commits.

## Building-spot markers are slow on large maps (mostly fixed)
The measurements below were taken before the fix at the end of this section, unless they say otherwise; only the worst case was measured again after it.

Reported by the user for the original game: the frame rate drops severely on large maps when the markers are shown. Measured with the rebuild on 2026-12-26 on a map with about 360 settlers in view (hardware mode, 1280x1024, AMD Vega 8, about 1500 markers in the main view): drawing a frame takes 16 ms without markers and about 40 ms with them, of which the object pass is 13 ms and about 35 ms. The simulation takes under 1 ms per tick, so drawing is the cost, not the tick. The one exception is the first scan after a building is selected (about 400 ms of logic time spread over 2 s, worst tick 31 ms). The game kept its pace of 14 ticks per second (71 ms per tick) with no skipped frames; higher game speeds were not tried.

Split measured later the same day, with temporary timers, on the same map. Draw time is the average per frame of `DrawGame`; the frame budget at normal speed is 71 ms.

| Screen, mode, view | Draw without markers | Draw with markers | Frames per second with markers |
| --- | --- | --- | --- |
| 1280x1024 hardware | 16 ms | 41 ms | 14 (full pace) |
| 1280x1024 hardware, zoomed out | 27 ms | 75 ms | 12 |
| 1920x1080 hardware | 23 ms | 56 ms | 14 |
| 1920x1080 hardware, zoomed out | 39 ms | 108 ms | 8 |
| 1280x1024 software | 8 ms | 12 ms | 14 |
| 1920x1080 software | 12 ms | 19 ms | 14 |

1920x1080 was mode 2 resized with a test switch (since replaced by mode 4 with `WindowWidth`/`WindowHeight`). Scrolling adds 1 to 2 ms. The simulation took at most 1.1 ms per tick in all runs; with 10 ms ticks (`S4REBUILD_TICKMS=10`, 1280x1024 hardware) it held 100 ticks per second and the frame rate fell to 20 with markers.

The cost is mostly in hardware mode, in `GfxRecordTable::Flush`: every queued sprite ends in one `TriangleRenderer::Draw` call, which binds the target, sets the projection, texture and array state, draws and unbinds. Flush time divided by the number of sprites is 12 to 18 microseconds; this includes the texture uploads made during a flush, which were not timed apart. At 1280x1024 the markers add about 1600 sprites per frame and 21 ms to `GfxRecordTable::Flush`. The main cost is the draw call per sprite (timed below); collecting consecutive records with the same texture and filter into one call is a candidate fix (not tried). A flush happens about 9 times per frame at 1280x1024 and 16 times at 1920x1080, at about 200 sprites each, below the table's 1248, so something else starts most flushes (inferred: a full texture atlas). `S4R_GfxIconGet` (0x402F30) walks its sorted row list from the start on every call, about 0.9 to 1.8 million list steps per frame; that costs 2 to 4 ms (about 5 ms at 100 ticks per second, where the lists grow longer).

Draw calls and texture uploads timed apart, worst case only (1920x1080 hardware, zoomed out, markers shown: 113 ms per frame, 6705 `TriangleRenderer::Draw` calls):

| Part of the draw calls (CPU time per frame) | ms |
| --- | --- |
| all `TriangleRenderer::Draw` calls | 94 |
| of which the unbind of the framebuffer after the draw | 46 |
| of which `glDrawArrays` | 28 |
| of which state setup (the rest) | 12 |
| of which binding the texture, including the atlas uploads (3.7 ms, 36 uploads, 9 Mpixel) | 5 |
| of which binding the target | 4 |

Uploads are a small part: without the re-uploads during draws a frame still took 106 ms. Without `glDrawArrays` it took 33 ms. With only the unbind left out (and framebuffer 0 bound in `GlPresenter` before it draws) it took 52 ms, the game ran at full pace again and the screenshot looked like the normal one. So most of the cost is that each sprite's draw is submitted on its own, forced by the unbind (inferred). Fixed (2026-12-26): `TriangleRenderer::Draw` leaves its target bound and `GlPresenter::Show` binds the window again. The worst case now draws in 47 ms per frame at full pace (timer around `DrawGame` only). Checked in hardware mode with menus, a mission, the panel walk, save and load, a random map, the dark test and an intro video, and one mission in software mode: no access violations, screenshots look right. Still open: batching the draws, and the marker list walk.

Markers appearing late, above all at the top right (reported by the user, fixed 2026-12-26): the scan window missed parts of the screen (BUGS.md 265) and was filled over four ticks; the scan of the whole map is gone too (docs/rebuild-differences.md, "Building site markers"). Fixed (2026-12-26): at the map edge some screen points come back as cell 0, 0 (BUGS.md 266), and the box then reached across the map, up to about 75 ms for one scan; those points are now left out.

## Fixed: building-spot markers disappeared
After a building was selected, the markers vanished a batch at a time. `CInputProcessor::ScanBuildingSites` (0x4AFE90) computed the marker value from the low byte of `this`, where the original uses a local set to 0x0A (0x4A for one building kind). The rescans put these wrong values in front of the right ones, and a value without a picture draws nothing. The values are now named in `game/BuildSpotIcon.hpp`.

## Save and load (open)
`savetest.ps1 -Name rt2` on romans1 wrote a save; the script then printed "TIMEOUT waiting for 'starting the game'", a wait marker that did not appear. The save itself was made, and the wait is not yet checked against the script. `loadtest.ps1 -Save rt2` loaded it: "loading save 'S4RLoadTest'", "the state for the loaded game is pushed", normal exit, no fatal exception. The loaded game screenshot shows a correct mission. Open: the "file could not be loaded: Gfx\9.p24" line appears in the load log and is not yet compared with the original.

One truncated quick save (2026-12-23, open): in one of 34 `savetest.ps1` runs on the build with 4323 hooks, the save was 374204 bytes instead of about 415000, ended in the middle of the data, and loading it gave "loading failed: invalid map exception". The file timestamps (inferred: the line was cut from the output) point to the game hanging during the save and being killed by `Stop-Game` after 20 s, which also explains why `QuickSave.exe` was still locked. The other 33 runs saved and closed normally, 20 of them in a loop that would have left a hung game running for a debugger. Cause unknown; not tried against the original or the previous build. If it recurs, capture thread stacks with the `s4-debug` skill before the game is killed.

## Fixed: crash on a random map (tile links)
A random map (512x512, `tools\test\random-map.ps1`) crashed the game with an access violation at 0x0051EE3E, about one second after the start, and once at 0x005210B3 (the code before `CTiling::RelabelSector`). The cause was the rebuilt `game::map::TileLinks::AddWord` (0x51F100): when the list was full it allocated `count` entries and then appended one more, so the write went past the block. The original allocates `count + 1`. With the fix, 4 random maps and 1 romans1 mission ran without a fatal exception. The crash at 0x005210B3 was seen only before the fix and was not logged with its timing, so it is assumed to have the same cause.

## Frame time in a mission
The slow frames seen with Windows DirectDraw (about 350 ms in a Romans 1 mission) are gone with the rebuild's own DirectDraw on OpenGL. Measured on 2026-12-26 (Romans 1, 1280x1024, AMD Vega 8, about 15 s per mode): a frame was shown every 55 to 73 ms in both modes, probably the game's pace rather than the cost of drawing (inferred: the interval is the same in both modes and far above the measured costs). Per frame, the uploads, copies and blits of the backend took at most 4 ms in hardware mode and 2 ms in software mode, and the buffer swap (with the vsync wait) 8 to 12 ms. The runs included a building tooltip and the statistics panel. No surface was read back from the GPU. The triangle drawing of the hardware path and the engine's own software drawing were not timed. In hardware mode about 1 ms per frame goes to drawing the same keyed sources again; a texture cache would save at most that.

Large crowds (6-big.map, 1920x1080, same machine): drawing took about 36 ms a frame, mostly decoding and uploading sprites again after every flush of the 96-entry cache; batching the draws alone did not help. With the sprite atlas (rebuild-differences.md) it takes about 9 ms (22 ms when forced to wait for the GPU with `glFinish`), and with mouse input the frame rate rose from the tick rate of 14 to about 54 a second.
