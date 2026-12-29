/* game/buildings/BuildingPatchRecord.hpp - BuildingPatchRecord: one patch of a building footprint (16 bytes, at +0x1F8 + 16 * index of
   BuildingFootprint). Written by the building info loader 0x420B50 (LoadBuildingInfoXml.cpp). */
#ifndef S4R_GAME_BUILDINGS_BUILDINGPATCHRECORD_HPP
#define S4R_GAME_BUILDINGS_BUILDINGPATCHRECORD_HPP

#include <stdint.h>

namespace game::buildings {

struct BuildingPatchRecord {
    uint32_t job;            /* +0x0: the slot8 value of the patch's job name */
    uint8_t  slot;           /* +0x4 */
    uint8_t  type;           /* +0x5: ValueByName of the patch's type */
    uint8_t  ticks;          /* +0x6 */
    uint8_t  pad07;
    uint32_t soundId;        /* +0x8: the sound's def (slot8, clamped at zero) */
    uint8_t  chance;         /* +0xC: the sound's random (zero becomes 100) */
    uint8_t  frame;          /* +0xD: the sound's frame */
    uint8_t  pad0E[2];
};
static_assert(sizeof(BuildingPatchRecord) == 0x10, "BuildingPatchRecord is 0x10 bytes");

} /* namespace game::buildings */

#endif
