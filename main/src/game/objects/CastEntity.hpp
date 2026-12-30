/* game/objects/CastEntity.hpp - the runtime cast of a shared object from IEntity.
 *
 * The exe casts with __RTDynamicCast (0x5B03B0). That reads the type data in front of the vtable, which the rebuilt classes
 * do not have. Every shared object is a rebuilt class, so the cast is answered here by the object's class id (deco objects by
 * their kind byte) from the classes each one derives from, and the exe's cast is never given an object.
 */
#ifndef S4R_GAME_OBJECTS_CASTENTITY_HPP
#define S4R_GAME_OBJECTS_CASTENTITY_HPP

#include "game/objects/CastTarget.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/PersistentClassIds.hpp"

namespace game::simulation {

/* whether the class id is one of the vehicle classes rebuilt as C++ classes (the manakopter is not one of them) */
inline bool IsVehicleClassId(int classId)
{
    using Ids = game::persistence::PersistentClassIds;
    return classId == Ids::cart || classId == Ids::romanCatapult || classId == Ids::vikingCatapult || classId == Ids::mayaCatapult
           || classId == Ids::trojanCatapult || classId == Ids::ferryShip || classId == Ids::transportShip || classId == Ids::warShip
           || classId == Ids::romanWarShip || classId == Ids::mayaWarShip || classId == Ids::vikingWarShip
           || classId == Ids::trojanWarShip;
}

/* the vehicle of the class id as the class toType; null when it is not one */
inline void *CastVehicle(void *object, int classId, CastTarget toType)
{
    using Ids = game::persistence::PersistentClassIds;
    const bool cart = classId == Ids::cart;
    const bool catapult = classId == Ids::romanCatapult || classId == Ids::vikingCatapult || classId == Ids::mayaCatapult
                          || classId == Ids::trojanCatapult;
    if (toType == CastTarget::AnimatedEntity || toType == CastTarget::MovingEntity
        || toType == CastTarget::Vehicle)
        return object;
    if (toType == CastTarget::Wheeler)
        return (cart || catapult) ? object : nullptr;
    if (toType == CastTarget::Cart)
        return cart ? object : nullptr;
    if (toType == CastTarget::Catapult)
        return catapult ? object : nullptr;
    if (toType == CastTarget::FerryShip)
        return classId == Ids::ferryShip ? object : nullptr;
    return nullptr;
}

/* object cast from IEntity to the class toType; null when it is not one or object is null */
inline void *CastEntity(void *object, CastTarget toType)
{
    ObjectBase *const base = static_cast<ObjectBase *>(object);
    if (base == nullptr)
        return nullptr;
    if (base->kind == ObjectKind::DecoObject) {
        if (toType == CastTarget::AnimatedEntity)
            return object;
        if (toType == CastTarget::Plant && base->SaveClassId() == game::persistence::PersistentClassIds::plant)
            return object;
        return nullptr;
    }
    const int classId = base->SaveClassId();
    const bool animated = toType == CastTarget::AnimatedEntity;
    if (classId == game::persistence::PersistentClassIds::settler) {
        const bool settler = animated || toType == CastTarget::MovingEntity || toType == CastTarget::Settler;
        return settler ? object : nullptr;
    }
    if (classId == game::persistence::PersistentClassIds::landAnimal) {
        const bool moving = animated || toType == CastTarget::MovingEntity;
        return moving ? object : nullptr;
    }
    if (IsVehicleClassId(classId))
        return CastVehicle(object, classId, toType);
    /* buildings, piles and manakopters: no caller casts to their own classes, so only the shared interface is answered */
    return animated ? object : nullptr;
}

}  // namespace game::simulation

#endif
