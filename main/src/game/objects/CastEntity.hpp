/* game/objects/CastEntity.hpp - the runtime cast of a shared object from IEntity.
 *
 * The exe casts with __RTDynamicCast (0x5B03B0). That reads the type data in front of the vtable, which the rebuilt classes
 * do not have: the deco objects (IDecoObject and its six subclasses) are answered here by their class id, everything else
 * still has the exe's vtable and goes to the exe's cast.
 */
#ifndef S4R_GAME_OBJECTS_CASTENTITY_HPP
#define S4R_GAME_OBJECTS_CASTENTITY_HPP

#include "msvc6.h"
#include "game/RttiTypes.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/PersistentClassIds.hpp"

namespace game::simulation {

/* object cast from IEntity to the class of the type descriptor toType; null when it is not one or object is null */
inline void *CastEntity(void *object, const void *toType)
{
    ObjectBase *const base = static_cast<ObjectBase *>(object);
    if (base != nullptr && base->kind == ObjectKind::DecoObject) {
        if (toType == game::RttiTypes::IAnimatedEntity())
            return object;
        if (toType == game::RttiTypes::CPlant() && base->SaveClassId() == game::persistence::PersistentClassIds::plant)
            return object;
        return nullptr;
    }
    return msvc6::RTDynamicCast(object, 0, game::RttiTypes::IEntity(), toType, 0);
}

}  // namespace game::simulation

#endif
