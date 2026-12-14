/* game/objects/CEntityEvent.hpp - CEntityEvent */
#ifndef S4R_GAME_OBJECTS_CENTITYEVENT_HPP
#define S4R_GAME_OBJECTS_CENTITYEVENT_HPP

#include "msvc6.h"

namespace game::simulation {

/* one record of a building's event vector: 0x18 bytes, the vtable 0x5C2524 at +0; the rest of the record is not known */
struct CEntityEvent {
    void   *vtbl;     /* +0x00 */
    uint8_t body[0x14];
};
static_assert(sizeof(CEntityEvent) == 0x18, "CEntityEvent is 0x18 bytes");

} /* namespace game::simulation */

#endif
