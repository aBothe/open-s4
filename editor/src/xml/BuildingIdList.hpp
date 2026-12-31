/* BuildingIdList.hpp - the buildings that buildingInfo.xml lists for every race, in the order of the file: the first
 * 0x1A0 bytes of the parser object of the original. */
#ifndef S4E_XML_BUILDING_ID_LIST_HPP
#define S4E_XML_BUILDING_ID_LIST_HPP

#include <stdint.h>

#include "game/RaceKind.hpp"

namespace editor {
namespace xml {

struct BuildingIdList {
    static constexpr int32_t kRaceCount = 5;
    static constexpr int32_t kPositionsPerRace = 83;
    static constexpr uint8_t kNoBuilding = 0xFF;

    uint8_t ids[0x1A0];

    uint8_t At(game::RaceKind race, int32_t position) const
    {
        return ids[static_cast<int32_t>(race) * kPositionsPerRace + position];
    }
};

} // namespace xml
} // namespace editor

#endif
