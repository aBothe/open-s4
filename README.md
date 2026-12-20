# S4Rebuild: rebuilt code for S4_Main.exe

These are C++ rewrites of functions of *The Settlers IV* (S4_Main.exe V2.50.1516, timestamp 0x3F8BE5BB): startup and shutdown, the main menu, the configuration, the render setup (creating and configuring the graphics engine, switching between menus and game, the map callbacks of the renderer), the sound (sound effects, music playlists, speech, ambient sounds), the graphics and game settings files, BaseLib's file classes (CFile, CFileEx), the game tick with its camera, eco sector timer, player colours and statistics steps, writing a save game, the "Load Game" screens with the save list, and the single-player path from "Single Player" through a campaign mission (all three rows of "The Three Races" use the same code) and its statistics back to "Exit". Everything else stays original machine code. The C++ is compiled for the MSVC ABI, so the rebuilt classes use the original class names (from the RTTI) and the same layout and calling conventions as the game.

## Use
1. Run `build.cmd`. It needs `zig` on PATH, or the Python package `ziglang` (`pip install ziglang`). If only a Python without `ziglang` is on PATH, set the environment variable `PYTHON` to the python that has it (a virtual environment works). `build.cmd test` also compiles the tests
   in `main/test` (the test switches, `S4R_TESTS`, added per file); they run only with their environment variable set.
   Both builds share the objects of `main/src`, so switching between them recompiles only the test objects (about 10 s).
2. Copy `build\S4Rebuild.exe` and `build\S4Rebuild.dll` next to `S4_Main.exe`.
3. Start `S4Rebuild.exe`. Command-line arguments are passed on to the game.

The launcher starts the game suspended and loads `S4Rebuild.dll` into it. The DLL then redirects the original functions to the rebuilt ones. `S4_Main.exe` itself is never modified, and starting it directly runs the original code.

Setting the environment variable `S4REBUILD=0` installs nothing, so the original code runs. This is useful for comparing `Log\TraceNNN.txt` between the two.

Assumed-unused hooks: the entries of `kHooks` with `assumedUnused` set (`true` as last field, 607 of them) are the original functions that the static analysis of the callers found unused (no call, vtable or data reference in the original code). Each has a trampoline that logs `ASSUMED UNUSED HOOK CALLED` at its first call and counts the calls; the counts are logged at detach as `assumed unused hook called N times` and in the summary `assumed unused hooks: N in the table, M called in this run`. The rebuilt function still runs, and nothing is shown on screen. `S4REBUILD_TRAP=0` leaves the trampolines out. Each run is a statistic of its own path: a function not called in one run is not proven unused, and a called one is a hook that the analysis missed (its callers must be found, or the hook kept). A menu-start run called 3 of the 607 (the three `CAStar64` constructors).

Two more test switches (not part of the original): `S4REBUILD_SKIP=name,name` leaves out the hooks with these names (as in `kHooks`), so the original code runs for them only. `S4REBUILD_TRACESEED=N` logs the random seed, the random counter and checksums of two map layers, of the statistics object and of the player colours every N game ticks. The game is deterministic without input, so two runs of a mission, one with a group of hooks skipped and one without, must give the same lines. This is how `CLogic.cpp` and `CStateGame_Input.cpp` were checked, with the first mission of each race of "The Three Races" (Romans 1, Vikings 1, Mayans 1).

`S4REBUILD_MAP` starts a map at once, without the menus (`tools\test\seedrun.ps1 -Fast`). Two forms: `campaign,mission` (1-based, e.g. `1,1` for Romans 1) puts the Three Races briefing in place of the main menu, and its OK is sent from the briefing's first frame; a map file name (`AO_maya1`, looked up in `Map\Campaign`) loads that map directly (`StartMapFile`, the same code as the briefing's OK). Checked: Romans 1 fast start identical with the menu start (6 of 6 trace lines); `AO_maya1` fast start identical with the add-on's click route (Add On, Mayakampagne, 1. Mayamission, OK; 6 of 6 trace lines), and the same map on screen. Vikings 1 and Mayans 1 start their maps. `S4REBUILD_TICKMS=N` sets the milliseconds per game tick (the original uses 71 ms at normal speed). With 10 ms, a test mission runs about 58 ticks per second instead of about 14; the first 63 trace lines of the hunt map are identical to the default run. With 2 ms the speed is about the same (119 lines in 20 s), so the limit is the work per tick, not the timer. The menu states are not created in the fast paths, so use the menu start for final checks. The hunt test map is in `tools\test\maps\0-hunt-test.map` (a hunter's hut and forest, animals appear after about 20 s, a hunt by about 75 s): copy it to `Map\User` and start it with `S4REBUILD_MAP=Map\User\0-hunt-test.map`.

