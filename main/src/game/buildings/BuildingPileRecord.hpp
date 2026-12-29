/* game/buildings/BuildingPileRecord.hpp - BuildingPileRecord: one pile of a building footprint (16 bytes, at +0x3C + 16 * index of
   BuildingFootprint; the piles of a building overlap the settler records from the tenth pile on, as the original's layout does).
   Written by the building info loader 0x420B50 (LoadBuildingInfoXml.cpp). */
#ifndef S4R_GAME_BUILDINGS_BUILDINGPILERECORD_HPP
#define S4R_GAME_BUILDINGS_BUILDINGPILERECORD_HPP

#include <stdint.h>

namespace game::buildings {

struct BuildingPileRecord {
    int8_t   xOffset;        /* +0x0 */
    int8_t   yOffset;        /* +0x1 */
    uint8_t  good;           /* +0x2: the slot8 value of the pile's good name */
    uint8_t  type;           /* +0x3 */
    uint8_t  appearance;     /* +0x4 */
    uint8_t  patch;          /* +0x5 */
    uint8_t  pad06[2];
    int32_t  xPixelOffset;   /* +0x8 */
    int32_t  yPixelOffset;   /* +0xC */
};
static_assert(sizeof(BuildingPileRecord) == 0x10, "BuildingPileRecord is 0x10 bytes");

} /* namespace game::buildings */

#endif
