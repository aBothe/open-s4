/* game/roles/buildings/BuildingFootprintTable.hpp - the footprint table of S4_Main.exe at 0x68CFB0 (the same address as the
   building-type table of BuildingTypeTable.hpp). The barrack, farm and storage roles read their footprint records from it;
   each role keeps its own record size. */
#ifndef S4R_GAME_ROLES_BUILDINGS_BUILDINGFOOTPRINTTABLE_HPP
#define S4R_GAME_ROLES_BUILDINGS_BUILDINGFOOTPRINTTABLE_HPP

#include "game/buildings/BuildingInfoMemory.hpp"
#include <stdint.h>

namespace game {
namespace roles {
namespace buildings {

struct BuildingFootprintTable {
    /* 0x68CFB0: the first footprint record (0x350-byte records, or 848-byte steps as the farm and storage roles use) */
    static uint8_t *Records() { return reinterpret_cast<uint8_t *>(::game::buildings::BuildingInfoAddress()); }
};

}
}
}

#endif
