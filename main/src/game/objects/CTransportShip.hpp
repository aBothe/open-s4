/* game/objects/CTransportShip.hpp - the transport ship of the map (vtable 0x5CA698; a vehicle of the ship family, so a CVehicle).
   Its virtual slot 5 (0x468E20) runs the ship step 0x467600 (not rebuilt), then, when the state word at +0x14 has bit 10 (mask 0x400)
   set, stores the health frame (CVehicle::HealthFrame) in the byte at 0x732CAC; it returns the address 0x732C98. The inheritance from
   CVehicle is taken from the ship family's place in the vehicle layer, the layout of the ship's own fields is not decoded. */
#ifndef S4R_CTRANSPORTSHIP_HPP
#define S4R_CTRANSPORTSHIP_HPP

#include "msvc6.h"
#include "game/objects/CShip.hpp"

namespace game::simulation {

class CTransportShip : public CShip {
public:
    /* 0x468E20 (thiscall, no arguments; ret 0): virtual slot 5 of CTransportShip 0x5CA698. Calls the ship step 0x467600 with this,
       then, when the state word at +0x14 has mask 0x400 set, stores the low byte of HealthFrame() at 0x732CAC. Returns 0x732C98
       (the address of a result the caller reads; its name is not known). */
    void *StepAndSetFrame();

    /* 0x467ED0 (thiscall, no arguments; ret 0; CTransportShip vtable slot 0): returns the dword of the global 0x62C30C. The
       global is unnamed; the name is a guess, as for CCart::ReadGlobal62C114. */
    static uint32_t ReadGlobal62C30C();

    /* 0x467EE0 (thiscall, one argument: the flags, bit 0 frees; ret 4; slot 2): the deleting destructor. The vtable is set to
       CTransportShip 0x5CA698, the ship destructor 0x467500 (CShip::~CShip) runs, and bit 0 frees the object through the
       allocator's free path 0x468510 (called at its address, as the original does). Returns this. */
    CTransportShip *DeletingDestructor(unsigned flags);
};

}

/* the hook entries (thiscall) */
void *CC_THISCALL S4R_CTransportShip_StepAndSetFrame(game::simulation::CTransportShip *self);
uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self);
game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags);

#endif