`S4REBUILD_MAP` also takes a path to a `.map` file. A drive path (`A:\...`) must lie inside the game folder; any other path is taken relative to the game folder. The trade test map is `Map\User\3-trade-pile-test.map` (copy it from `tools\test\maps\`).

`S4REBUILD_LOAD=<name>` loads the save `Save\<name>.exe` at startup, without the menus (`loadsave.ps1 -Save <name>`). The save is read in place, so it is not copied, changed or removed. Test saves are in `tools\test\savegames\`; a save written by a build before a save-format fix can fail to load and has to be saved again.

What the DLL does is logged to `S4Rebuild.log` next to it.

Testing shortcut: any single-player mission, and so every campaign (e.g. the Dark Tribe missions), can be won in the game with the chat cheats `!incubation2` and then `!win`. Chat opens with Enter: type the text, then Enter. The game then shows "Sie haben gewonnen!" and the quit confirmation (thumb at 58,437), and then the end statistic (orange button at 612,545). This reaches the next mission and the victory screen without playing the mission.

## Compatibility fix
The game ships `DbgHelp.dll` 5.0 from Windows 2000. Current AMD drivers import `MiniDumpWriteDump` from dbghelp, and when they get the old copy the game stops with an "entry point not found" dialog while the graphics engine starts. To avoid this, `S4Rebuild.dll` loads the system `dbghelp.dll` first. It does so even when `S4REBUILD=0` is set.

## Known issue: pink water (not fixed)
With hardware landscape rendering (`LandscapeHardware = 1` in `Config\GameSettings.cfg`), water areas turn flat pink (RGB FF B6 FF) about 20 seconds into a mission, for example at the top of the start view of Romans mission 1. At the start of the mission the water is blue. The original code does the same (also with `S4REBUILD=0`), so the rebuild does not cause it. It was seen with the bundled DirectDraw wrapper (`ddraw.dll`, which the game needs; without it the game stops with "not able to initialize 3d rendering") on an AMD Radeon Vega 8.

Findings so far:
- With `LandscapeHardware = 0` (software landscape) the water is drawn correctly. Use this as a workaround.
- GfxEngine.dll logs "Available vid mem for cache is -21544584": the free texture memory (about 4 GB on current drivers) minus 0x118C30 is tested as a signed number at 0x18C0E6B4, so the texture cache for the hardware landscape is not created. Making this test unsigned did not remove the pink, so it is not the (only) cause.
- Probably the animated water texture pages are not uploaded correctly through the D3D7 emulation; not checked further.

## Slow frames in a mission (fixed for 2D offscreen surfaces)
Fix: in `GfxSurfaceCreate.cpp` every 2D offscreen surface (not 3D, not flip, not texture) is created in system memory, even when the engine asks for video memory. Those surfaces are the sources of the color-keyed blits into the back buffer (`DDBLT_KEYSRC`), which are slow from video memory (about 0.9 µs per source pixel). Romans 1 tooltip, left menu and eyecatcher drops are gone and the picture is correct. Textures stay in video memory: moving them too drew the landscape and objects black.

Earlier investigation (the frame before the fix):

A frame of a Romans 1 mission takes about 410 ms in `CStateGame::DrawGame` (`RenderTime`). Measured (average of 30 frames each):
- the GfxEngine's own code is about 1% of the samples; about 75% of the time is in the system `ddraw.dll` and about 20% in `win32u.dll` (GDI), so the cost is in the DirectDraw path, not in the object drawing (the object draw calls take about 0.1 ms per frame);
- the GDI `BitBlt` is not called in `RenderFrame` (0 calls per frame);
- `LandscapeHardware = 0`: about 340 ms per frame (about 20% faster);
- `ForceBlit = 1`: about 391 ms per frame (no clear change);
- the game's `GfxEngine.dll` in the Exe folder differs from `GfxEngine orig.dll` only in one resolution entry at 0x18C1068E (1920x1080 instead of 1024x768). With the original DLL, a frame takes about 262 ms (49 frames). Measured at three resolutions (Romans 1, about 40 frames each): 1024x768 about 262 ms, 1280x1024 about 332 ms, 1920x1080 about 415 ms per frame. So the frame time is not proportional to the pixels: a straight line fits it with about 170 ms fixed per frame and about 119 ms per megapixel.
- the surfaces created with system memory (the surface creation at 0x18C04450 in GfxEngine.dll, which the rebuild now implements in `engine/gfxengine/GfxSurfaceCreate.cpp` with the same behaviour): asking for video memory for them instead made the frame about 970 ms.
The wrapper `Exe\ddraw.dll` loads the system `ddraw.dll` (its `ddraw.log`), so the frame goes through DirectDraw's own emulation.

Per call timings (the shim in `tools\ddraw-timing`, 1920x1080, Romans 1, windows of 30 frames, inclusive of wrapper and system ddraw): a frame of 320-390 ms has 290-360 ms inside ddraw calls, and almost all of that is `Blt` into the back buffer (7.6-8.8 calls per frame, 283-350 ms). `Lock`, `Unlock`, `GetDC`, `ReleaseDC` and `Flip` together take less than 8 ms per frame (the 349 `Lock` / `Unlock` pairs per frame on the 512x512 system-memory texture pages take 2.3 ms per frame in total). The slow blits are the color-keyed ones (`DDBLT_KEYSRC`, flags 0x8000) from the video-memory offscreen surfaces (`ddsCaps` 0x4040: `OFFSCREENPLAIN | VIDEOMEMORY`, 16-bit 565) into the back buffer: per call 124 ms for 400x400, 49 ms for 281x210, 36 ms for 240x160 and 31 ms for 1071x98. The square sources fit about 0.75 us per source pixel plus about 8 ms fixed, but the 1071x98 strip takes only about 0.3 us per pixel, so the cost is not simply per pixel. The unkeyed blit from the 1920x1080 3D-device surface takes about 11 ms per call, and the menu's unkeyed 800x600 blit to the same back buffer 3.6 ms. Forcing system memory for all 2D offscreen surfaces cut the frame to about 80 ms, but the picture was wrong (landscape and objects missing). Only the seven source sizes of the keyed blits were then moved (400x400, 210x168, 210x256, 210x40, 281x210, 1071x98, 240x160): the frame is about 78 ms and the Romans 1 picture looks correct. This is kept as a rebuild difference (`IsKeyedSourceSize` in `GfxSurfaceCreate.cpp`). 800x600 and 32x32 were also tested and left out, because the frame time did not change. The rule matches by size, so a different surface of the same size would also move. The back buffer is created by the primary surface's flip chain (`ddsCaps` 0x2218, one back buffer) and its memory type is not visible from the creation flags.

## Fixed: crash on a random map (tile links)
A random map (512x512, `tools\test\random-map.ps1`) crashed the game with an access violation at 0x0051EE3E, about one second after the start, and once at 0x005210B3 (the code before `CTiling::RelabelSector`). The cause was the rebuilt `game::map::TileLinks::AddWord` (0x51F100): when the list was full it allocated `count` entries and then appended one more, so the write went past the block. The original allocates `count + 1`. With the fix, 4 random maps and 1 romans1 mission ran without a fatal exception. The crash at 0x005210B3 was seen only before the fix and was not logged with its timing, so it is assumed to have the same cause.

## Save and load roundtrip (current build)
`savetest.ps1 -Name rt2` on romans1 wrote `build\test\rt2.exe` (415 KB). The script then printed "TIMEOUT waiting for 'starting the game'", a wait marker that did not appear; the save itself was made, and the wait is not yet checked against the script. `loadtest.ps1 -Save rt2` loaded it: "loading save 'S4RLoadTest'", "the state for the loaded game is pushed", normal exit, no fatal exception. The loaded game screenshot (`build\test\rt2load-game.png`) shows a correct mission. Open: the "file could not be loaded: Gfx\9.p24" line appears in the load log and is not yet compared with the original.

## Known issue: slow menu after a mission (not fixed, not yet checked against the original)
After a mission has been left through Extras, Beenden and the end statistic, each frame of the main menu takes about 320 ms (19 frames, average 323 ms; at launch 3.3 ms per frame, 194 frames). The menu frames are drawn by the same GfxEngine call (`RenderFrame`) that draws the mission map, which takes about 410 ms per frame during a mission. Hypothesis: the map layers set in `CStateGame::SetupMapLayers` (`SetGfxLayerAccess`, `SetObjectLayerAccess`, the minimap and icon callbacks) are still active after the mission, so the menu draws the map each frame. The original code calls `SetGfxLayerAccess` only in `SetupMapLayers` and nowhere clears it. Not tested: the correct arguments to clear the layers on game end, and whether the original build is slow in the same way.

## Known game bug with an open cause (not reproduced)
After some time in a game the sawmill vanishes, leaving only the grass-less ground site. The suspects are the object-code commits 93fd5bd, 96df94a, 0339c15 and 601fadd; to reproduce, run a mission (romans1 or a sawmill map) and bisect those commits. Details in [docs/open-points.md](docs/open-points.md), section 5.3.

## Bugs and quirks of the original

The bugs and quirks found in the original, with the rebuild's handling of each, are listed in [BUGS.md](BUGS.md).

Coverage (how much of the original code is rebuilt, and the status of each RTTI class) is in [docs/open-points.md](docs/open-points.md) (section 0) and in the per-class table [docs/class-coverage.md](docs/class-coverage.md), generated by `tools\gen_class_coverage.py`.


Differences of the rebuild itself (not bugs of the original): the settings reader 0x4E69F0 keeps its success flag in a local instead of in the argument slot (bug 62); CFile builds its fopen mode text ("rb" ...) in a stack buffer instead of a `std::string`, so it makes one heap allocation less; the BaseLib file functions free their temporary strings before they throw instead of while unwinding. The surface creation (`GfxSurfaceCreate.cpp`) creates the 2D offscreen surfaces of the sizes 400x400, 210x168, 210x256, 210x40, 281x210, 1071x98 and 240x160 in system memory although the engine asks for video memory (not in the original). The frame of a Romans 1 mission drops from about 350 ms to about 80 ms of blit time, and the picture looks the same in the checked screenshot (the picture differs from the original only by unit animation). The rule matches by size, not by surface. The object registry's vector gets the allocator byte 0 (the original copies an unset stack byte into it, which the vector never reads). where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak. `catch(...)` blocks are emulated with SEH, which catches the same exceptions. `catch (CBBFileException&)` (CSoundManager.cpp, CGfxManager.cpp, CStateLoadGame.cpp) is emulated the same way with a test of the thrown type (`CATCH_TYPE_TRY`); it destroys the exception object before the catch body instead of after it. A catch body that reads the object (the loader, 0x4D5FC3: cause and file name of a `CBBFileException`) reads `frame.thrown`, a copy of the object's first 0x120 bytes that the handler makes before destroying it.

## Source files

Each source file documents itself in a Doxygen block at its top: `@file` names the file, `@brief` lists its classes, and `@details` gives the functions with their original addresses, the checks made, and what is not rebuilt. Use `doxygen` or an editor's Doxygen support to browse them. Every `.cpp` is named after the class it contains (`CEcoSector.cpp` has `CEcoSector`); a class has its own `.hpp` next to it. A large class is split as `<Class>_<Part>.cpp` (`CStateGame_Input.cpp`), a group of free functions that belongs to no class has a descriptive name (`SaveList.cpp`, `startup.cpp`). Small helper classes live in `util/`, the network session in `game/net/`. `build.cmd` compiles every `.cpp` under `main\src`.

Folders under `main\src`: `engine\` holds the engine DLL interfaces (`IEventEngine`, `IGfxEngine`, `IGuiEngine`, `ISoundEngine`), `io\` the files (`CFile`, `CFileEx`, `CFileSystem`), `config\` the config manager and variables, `resources\` the text, graphics and sound managers, `addons\` the extra CD add-on, `game\` the game classes and `game\states\` the game states. Map and coordinate types live in `game\map\`. The AI is split by responsibility: `game\ai\agents\` (`CAIAgent` and its subclasses, `CAIScheduler`, the squad structs), `game\ai\darktribe\` (the dark tribe agents, `CAIDarkTribe`, `CAIShaman`) and `game\ai\taskforce\`; the owners, the player and sector AIs and the map helpers stay in `game\ai\`. Headers include each other by their path from `src`. `msvc6.h` and `msvc6_*.{h,cpp}` hold the MSVC6 ABI glue, `dllmain.cpp` the hook table, `launcher\launcher.cpp` builds `S4Rebuild.exe`.

`tools\` holds the analysis helpers (Python, Ghidra headless scripts, `checkrets.py`) and `tools\test\` the PowerShell test scripts; the rules for both are in `.claude\skills\s4-rebuild\SKILL.md`.

## Packed format
The packed records of game.lib and gfx.lib (flag bit 0 of the library record) and the save-file chunks use one custom
compressor. It is not DEFLATE (raw and zlib both fail on the records), and the archive key does not apply to the
records (the decrypted bytes look random). Both sides are rebuilt:
- Encoder (`io/PackedEncoder.cpp`): a 64 KB window, a hash of five bytes with one candidate per hash, lazy matching,
  and blocks of 0x1000 symbols each with a header (the code lengths as unary deltas). Its state 0x5891C0 / 0x59F300 /
  0x59F390 / 0x589210, the block writer 0x59F410 (through the wrapper 0x5891F0), the literal and match emitters 0x5A0620
  / 0x5A06F0, the bit writer 0x5A0A00, the header 0x5A04F0, the code assignment 0x5A01F0 and the final flush 0x5A0A70.
  Checked against the original's compressor on 177 inputs (sizes 0 to 4000001 bytes, five kinds of data): all packed
  bytes equal (`build.cmd test`, `S4REBUILD_ENCTEST=1`, `S4REBUILD_SKIP=chunk pack`).
- Decoder (`io/PackedDecoder.cpp`): the object 0x589230 / 0x5A0C10 (window, counts, the 16 groups of bit count and
  first index, the sorted symbols, the bit buffer), the core 0x5A0CE0 (through the wrapper 0x589250, with its out-
  parameters: the remainders of the room and the input), the driver 0x59DD00 (the archive key first when the record is
  encrypted) and the object's destructor 0x589270. The record's checksum 0x59EA20 is the same CRC-16 as the chunk
  records (`S4R_RecordChecksum`). Checked against the original's decoder on 292 cases (`build.cmd test`,
  `S4REBUILD_DECTEST=1`, `S4REBUILD_SKIP=packed decode driver,packed decode core,packed decoder new,packed decoder
  delete`): round trips with and without the archive key, damaged and truncated records (the same result and the same
  bytes), and the wrapper's loop over the blocks of a 4000001-byte record. The save written by the original game
  loads in the rebuilt game through the rebuilt decoder (Romans 1).
- Still original: the per-file read of the archive 0x59DB70 (io/archive, it calls the driver). The shared tables (0x667260,
  0x667B60, 0x667BE0, 0x6675C8, 0x667E48 and 0x6676A8, 0x667760) are read from the binary.
- The writer side is rebuilt: the record writer 0x404AF0 (`S4R_CMapFile_WriteChunk`), its packing loop 0x404BE0
  (`S4R_PackedCompress`, which calls the rebuilt encoder), the worst-case size 0x5891E0, the record's encryption
  0x404C90 and checksum 0x404DA0. The chunk header is 0x405020 (32 bytes: "!!!!" and the name padded to 20
  characters, chunk 0xFA; it goes through the same record writer, packed when the file's flag is set).
Test plan (done): the encoder and decoder oracles above, then the save and load tests in the game (Romans 1 and
Vikings 1 with saves of both sides).

## License

This project is licensed under the GNU General Public License, version 3 (GPLv3). See [LICENSE](LICENSE).
