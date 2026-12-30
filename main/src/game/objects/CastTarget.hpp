/* game/objects/CastTarget.hpp - the classes CastEntity can cast a shared object to.
 *
 * The original passes the RTTI type descriptor of the class to __RTDynamicCast; the rebuild only has to tell the targets apart.
 * The names are those of the original's classes (by their RTTI). */
#ifndef S4R_GAME_OBJECTS_CASTTARGET_HPP
#define S4R_GAME_OBJECTS_CASTTARGET_HPP

namespace game::simulation {

enum class CastTarget {
    AnimatedEntity, /* IAnimatedEntity */
    MovingEntity,   /* IMovingEntity */
    Settler,        /* CSettler */
    Vehicle,        /* CVehicle */
    Wheeler,        /* CWheeler */
    Cart,           /* CCart */
    Catapult,       /* CCatapult */
    FerryShip,      /* CFerryShip */
    Plant,          /* CPlant */
};

}  // namespace game::simulation

#endif
