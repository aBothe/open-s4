# S4Rebuild: rebuilt code for S4_Main.exe

These are C++ rewrites of functions of *The Settlers IV* (S4_Main.exe V2.50.1516, timestamp 0x3F8BE5BB): startup and shutdown, the main menu, the configuration, the render setup (creating and configuring the graphics engine, switching between menus and game, the map callbacks of the renderer), the sound (sound effects, music playlists, speech, ambient sounds), and the single-player path from "Single Player" through a campaign mission (all three rows of "The Three Races" use the same code) and its statistics back to "Exit". Everything else stays original machine code. The C++ is compiled for the MSVC ABI, so the rebuilt classes use the original class names (from the RTTI) and the same layout and calling conventions as the game.

## Use
1. Run `build.cmd`. It needs `zig` on PATH, or the Python package `ziglang`.
2. Copy `build\S4Rebuild.exe` and `build\S4Rebuild.dll` next to `S4_Main.exe`.
3. Start `S4Rebuild.exe`. Command-line arguments are passed on to the game.

The launcher starts the game suspended and loads `S4Rebuild.dll` into it. The DLL then redirects the original functions to the rebuilt ones. `S4_Main.exe` itself is never modified, and starting it directly runs the original code.

Setting the environment variable `S4REBUILD=0` installs nothing, so the original code runs. This is useful for comparing `Log\TraceNNN.txt` between the two.

Two more test switches (not part of the original): `S4REBUILD_SKIP=name,name` leaves out the hooks with these names (as in `kHooks`), so the original code runs for them only. `S4REBUILD_TRACESEED=N` logs the random seed, the random counter and checksums of two map layers every N game ticks. The game is deterministic without input, so two runs of a mission, one with a group of hooks skipped and one without, must give the same lines. This is how `logic.cpp` and `gameinput.cpp` were checked, with the first mission of each race of "The Three Races" (Romans 1, Vikings 1, Mayans 1).

What the DLL does is logged to `S4Rebuild.log` next to it.

## Compatibility fix
The game ships `DbgHelp.dll` 5.0 from Windows 2000. Current AMD drivers import `MiniDumpWriteDump` from dbghelp, and when they get the old copy the game stops with an "entry point not found" dialog while the graphics engine starts. To avoid this, `S4Rebuild.dll` loads the system `dbghelp.dll` first. It does so even when `S4REBUILD=0` is set.

## Known issue: pink water (not fixed)
With hardware landscape rendering (`LandscapeHardware = 1` in `Config\GameSettings.cfg`), water areas turn flat pink (RGB FF B6 FF) about 20 seconds into a mission, for example at the top of the start view of Romans mission 1. At the start of the mission the water is blue. The original code does the same (also with `S4REBUILD=0`), so the rebuild does not cause it. It was seen with the bundled DirectDraw wrapper (`ddraw.dll`, which the game needs; without it the game stops with "not able to initialize 3d rendering") on an AMD Radeon Vega 8.

Findings so far:
- With `LandscapeHardware = 0` (software landscape) the water is drawn correctly. Use this as a workaround.
- GfxEngine.dll logs "Available vid mem for cache is -21544584": the free texture memory (about 4 GB on current drivers) minus 0x118C30 is tested as a signed number at 0x18C0E6B4, so the texture cache for the hardware landscape is not created. Making this test unsigned did not remove the pink, so it is not the (only) cause.
- Probably the animated water texture pages are not uploaded correctly through the D3D7 emulation; not checked further.

## Bugs and quirks of the original
Found while rebuilding. Unless noted, the rebuilt code **keeps** the behaviour so the game behaves exactly as before; the source marks each place with a comment. New findings are added here.

