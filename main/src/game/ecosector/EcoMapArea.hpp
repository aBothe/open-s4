/* game/ecosector/EcoMapArea.hpp - EcoMapArea: the object the CEcoManager cell scans (slots 7, 45, 46, 59, 83, 84) take as their
   argument. Only these fields are known; its class is not decoded. */
#ifndef S4R_GAME_ECOSECTOR_ECOMAPAREA_HPP
#define S4R_GAME_ECOSECTOR_ECOMAPAREA_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ecosector {

struct EcoMapArea {
    uint8_t pad0[0x3FE54];
    uint8_t maxX;       /* +0x3FE54: the scans keep x inside 0 to this */
    uint8_t maxY;       /* +0x3FE55 */
    uint8_t pad3FE56[2];
    int32_t field3FE58; /* +0x3FE58: returned by slot 83; meaning not known */
    int32_t field3FE5C; /* +0x3FE5C: returned by slot 84; meaning not known */
};
static_assert(offsetof(EcoMapArea, maxX) == 0x3FE54, "EcoMapArea::maxX");
static_assert(offsetof(EcoMapArea, field3FE5C) == 0x3FE5C, "EcoMapArea::field3FE5C");

} /* namespace game::ecosector */

#endif
