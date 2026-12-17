/* game/objects/CWarShip.hpp - the warship (RTTI CWarShip, primary vtable 0x5CB250, derived from CVehicle; the mixin sub-object
   at +0xB0 is CWarShipMixin, see CWarShipMixin.hpp). PARTIAL: only the virtual slot 55 is rebuilt here; the rest of the class,
   including the constructor, the deleting destructor (slot 2, 0x46CF40) and the slot 36 and 47 routines, is not. */
#ifndef S4R_CWARSHIP_HPP
#define S4R_CWARSHIP_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CWarShip : public CVehicle {
public:
    /* 0x46CF30 (thiscall, no arguments; ret 0; virtual slot 55 of CWarShip 0x5CB250): returns 4, the same class constant as
       CCatapult::ConstantFour (virtual slot 57 of the catapult). */
    uint32_t ClassConstant();
};

}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self);

#endif
