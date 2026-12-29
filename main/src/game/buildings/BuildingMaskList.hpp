/* game/buildings/BuildingMaskList.hpp - BuildingMaskList: a list of dword row masks of a building footprint (a vector header) */
#ifndef S4R_GAME_BUILDINGMASKLIST_HPP
#define S4R_GAME_BUILDINGMASKLIST_HPP

#include <stdint.h>

namespace game::buildings {

struct BuildingMaskList {
    uint32_t head;     /* +0x0: meaning not known */
    uint32_t begin;    /* +0x4: address of the first mask; 0 when empty */
    uint32_t end;      /* +0x8 */
    uint32_t capacity; /* +0xC */
};
static_assert(sizeof(BuildingMaskList) == 0x10, "BuildingMaskList is 0x10 bytes");

} /* namespace game::buildings */

#endif
