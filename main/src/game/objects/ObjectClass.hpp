/* game/objects/ObjectClass.hpp - ObjectClass: the low nibble of ObjectBase::flags. The warrior searches use it as the target class
   (CWarriorBehavior::Record::refusedClasses and classPriority). A settler gets it from its type (the static list at 0x5C9120, copied
   to the byte table 0x72E0B4), a vehicle from its type data (the list at 0x5CB058). The names are taken from those lists. */
#ifndef S4R_GAME_OBJECTS_OBJECTCLASS_HPP
#define S4R_GAME_OBJECTS_OBJECTCLASS_HPP

#include <stdint.h>

namespace game::simulation {

enum class ObjectClass : uint8_t {
    Civilian      = 0,    /* the settlers in neither list */
    DarkWorker    = 1,    /* mushroom farmer, slaved settler */
    Swordsman     = 2,
    Bowman        = 3,
    SpecialUnit   = 4,    /* medic, axe warrior, blowgun warrior, backpack catapultist, shaman */
    SquadLeader   = 5,
    Priest        = 6,
    Specialist    = 7,    /* saboteur, pioneer, thief, geologist, gardeners */
    WarMachine    = 8,
    Cart          = 9,    /* the manacopter's flags hold it too */
    Warship       = 10,
    TransportShip = 11,   /* ferry and transport ship */
    Building      = 12,
    Garrison      = 13,   /* a military building's door, and soldiers posted on it */
    Donkey        = 14,
};

}

#endif
