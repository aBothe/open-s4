/* EditorStaticInitialisers.hpp - the static initialisers of S4Editor.exe (its init table 0x44F004 to 0x44F0A8, 42 entries) and
 * its atexit destructors, rebuilt in EditorStaticInitialisers.cpp. RunStaticInitialisers runs the table's bodies in the table's
 * order; RunAtexitDestructors runs the destructors the table registers. In the hybrid the exe's C runtime still runs the
 * table, and the bodies below are hooked (editor\hooks\static_initialisers.txt), so neither function is called there.
 *
 * The replacement entry points of the hooked bodies are declared here. Each has the convention of the body it replaces:
 * cdecl, no arguments, returns nothing. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor::startup {

/* 0x411530 (cdecl, no arguments; ret): one flag byte per ground type at 0x485130 to 0x4851C1 */
void CC_CDECL S4R_InitialiseGroundFlags();

/* 0x411510 (cdecl, no arguments; ret): HexOffsetTable::Fill of the object at 0x46CEE8 */
void CC_CDECL S4R_InitialiseHexOffsetTable();

/* 0x411610 (cdecl, no arguments; ret): ToolPalette::Construct of the object at 0x474C28 */
void CC_CDECL S4R_InitialiseToolPalette();

/* 0x411A30 (cdecl, no arguments; ret): RandomMapSetup::Construct of the object at 0x485580 */
void CC_CDECL S4R_InitialiseRandomMapSetup();

/* 0x42E240 (cdecl, no arguments; ret): InitialiseArchive of the archive object 0x4A87B8 with four slots. Its atexit
 * registration (0x42E250) is the destructor S4R_CloseArchiveAtExit. */
void CC_CDECL S4R_InitialiseArchive();

/* 0x42E260 (cdecl, no arguments; ret; the atexit destructor of the archive): CloseArchive of 0x4A87B8 */
void CC_CDECL S4R_CloseArchiveAtExit();

/* 0x430590 (cdecl, no arguments; ret): the three standard streams (the object at 0x4A9B82 is not read by the replacement) */
void CC_CDECL S4R_InitialiseStandardStreamsEntry();

/* the static initialisers of the table, in the table's order (the iostream objects of the table are dropped, see the .cpp) */
void RunStaticInitialisers();

/* the atexit destructors of the table, in the reverse order of their registration */
void RunAtexitDestructors();

} // namespace editor::startup
