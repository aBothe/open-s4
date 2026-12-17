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

    /* 0x46CF20 (thiscall, no arguments; ret 0; virtual slot 0 of CWarShip 0x5CB250): returns the dword at the global 0x62C50C.
       Nothing else in the rebuild reads that global yet. The name is a guess. */
    uint32_t GlobalWord62C50C();

    /* 0x46D290 (thiscall, no arguments; ret 0; virtual slot 5 of CWarShip 0x5CB250): calls 0x467600 on this; when the bit 0x200 of
       +0x14 is set, stores the byte results of 0x467D30 and 0x46D1F0 (both thiscall on this, not rebuilt) at 0x732CAC and 0x732CAD.
       Returns 0x732C98. The same shape as CCatapult::Slot5. The name is a guess. */
    uint32_t Slot5();

    /* 0x46D1B0 (thiscall, one stack argument, the object pointer; ret 4; virtual slot 27 of CWarShip 0x5CB250). When the object
       has the dword +4 equal to 0x11 and +8 equal to 0xD, it calls 0x46D570 (thiscall, the low word and the signed high word of
       the dword +0x10 of the object, not rebuilt); when that returns false it calls 0x46A8F0 (thiscall, the object, not rebuilt).
       The name is a guess. */
    void Slot27(const uint8_t *object);
};

}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self);
uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self);
uint32_t CC_THISCALL S4R_CWarShip_Slot5(game::simulation::CWarShip *self);
void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object);

#endif
