# Slow frames in a mission: investigation and fix

Summary and status are in the README ("Known issue: slow frames in a mission"). This file keeps the measurements.

## Fix
In `GfxSurfaceCreate.cpp` every 2D offscreen surface (not 3D, not flip, not texture) is created in system memory, even when the engine asks for video memory. Those surfaces are the sources of the color-keyed blits into the back buffer (`DDBLT_KEYSRC`), which are slow from video memory (about 0.9 µs per source pixel). Romans 1 tooltip, left menu and eyecatcher drops are gone and the picture is correct. Textures stay in video memory: moving them too drew the landscape and objects black.

## Before the fix
A frame of a Romans 1 mission takes about 410 ms in `CStateGame::DrawGame` (`RenderTime`). Measured (average of 30 frames each):
- the GfxEngine's own code is about 1% of the samples; about 75% of the time is in the system `ddraw.dll` and about 20% in `win32u.dll` (GDI), so the cost is in the DirectDraw path, not in the object drawing (the object draw calls take about 0.1 ms per frame);
- the GDI `BitBlt` is not called in `RenderFrame` (0 calls per frame);
- `LandscapeHardware = 0`: about 340 ms per frame (about 20% faster);
- `ForceBlit = 1`: about 391 ms per frame (no clear change);
- the game's `GfxEngine.dll` in the Exe folder differs from `GfxEngine orig.dll` only in one resolution entry at 0x18C1068E (1920x1080 instead of 1024x768). With the original DLL, a frame takes about 262 ms (49 frames). Measured at three resolutions (Romans 1, about 40 frames each): 1024x768 about 262 ms, 1280x1024 about 332 ms, 1920x1080 about 415 ms per frame. So the frame time is not proportional to the pixels: a straight line fits it with about 170 ms fixed per frame and about 119 ms per megapixel;
- the surfaces created with system memory (the surface creation at 0x18C04450 in GfxEngine.dll, which the rebuild implements in `engine/gfxengine/GfxSurfaceCreate.cpp` with the same behaviour): asking for video memory for them instead made the frame about 970 ms.

The wrapper `Exe\ddraw.dll` loads the system `ddraw.dll` (its `ddraw.log`), so the frame goes through DirectDraw's own emulation.

## Per-call timings
The shim in `tools\ddraw-timing` (1920x1080, Romans 1, windows of 30 frames, inclusive of wrapper and system ddraw): a frame of 320-390 ms has 290-360 ms inside ddraw calls, and almost all of that is `Blt` into the back buffer (7.6-8.8 calls per frame, 283-350 ms). `Lock`, `Unlock`, `GetDC`, `ReleaseDC` and `Flip` together take less than 8 ms per frame (the 349 `Lock` / `Unlock` pairs per frame on the 512x512 system-memory texture pages take 2.3 ms per frame in total).

The slow blits are the color-keyed ones (`DDBLT_KEYSRC`, flags 0x8000) from the video-memory offscreen surfaces (`ddsCaps` 0x4040: `OFFSCREENPLAIN | VIDEOMEMORY`, 16-bit 565) into the back buffer: per call 124 ms for 400x400, 49 ms for 281x210, 36 ms for 240x160 and 31 ms for 1071x98. The square sources fit about 0.75 µs per source pixel plus about 8 ms fixed, but the 1071x98 strip takes only about 0.3 µs per pixel, so the cost is not simply per pixel. The unkeyed blit from the 1920x1080 3D-device surface takes about 11 ms per call, and the menu's unkeyed 800x600 blit to the same back buffer 3.6 ms.

Forcing system memory for all 2D offscreen surfaces cut the frame to about 80 ms, but the picture was wrong (landscape and objects missing). Only the seven source sizes of the keyed blits were then moved (400x400, 210x168, 210x256, 210x40, 281x210, 1071x98, 240x160): the frame is about 78 ms and the Romans 1 picture looks correct. This is kept as a rebuild difference (`IsKeyedSourceSize` in `GfxSurfaceCreate.cpp`, see [rebuild-differences.md](rebuild-differences.md)). 800x600 and 32x32 were also tested and left out, because the frame time did not change.

The rule matches by size, so a different surface of the same size would also move. The back buffer is created by the primary surface's flip chain (`ddsCaps` 0x2218, one back buffer) and its memory type is not visible from the creation flags.

The timing shim is in `tools\ddraw-timing`.
