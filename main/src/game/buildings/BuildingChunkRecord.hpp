/* game/buildings/BuildingChunkRecord.hpp - BuildingChunkRecord: one 0x14-byte record of a building chunk as 0x426AD0 reads it
 * (the fields after x and y are named by their use there; the record stride in the chunk is 0x14, the record is 0x10 bytes) */
#ifndef S4R_GAME_BUILDINGS_BUILDINGCHUNKRECORD_HPP
#define S4R_GAME_BUILDINGS_BUILDINGCHUNKRECORD_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::buildings {

struct BuildingChunkRecord {
    uint16_t x;          /* +0x0: the map x of the building */
    uint16_t y;          /* +0x2: the map y */
    uint8_t  type;       /* +0x4: the building type (0 skips the record) */
    uint8_t  player;     /* +0x5: the owner */
    uint8_t  markFlag;   /* +0x6: when set (and the building's state test passes) the marks of counts[] are made */
    uint8_t  counts[9];  /* +0x7: nine mark counts, one per k */
};
static_assert(offsetof(BuildingChunkRecord, type) == 0x4, "BuildingChunkRecord::type");
static_assert(offsetof(BuildingChunkRecord, markFlag) == 0x6, "BuildingChunkRecord::markFlag");
static_assert(offsetof(BuildingChunkRecord, counts) == 0x7, "BuildingChunkRecord::counts");
static_assert(sizeof(BuildingChunkRecord) == 0x10, "BuildingChunkRecord is 0x10 bytes; the chunk stride is 0x14");

} /* namespace game::buildings */

#endif
