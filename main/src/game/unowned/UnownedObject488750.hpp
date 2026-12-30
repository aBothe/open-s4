/* game/unowned/UnownedObject488750.hpp - the object of 0x488750: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT488750_HPP
#define S4R_UNOWNEDOBJECT488750_HPP

#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "msvc6.h"

namespace game::unowned {

struct UnownedObject488750 {
    uint32_t unknown00;
    game::ecosector::supply::CSupplyKindTable table; /* +0x04 */
};
static_assert(offsetof(UnownedObject488750, table) == 0x4, "table");

}

#endif
