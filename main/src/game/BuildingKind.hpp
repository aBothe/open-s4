/* game/BuildingKind.hpp - BuildingKind: the building ids of the game. Partial: only the values the rebuild uses. The numbers and names are those of
   the {id, name} tables the exe keeps for its script engine. */
#ifndef S4R_BUILDINGKIND_HPP
#define S4R_BUILDINGKIND_HPP

namespace game::simulation {

enum class BuildingKind : int {
    Sawmill = 0x03,   /* BUILDING_SAWMILL */
    Mill = 0x09,   /* BUILDING_MILL */
    Bakery = 0x0A,   /* BUILDING_BAKERY */
    Animalranch = 0x0C,   /* BUILDING_ANIMALRANCH */
    Donkeyranch = 0x0D,   /* BUILDING_DONKEYRANCH */
    Stonemine = 0x0E,   /* BUILDING_STONEMINE */
    Ironmine = 0x0F,   /* BUILDING_IRONMINE */
    Goldmine = 0x10,   /* BUILDING_GOLDMINE */
    Coalmine = 0x11,   /* BUILDING_COALMINE */
    Sulfurmine = 0x12,   /* BUILDING_SULFURMINE */
    Smeltgold = 0x13,   /* BUILDING_SMELTGOLD */
    Smeltiron = 0x14,   /* BUILDING_SMELTIRON */
    Toolsmith = 0x15,   /* BUILDING_TOOLSMITH */
    Weaponsmith = 0x16,   /* BUILDING_WEAPONSMITH */
    Vehiclehall = 0x17,   /* BUILDING_VEHICLEHALL */
    Charcoalmaker = 0x19,   /* BUILDING_CHARCOALMAKER */
    Ammomakerhut = 0x1C,   /* BUILDING_AMMOMAKERHUT */
    Shipyard = 0x1F,   /* BUILDING_SHIPYARD */
    Tequilamakerhut = 0x25,   /* BUILDING_TEQUILAMAKERHUT */
    Meadmakerhut = 0x27,   /* BUILDING_MEADMAKERHUT */
};

}

#endif
