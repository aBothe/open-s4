/* game/simulation/CSettlers_LoadRecords.hpp - 0x457220 (thiscall on the settler manager, two stack arguments: the chunk file and the
   chunk id; ret 8; the name is a guess). Declares the port in CSettlers_LoadRecords.cpp. */
#ifndef S4R_CSETTLERS_LOADRECORDS_HPP
#define S4R_CSETTLERS_LOADRECORDS_HPP

#include "s4.h"
#include "msvc6.h"

namespace io { class CMapFile; }
namespace game::simulation { class CSettlers; }

/* 0x457220 (thiscall, two stack arguments: the file and the id; ret 8): reads the 6-byte records of the chunk, adds the settlers and
   the owner bucket entries, then releases the chunk. Returns the eax of the release (no caller reads it, see the .cpp). */
uint32_t CC_THISCALL S4R_CSettlers_LoadRecords(game::simulation::CSettlers *self, io::CMapFile *file, uint32_t id);

#endif
