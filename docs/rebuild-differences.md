# Differences of the rebuild (not bugs of the original)

Bugs of the original are in [BUGS.md](../BUGS.md). This file lists where the rebuilt code behaves differently on purpose, or in a way that does not change the game's results.

- **Settings reader 0x4E69F0** keeps its success flag in a local instead of in the argument slot (bug 62).
- **CFile** builds its fopen mode text ("rb" ...) in a stack buffer instead of a `std::string`, so it makes one heap allocation less.
- **BaseLib file functions** free their temporary strings before they throw instead of while unwinding.
- **Object registry:** the registry's vector gets the allocator byte 0 (the original copies an unset stack byte into it, which the vector never reads).
- **Exceptions and cleanup:** where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak.
- **`catch(...)`** blocks are emulated with SEH, which catches the same exceptions.
- **`catch (CBBFileException&)`** (CSoundManager.cpp, CGfxManager.cpp, CStateLoadGame.cpp) is emulated the same way with a test of the thrown type (`CATCH_TYPE_TRY`). It destroys the exception object before the catch body instead of after it. A catch body that reads the object (the loader, 0x4D5FC3: cause and file name of a `CBBFileException`) reads `frame.thrown`, a copy of the object's first 0x120 bytes that the handler makes before destroying it.
- **Territory window:** `UpdateTerritory` (0x401E30, CMilitaryBuildingRole.cpp) keeps its 0x1B653-byte window in a heap block, not in the stack frame: the DLL links no `__chkstk` probe.
- **Hook table:** the `assumedUnused` flag only marks entries; the trampolines only log (see [testing.md](testing.md), "Assumed-unused hooks").

## Differences and fixed regressions in detail

