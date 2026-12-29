/* game/buildings/BuildingSettlerRecord.hpp - BuildingSettlerRecord: one settler of a building footprint (12 bytes, at +0xE0 + 12 * index
   of BuildingFootprint). Written by the building info loader 0x420B50 (LoadBuildingInfoXml.cpp). */
#ifndef S4R_GAME_BUILDINGS_BUILDINGSETTLERRECORD_HPP
#define S4R_GAME_BUILDINGS_BUILDINGSETTLERRECORD_HPP

#include <stdint.h>

namespace game::buildings {

struct BuildingSettlerRecord {
    int32_t  xOffset;        /* +0x0 */
    int32_t  yOffset;        /* +0x4 */
    uint8_t  direction;      /* +0x8 */
    uint8_t  top;            /* +0x9: 1 when the settler's top attribute is "true" */
    uint8_t  pad0A[2];
};
static_assert(sizeof(BuildingSettlerRecord) == 0xC, "BuildingSettlerRecord is 0xC bytes");

} /* namespace game::buildings */

#endif
