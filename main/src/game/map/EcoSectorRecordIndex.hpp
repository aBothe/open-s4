/* game/map/EcoSectorRecordIndex.hpp - EcoSectorRecordIndex (no RTTI, the name is a guess): one entry of the cache table at
   0x86BE04 (EcoSectorRecordCache), one word per eco sector id: the index of the tile record last seen with that eco sector
   (PositionOfEcoSector, 0x522DF0, writes it while it scans and tries it first). 0 means none. Namespace game::map. */
#ifndef S4R_GAME_MAP_ECOSECTORRECORDINDEX_HPP
#define S4R_GAME_MAP_ECOSECTORRECORDINDEX_HPP

#include <stdint.h>

namespace game::map {

struct EcoSectorRecordIndex {
    uint16_t Index() const { return index_; }
    void SetIndex(uint16_t index) { index_ = index; }

private:
    uint16_t index_; /* +0x00 */
};
static_assert(sizeof(EcoSectorRecordIndex) == 2, "EcoSectorRecordIndex is one word of the table at 0x86BE04");

}

#endif