ObjectBase::Load (0x472610, game/objects/ObjectBase_Load.cpp) did not read the record's version first: the save writes version 2 before the id (ObjectBase::Save), and the original checks it right after setting the vtable (a value other than 2 throws the invalid-entity-version error). The rebuild read the version as the id, so every later field was one read off and a pile's base record failed on the first short read (the save's text shows 10616874 where a short was expected). Found by logging the stream's text at the read pointer. Fixed in the same change.

ISettlerRole::Load (0x458710, game/roles/ISettlerRole.cpp) skipped the word at +0x20 and read +0x1C as a 16-bit value where the original reads an int, so after a settler's base record the stream was one field behind. The door role's loader (CDoorRole, 0x449960, original code, calls the base load and then checks its own version word equal to 1) then read a 0 and threw the invalid-map error on the save 5-load-settlers. Fixed in the same change: the base load reads the int +0x1C and the word +0x20 as the original does; the 10 s direct load of that save then reaches the main loop.

Differences introduced by the rebuild itself (not bugs of the original): the compiled vtable of CStateMDRandomMapParameters (built with -fno-rtti) has no MSVC RTTI locator, so the game's dynamic_cast on the state crashed the Random Maps OK path (random-map.ps1 failed from b061d4f). The constructor sets the game's vptr 0x5DA114 first (commit 325977d). CHouseWorkerRole does the same; the other rebuilt state classes built from C++ constructors were not checked for it.

The first rebuild of the Add-On campaigns menu (CStateAOCampaigns, 0x4BF5A0) had its commands off: it handled 0x1F37 and 0x1F38 where the original handles 0x1F42 (back to the main menu, also sent by Esc) and 0x1F43 (the Roman campaign). In the original's dispatch the compares after the 0x1F44 test first subtract 0x0B from the event type, so the constants 0x1F37 and 0x1F38 in its code stand for the events 0x1F42 and 0x1F43; the rebuild had read them as the events themselves. Found with the Roman icon, which did nothing, and fixed in the same round (README, CStateAOCampaigns row).

The EH frames of the creation constructor 0x41EBB0, the load constructor 0x41EFF0 and the destructor body 0x41EE60 are not reproduced: a bad building version throws out of the load constructor without the cleanup of the list (the list head allocated by 0x47A340 leaks), where the original's frame would have destructed the members built so far. The helper `LOAD_INT` of `game/SaveStream.hpp` called the `operator>>(short&)` of the game's IAT (0x5C151C), not the int reader (0x5C1588). It is now `LOAD_SHORT` (0x5C151C) and `LOAD_INT` (0x5C1588); the deco loader keeps the original's short read (its local is now a short). Not a bug of the original: the stored value is a byte, which the short read gets right.

The rebuilt CStateSlideshow destructor (0x4DC9E0) called ShowHtml (0x4ED430) through an address macro typed with one `std::string`, where the function takes two by value (the file and the parameters; the original passes the empty string at 0x6829C4). ShowHtml read and freed stack garbage as the parameters. Found when the macro was replaced by the rebuilt symbol, and fixed there; the demo page was not run.

Fixed difference of the rebuild: CAITaskForceDerived::TimedRetarget (0x516DD0) passed 0x51D380 a 0x14-byte buffer, but 0x51D380 writes six dwords (0x18 bytes), so the rebuild overwrote 4 bytes of its stack. Fixed in e69bdf0.

Fixed regression of the rebuild: CAIEcoSectorAIEx::DeletingDtor (0x507DA0) divided the object offset by 24 where the original divides by the 48-byte node size (0x2AAAAAAB, sar 3). A freed child went back to the pool as the wrong slot (child 1 as slot 2), so the pool free list held a live node, and the next CAINormalSectorAI destructor (ChildArray::Destroy, 0x513F40) called slot 0 on a child whose first dword was the free-list marker 0xFFFFFFFF: C0000005 at the end of 2-building-test.map via the in-game exit. Fixed with 48; the same exit route now ends in "main loop left, normal exit".

`CFreeWorkerRole::LogicStep` (0x44AB80) computes the walk steps of state 0 in double precision where the original keeps them on the x87 stack; the seed traces of three maps were identical, but other inputs were not compared.

`CTiling::RegionTouchesTile` (0x520EC0) keeps its walk list in 0x1000 local entries; the original writes past the list in its 0x914-byte frame without a check (BUGS.md 195).

`CTiling::ReplaceCellTile` (0x520D20) keeps its walk list in 0x8000 local entries; the original writes past the list in its 0x40C-byte frame without a check (BUGS.md 200).

- `CAITaskForceDerived::SendResult` (0x5081A0): the port zeroes the two record dwords the original leaves unset.
- `CShipSearch::CanRegister` (0x526D40) and `RegisterAndMark` read the y word of a cell as unsigned; the original sign-extends it (`sar` at 0x526D48). Only y of 0x8000 or more differs, which no map size reaches.
- `CFerryShip::AddFlaggedEntry` (0x466E30) returns false when the entry it just pushed cannot be found; the original reads through the null pointer and faults.

- `CAIAgentAttack::AssignAttackers` (0x503B00) puts at most 50 attack candidates into its heap and ignores the rest. The original has no limit, and the 51st candidate overwrites its return address (BUGS.md 111). The rebuild logs `candidate limit 50 reached` in `S4Rebuild.log` when this happens.

- `CClientList::EraseAt` (0x5733B0) returns false for an empty list; the original's unsigned bounds test lets index 0 through and walks off the null array.

- `CStateLobbyMapSettings::ScanMaps` (0x4D1DF0) and `SelectEntry` (0x4D31C0): the originals have C++ exception frames that release their temporary strings; the rebuild has no unwind actions, so a throw out of them leaks those strings.

- `CGameHost::SendToHostAddress` (0x57B250) does not send a message above 0x404 bytes; the original has no check and would write past its frame.

- `CGameHost` handlers 0x578D10 and 0x578F10 copy at most their buffer size from a received payload (BUGS.md 248); unused bytes are zero, where the original sends stack contents.
- `CGameHost::OnSendChatText` (0x578D70): the message buffer is 0x1C0 bytes, not 0x100 (BUGS.md row 250).
- `CAIDarkTribe::Start` (0x4FF6E0) ends the building chain at a missing or non-building entry; the original reads address 0x18 there and faults.
- The Lua script command at 0x4825E0 returns when the object-table entry is missing; the original reads address 0xA there and faults.
- The Lua commands `AmountInArea` for vehicles (0x480CD0) and `GetFerryCargoInArea` (0x481020) end their object walk at a non-vehicle, and `KillVehicles` (0x481280) skips an empty table entry; the originals fault there (BUGS.md 257, 258).
- `XmlElement::DestroyChildren` (0x5915C0) has no unwind actions; `ConcatStrings` (0x581A40) releases its temporary with the inline string release when an exception unwinds, where the original calls the MSVCP destructor.
- `CGameSettings::StartSetup` (0x4F1220) has no unwind cleanup for the name passed by value; the original's handler releases it (not read).
- Empty-allocator bytes that the originals copy from unwritten stack slots are stored as 0 (0x475150, 0x4E6750, 0x532740).
- `CGameHost::OnJoinRecord` (0x57A7A0) sends zeros in the ten record bytes the original leaves as stack contents.
- The tick length setup (0x59AEC0) uses C double arithmetic where the original uses x87, so the last bit may differ.
- `CGameHost::OnMapBlockRequest` (0x5783F0) fills the rest of a short last block with zeros; the original sends stale stack bytes. `OnMapBlockArrived` (0x578840) copies at most 0x304 bytes of the record; the original can overrun its frame.
- **Screen mode sizes** (`engine/ScreenMode.cpp`) are in C++, no longer read from GfxEngine.dll's instructions or the game's table at 0x665B40: patching either no longer changes a size. Mode 4 (1600x1200 in the original; no button in the graphics menu) takes its size from `WindowWidth` and `WindowHeight` in `GameSettings.cfg`, At the start, a size below 800x600 or one the monitor does not offer is replaced by the size of the desktop, saved and reported in a message box; an illegal `Screenmode` becomes 1 in the same way. The software renderer's edge tables hold 4320 rows instead of 1280.
- **Frames between ticks** (`CStateGame::Run`): the original draws and shows as many frames as it can until the next game tick is due. The rebuild does so only when the mouse or keyboard was used within the last 200 ms; otherwise it shows one frame per tick (the world changes only with ticks) and sleeps.
- **OpenGL instead of DirectDraw** (`engine/gfxengine/opengl/`), GfxEngine gets a DirectDraw of the DLL's own (surfaces in memory, OpenGL shows the primary surface) instead of the system's or `Exe\ddraw.dll`. Frames are shown with vsync, so no more than the screen shows (the original does not wait). Fullscreen changes the display mode to 32 bit; alt-tab minimizes the game and restores the desktop mode. The videos (`binkw32.dll`) may still ask the system DirectDraw for information.
- **No Direct3D** (`engine/gfxengine/opengl/hardware/`): the original draws in hardware through two Direct3D 7 devices; here `TriangleRenderer` draws the landscape and the object triangles with OpenGL, and `LandscapeHardware`/`ObjectHardware` decide as before. BeginScene, EndScene and their error messages are gone (the lock counters stay). The hardware probe checks the DirectDraw caps only. What the renderer draws stays on the GPU; copies, fills and sprite blits onto it are done there too. Tested on one AMD GPU; windowed mode and multiplayer are untested.
- **Sprite atlas** (`GfxSpriteAtlas`): the original decodes object pictures into a 512x512 cache texture (96 entries) that every flush of the record table empties, so a crowd is decoded and uploaded again every frame. In hardware mode the pictures that go through `ObjectDrawCacheEntry::Run` are kept in a 4096x4096 texture until the next map start (or until it is full); the key is the stream's address, the hash of the colours the stream uses, the size and the zoom. It assumes a stream's bytes do not change during a map (checked: 400 000 reuses on 6-big at full HD, zoomed and scrolled, without a mismatch). `S4REBUILD_SPRITEATLAS=0` uses the original's cache. Buildings (`ObjectDrawHardwareBlit`) and the cached pictures of `cacheManagers` are unchanged.
- **Batched object triangles:** records of one texture and filter are drawn with one `glDrawArrays`, not one per record.
- **Building site markers** (`game/BuildSiteMarkers`): the original marks the window of two screen corners in four passes, one per tick, and then the whole map in sixteen more. The rebuild marks the box of 18 points along the top and bottom of the screen plus 18 cells at once when a building is picked, and marks more when the view comes within 10 cells of the marked border (scrolling, zoom, minimap). The rest of the map is not scanned. The periodic refresh of the screen window (0x4AFE90) is as in the original. A scan of the whole view takes 30 to 60 ms (6-big at full HD).
- **Screens taller than 1024** (`RebuiltGfxEngine::ApplyLeftGuiBorder`): the original starts the map 212 pixels from the left, beside the side panel, but the panel is only 1024 high, so the corner below it is not drawn. The panel's width and height are in `SidePanelSize` (the height is the bottom of the camera dialog). The rebuild draws the map over the whole width there, under the panel. The camera window is drawn into the same landscape surface: in hardware mode the whole landscape is then drawn anew while scrolling (about 18 ms at 2560x1440), in software mode the pixels under the camera window are saved and put back.
