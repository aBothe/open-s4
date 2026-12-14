/* game/roles/MovingOf.hpp - the settler of a role call as the moving entity it is */
#ifndef S4R_MOVINGOF_HPP
#define S4R_MOVINGOF_HPP

#include "game/objects/MovingEntity.hpp"

namespace game::roles {

/* The roles get their settler as an ObjectBase or an untyped pointer. It is a CSettler, so a MovingEntity
   (RTTI: CSettler derives from IMovingEntity). */
inline game::simulation::MovingEntity &MovingOf(void *settler)
{
    return *static_cast<game::simulation::MovingEntity *>(settler);
}

}

#endif
