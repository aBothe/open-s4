/* game/BuildingListsChunkRecords.hpp - 0x426AD0 (BuildingListsChunkRecords.cpp): CBuildingLists method, thiscall with two stack
 * arguments (the map file, the chunk id), ret 8. Reads the records of a chunk of the map file and places each building. */
#ifndef S4R_GAME_BUILDINGLISTSCHUNKRECORDS_HPP
#define S4R_GAME_BUILDINGLISTSCHUNKRECORDS_HPP

#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"

namespace io {
class CMapFile;
}

void CC_THISCALL S4R_CBuildingLists_LoadChunkRecords426AD0(game::buildings::CBuildingLists *self, io::CMapFile *map, int32_t chunkId); /* 0x426AD0; ret 8 */

#endif