| # | where | finding | rebuild |
|---|---|---|---|
| 1 | ReadSettings 0x4E8490 (`config.cpp`) | After reading `MISCDATA1.TipsURL`, the "is it empty?" check tests the **manual** URL (`0x7B8E10`) instead of the tips URL (`0x7B8E50`), so a missing TipsURL is never reported. | kept |
| 2 | ReadSettings 0x4E8490 (`config.cpp`) | The trace messages for `ManualURL` and `TipsURL` say "Check 'Web.cfg'!", but both are read from `MiscData1.cfg`. Some messages name the member variable (`m_strNormURLenglish`) instead of the key. | kept |
| 3 | CountCommandLineArgs 0x5833C0 (`startup.cpp`) | After a run of spaces the first character of the next argument is skipped, so a quote at the start of an argument is not seen and the count can be wrong. | kept |
| 4 | DbgHelp.dll in the game folder | Version 5.0 from Windows 2000 lacks `MiniDumpWriteDump`; current graphics drivers bound to it fail with "entry point not found". | **fixed** (see Compatibility fix) |
| 5 | CGameStateHandler::Init 0x4EADF0 (`gamestate.cpp`) | Leftover network test code: `-nettest` and `-videoplay` are read, and the results are never used. | kept (harmless) |
| 6 | 0x4EBF10 | Dead function (no callers): resets the config entries `Fullscreen`, `MusicEnabled` and `ShowVideos`. | not rebuilt |
| 7 | UpdateLobbyList 0x532E70 (`menustate.cpp`) | Builds an empty `std::string` through two temporaries and never uses it. | kept (harmless) |
| 8 | CStateBriefing, OK handler 0x4C1640 (`singleplayer.cpp`) | A campaign map that is not a campaign or release map is reported with a hard-coded English text, "Error reading Campaign Map File!", instead of one of the text table. | kept |
| 9 | CStateBriefing, OK handler 0x4C1640 (`singleplayer.cpp`) | When the campaign map is found but fails to load, the trace says "Campaign map '%s' not found!". | kept |
| 10 | dialog procedures 0x533DE0 (dialog 8) and 0x534570 (dialog 0xA) (`singleplayer.cpp`) | The hover sound is chosen by bit 16 of the third argument (`param`); dialogs 0, 7 and 0xD test the second (`ctrl`), as GuiEngine2 sets it. | kept |
| 11 | CStateEndStatistic::HandleEvent 0x4C40A0 (`singleplayer.cpp`) | Esc as event 0x0B sends command 0x5D, which no case of this state handles, so it does nothing (Esc as event 0x0D closes the screen). | kept |
| 12 | GetCampaignProgress 0x4E9470 (`singleplayer.cpp`) | Campaign 0 reads before the decrypted data, and 25 or higher reads past it. | kept |
| 13 | CStateBriefing constructor 0x4C1310 (`singleplayer.cpp`) | Tests campaign 4 separately before "campaign != 0", which already includes it (dead code). | kept |
| 14 | CStateGame::Run 0x4C54A0 (`ingame.cpp`) | When catching up ends, the frame is shown twice, and the next tick time is set to now + one tick and then gets another tick added, so the next tick comes one tick length late. Whether intended is unclear. | kept |
| 15 | CStateGame::HandleEvent 0x4C75F0, event 0x05 (`gameinput.cpp`) | Drag scrolling with the right button: when the cursor leaves the output area it is put back at (width/2, height/2) without ClientToScreen, so in a window it lands off the window centre (0x4C841A). | kept |
| 16 | CStateGame::HandleEvent, event 0x09 (`gameinput.cpp`) | A right click on the minimap sends the order and then returns false ("not handled"), so the state handler passes the event on as well (0x4C855A). | kept |
| 17 | CStateGame::HandleEvent, event 0x0E (`gameinput.cpp`) | The mouse wheel tests the shift flag but does the same in both branches (0x4C867D). | kept |
| 18 | CStateGame::HandleEvent, event 0x26 (`gameinput.cpp`) | Typing a chat line: a NULL string pointer is dereferenced (crash), an empty line is still sent, and the text is copied with strcpy into a fixed stack buffer with no length limit (0x4C8E40, 0x4C8FFF). | kept |
| 19 | CStateGame::HandleEvent, event 0xFA5 (`gameinput.cpp`) | Receiving a chat line: the wcstombs error check is made after adding 4 to the result, so it never matches (0x4C9D42). The "[team] name: " prefix is not NUL-terminated before strlen, so the limit for the text depended on stack contents (0x4C9D83). | the first kept; for the second the buffer is zeroed, giving the intended limit (the original's result was not deterministic) |
| 20 | CStateGame::HandleEvent, events 0x29 / 0xFA8 (`gameinput.cpp`) | Multiplayer quick save: the uppercased file extension is located at strlen(name) - 4, which is before the buffer for a map name shorter than 4 characters (0x4CA0D1). | kept |
| 21 | CSoundManager::PlaySoundFX 0x4F3680 (`sound.cpp`) | The random sample index is tested with `>` instead of `>=` against the number of samples (0x4F36F4), so an index equal to the count reads one entry past the sample table. | kept |
| 22 | CSoundManager::OpenSoundFiles 0x4F4690 (`sound.cpp`) | The `[SOUND_VOLUMES]` values are read once per sample (301) with the name of the sound id of the same number, so samples from 0x6D on all ask for the key "<INVALID>"; PlaySoundFX then indexes this table by sound id. It works only because the first 0x6D entries happen to line up. | kept |
| 23 | CSoundManager::OpenSoundFiles 0x4F4690 (`sound.cpp`) | `snd\0.sil` is read with its full size into a buffer of size & ~3 bytes (up to 3 bytes past the end). Neither `new CSoundManager` (0x4ECB50) nor `new CFileEx` for `snd\0.snd` is tested for NULL. | kept |
| 24 | CSoundManager::CalcPosition 0x4F4B20 (`sound.cpp`) | The volume of a sound at a map position multiplies in the sound volume twice (0x4F4C33), and PlaySoundFX applies it once more, so the SoundFX slider acts with its cube on these sounds. | kept |
| 25 | CSoundManager::LoadDirPlaylist 0x4F38D0, LoadRacePlaylists 0x4F3C80 (`sound.cpp`) | The search pattern is copied into a 260-byte stack buffer and the fallback path ("%s\%s") into a 256-byte one, both without a length check; an empty folder name reads the character before it. LoadDirPlaylist sets the current race to -1 and at once to -2 through StopMusic (dead store). | kept |
| 26 | 0x4F3660, 0x4F4520, 0x4F45C0, 0x4F4660, 0x4F4AE0 | Dead CSoundManager members (no calls or pointers): a looping GUI sound, a cross-fade, a fade-in, a fade and a pause. | not rebuilt |
| 27 | InitGfxEngine 0x4EC130 (`render.cpp`) | A wrong GfxEngine.dll interface version shows "Wrong version of gfx engine!" but returns success (0x4EC179) without creating the engine, so startup goes on with `g_pGfxEngine` = NULL and InitGfxManager then calls GetGfxMode on it. | kept |
| 28 | SetupRenderConfig 0x4EC270 (`render.cpp`) | Sets `GAMESETTINGS.Fullscreen` to 1 and saves it every time before reading it (0x4EC2AB), so a configured 0 is overwritten and the windowed code (window styles and sizes 0x4ED2B0, the fullscreen-to-window rebuild in 0x4ECC90) never runs. | kept |
| 29 | SetupRenderConfig 0x4EC270 (`render.cpp`) | Outside the menus the render size is taken from the window before the switch: changing the resolution in the game (F2) first asks GfxEngine for mode 1 with the old 1280 x 1024 (seen in the trace, identical in the original), a second request with 800 x 600 follows. | kept |
| 30 | InitGfxManager 0x4EC900, SetGuiGfxMode 0x4ECC90 (`render.cpp`) | CGfxManager's Init is called on the result of a failed `new` (NULL) as well; SetGuiGfxMode tests `g_pEventEngine` for NULL when it blocks input but not when it unblocks it (0x4ED1DD). | kept |
| 31 | CGfxManager::LoadGfx 0x5840F0 (`gfxmanager.cpp`) | Without memory mapping the file size is read through a NULL file object (every caller maps, so it never happens); a mapped file that cannot be opened leaves an image pointer loaded earlier in place and counts as success. | kept |
| 32 | CGfxManager::GetJobFrameCount 0x586160 (`gfxmanager.cpp`) | In the building files (10-19) the end of the last direction is computed as `gil.count + gil.data + 5` in bytes instead of entries, so the frame count of the last job of a file is wrong. | kept |
| 33 | CGfxManager::PutLandscapeObjects 0x587400 (`gfxmanager.cpp`) | `SetIndexWave14` gets the frame count of object 0x208 again (as `SetIndexWave13`) instead of 0x209, while the images are put for 0x209; the index ranges of waves 14-16 and the boundary stones are shifted when the two counts differ. | kept |
| 34 | CGfxManager::MapFile 0x586FA0, LoadFile 0x586B10 (`gfxmanager.cpp`) | `new CFileEx` is not tested for NULL; when opening throws, the file object leaks (MapFile), and a read that throws leaks the buffer (LoadFile). | kept |
| 35 | CGfxManager::LoadPalette 0x585530 (`gfxmanager.cpp`) | Always returns success, so a missing palette file is not an error. | kept |
| 36 | CGfxManager vtable slot 0, 0x585E30 (`gfxmanager.cpp`) | The GUI image index is tested with `>` against the count, so index == count reads one entry past the list. | kept |
| 37 | CGfxManager, image rectangle 0x586860 (`gfxmanager.cpp`) | For the kinds other than 1, 2, 4 and 8 the rectangle is computed from uninitialised stack values. | kept |
| 38 | CGfxManager, job range 0x587D60 (`gfxmanager.cpp`) | For the last job the last entry is set to the count, and the loop up to it reads one entry past the list. | kept |
| 39 | CGfxManager, animal image 0x5866B0 (`gfxmanager.cpp`) | The "Invalid Animal Job" trace test comes after the job was already clamped, so it never fires. | kept |
| 40 | 0x584640, 0x587EB0, 0x587F90, 0x587FF0, 0x588080, 0x5880B0 | Dead CGfxManager code (no calls or pointers): a loader of `.gf5` / `.gf6` files and four helpers only it or nothing uses. | not rebuilt |
| 41 | CGameType::Reset 0x4EDAB0 (`gamesettings.cpp`) | Clears the preview image pointer without freeing it; LoadMap calls Reset first, so it leaks a preview loaded before, and its own "free the old preview" test never finds one. | kept |
| 42 | CGameType 0x4EE140 (`gamesettings.cpp`) and 0x4EE380 | `Map\` is put in front of a name that lacks it and at once overwritten by the name. | kept |
| 43 | CGameType::LoadMap 0x4EE590 (`gamesettings.cpp`) | Map property 2 (+0x4AF) is overwritten by bit 6 of the map flags read later; the second text of every player goes into the same string (the last one stays); the VARIANT of the preview image is not cleared. | kept |
| 44 | ShowHtml 0x4ED430 (`gamesettings.cpp`) | With parameters, the trace prints the address of `std::string::c_str` as the parameter text; every ShellExecute error other than 2, 3 and 0x1F is reported as "No Memory!"; an English error text is built and thrown away. | kept |
| 45 | 0x4EFDF0 (`gamesettings.cpp`) | The path is copied into a 260-byte stack buffer without a length check before `_splitpath`. | kept |
| 46 | 0x4EE380 | Dead CGameType member (no calls): opens a map only to compute its checksum. | not rebuilt |

Differences of the rebuild itself (not bugs of the original): where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak. `catch(...)` blocks are emulated with SEH, which catches the same exceptions. `catch (CBBFileException&)` (sound.cpp, gfxmanager.cpp) is emulated the same way with a test of the thrown type (`CATCH_TYPE_TRY`); it destroys the exception object before the catch body instead of after it, which no catch body can notice because none of them uses the object.

## Layout
| file | content |
|---|---|
| `src/winmain.cpp` | WinMain (0x582800), including its C++ catch handlers emulated with SEH |
| `src/startup.cpp` | helpers called during startup: version and data directory, command line, system check, event engine, language, window class, config tables |
| `src/gamestate.cpp` | CGameStateHandler::Init (0x4EADF0), Shutdown, Cleanup, main loop tick (0x4EAB90) |
| `src/render.cpp` | the render part of S4_Main: creating GfxEngine.dll's IGfxEngine (0x4EC130), the render configuration from the settings and the window with its fallbacks and error messages (0x4EC270), window styles and size (0x4ED2B0), the GUI graphics manager (0x4EC900), checking and switching resolutions and between menus and game with the GUI graphics sets of the local player's race (0x4ECBC0, 0x4ECC90), drawing a game frame (CStateGame::DrawGame 0x4C6110) and the map callbacks GfxEngine calls: map arrays (0x4C64B0), object layer (0x476D00), minimap colours (0x402DD0), icon layer (0x402F20 / 0x402F30), owner ids (0x402F90). GfxEngine.dll itself and the objects' own drawing data (vfunc 5) stay original |
| `src/addons.cpp` | add-on detection (CMissionCD, CAddOn, CMissionCD2 = "Die Neue Welt", CMissionCD3), map add-on check, random races |
| `src/mainmenu.cpp` | GUI engine creation (0x4D6050) and the main screen builder (0x53F1D0) that decides which menu buttons are shown |
| `src/menustate.cpp` | main menu state (factory, constructor, destructor, Run, menu command handler), loading the start screens GUI set, the main screen dialog procedure, game setup dialog init, lobby session list |
| `src/singleplayer.cpp` | single player: CStateLocalType ("Single Player", dialog 7), CStateCampaign3X3 ("The Three Races Campaign", dialog 8), CStateBriefing (mission briefing, dialog 0xA; OK loads the map and starts the game), CStateEndStatistic (statistics, dialog 0xD), their dialog procedures, the campaign progress in `MiscData2.cfg` |
| `src/ingame.cpp` | leaving a game: the in-game "Extras" dialog (0x56F1D0), the quit confirmation (0x564390), CStateGame's per-frame loop (Run 0x4C54A0: frame timing, rendering, game ticks, catching up, random-seed sync) and its game end (0x4C5B90) that queues the statistics and the menu to return to |
| `src/gameinput.cpp` | CStateGame::HandleEvent (0x4C75F0): every event of the running game: mouse (selection frame, orders, drag and centre scrolling, minimap, wheel zoom), keys (scrolling, zoom, speed, groups, graphics mode, quick save, cheats), the panel commands, chat, and the session events (sync checks, network chat, time adjustment, saving, dropped players). The functions it calls are original |
| `src/gfxmanager.cpp` | CGfxManager (`GfxManager.cpp` of the original, the object at `g_pGfxManager`): the graphics files `Gfx\<n>.*` - memory-mapped images and palettes, the index lists `.gil` / `.dil` / `.jil` / `.sil` and the palette offsets read into memory and turned into pointers (0x583AA0-0x585C80, 0x586B10, 0x586FA0), GfxEngine's reload callback with the landscape textures, accessory icons and landscape objects (0x587BE0, 0x5873B0, 0x587400), and the getters of the image of a settler, building, object, animal or icon in a direction and frame with their frame counts (0x585E30-0x586860, 0x587D60) |
| `src/gamesettings.cpp` | the game settings (`CGameType.cpp` of the original, the object at `g_gameSettings`): constructor, Reset and destructor (0x4ED920, 0x4EDAB0, 0x4EDF10), LoadMap (0x4EE590: a map through MapAccess.dll with its description, briefing texts, players, teams, races and preview, or a savegame header), the map checksum test (0x4EE140), small members (0x4EFDD0-0x4EFF60) and ShowHtml (0x4ED430) |
| `src/gamerun.cpp` | one game tick, CGameRun::Run (0x4E5030): the subsystem updates in their order (logic, AI, tiling, script, animals, sound, eco sectors, minimap, statistics) with the trace entries between them. The subsystems are original, except the sound (`sound.cpp`) |
| `src/sound.cpp` | the sound part: creating SoundEngine.dll's ISoundEngine (0x4EC7B0) and CSoundManager (0x4ECB50; the object at `g_pMusic`, `SoundManager.cpp` of the original): opening `snd\0.sil` / `snd\0.snd`, sound effects (PlaySoundFX, at a map position, GUI sounds 0x5723D0, the volume formula with the original's x87 rounding), music playlists of a race from the `<RACE>SOUNDTRACKS_<LIST>` config sections or of the mp3 files of a folder, playlist switching, speech files, volumes, stopping, and the per-tick ambient sounds (Update 0x4F4C60). SoundEngine.dll itself is not part of S4_Main |
| `src/logic.cpp` | CLogic (object at *0xA32A28), the logic step of a tick: Update (0x4B2860), the spreading of the per-cell level over the map (0x4B2DE0, with the neighbour and random-direction helpers 0x4B2980, 0x4B29B0, 0x4B29E0), the cursor shape (0x4B2A20) and the choice of the music playlist (0x4B2D00: settle, fight, dark land). The managers it calls (selection 0x4AAA80, eco sectors, statistics, the object lists) are original |
| `src/runtime.cpp` | what the MSVC C++ ABI needs without a C++ runtime: `new`/`delete` (the game's), `_purecall`, `__chkstk`, `_fltused`, and the `catch (T&)` emulation (`S4R_CatchTypeHandler`) |
| `src/config.cpp` | configuration: manager singleton (GetConfig), the `CConfigVar<int>` class, the static initializers of all 219 config variables, loading `Config\*.cfg` (incl. `Video.cfg` -> `[ADVGAMESETTINGS]`, `ShowVideos`), ReadSettings (command-line overrides, player name, AI names, web URLs), saving `GameSettings.cfg` |
| `src/configvars.inc` | generated table of the 219 config variables (section, key, default, address); `ShowVideos` is entry 178 |
| `src/s4.h` | addresses of game globals, imports, and the original functions that are still called |
| `src/msvc6.h` | MSVC6 ABI helpers: calling conventions, `std::string`, EH structures |
| `src/dllmain.cpp` | hook table: the original address, its expected first bytes, and the replacement |
| `launcher/launcher.cpp` | S4Rebuild.exe |
| `tools/` | analysis helpers, incl. `checkrets.py` (compares the stack cleanup of every hook in the built DLL with the original; a function that ends in a tail call through a pointer matches one that does the same), (Python with `pefile`, `capstone`; Ghidra headless scripts), see `.claude/skills/s4-rebuild/SKILL.md` |
| `tools/test/` | PowerShell test scripts: start the game with the built DLL, click into a mission of "The Three Races", screenshots, seed-trace comparison with hooks left out (`mission.ps1`, `seedrun.ps1`, ...); output in `build/test/`; rules in `SKILL.md` |

To rebuild another function:
1. Write it in C++, noting the original address in a comment.
2. Add a line to `kHooks` in `dllmain.cpp`.
3. Run `tools/checkrets.py S4_Main.exe build/S4Rebuild.dll`, then compare the game's trace log with and without `S4REBUILD=0`.
4. If the original has a bug or quirk, keep it, mark it with a comment and add it to "Bugs and quirks of the original".
