/* game/objects/SelectionMark.hpp - SelectionMark: DrawRecord::selectionMark, the mark drawn over a selected object. */
#ifndef S4R_GAME_OBJECTS_SELECTIONMARK_HPP
#define S4R_GAME_OBJECTS_SELECTIONMARK_HPP

#include <stdint.h>

namespace game::simulation {

/* The values of the draw functions and of the settler roles' slot 27; the names follow who sets them. */
enum class SelectionMark : uint8_t {
    None                 = 0x00,
    Settler              = 0x01,   /* also a soldier of the first level */
    Ship                 = 0x1B,   /* and the player's manacopters (not in the original) */
    Building             = 0x1C,
    LandVehicle          = 0x49,   /* carts and war machines */
    ShipAuxiliary        = 0x59,   /* the Auxiliary marks: ObjectFlags::SelectedAux */
    LandVehicleAuxiliary = 0x5A,
    SettlerAuxiliary     = 0x5B,
    SoldierSecondLevel   = 0x5C,
    SoldierThirdLevel    = 0x5D,
    Priest               = 0x5E,
    SquadLeader          = 0x5F,
};

}

#endif
