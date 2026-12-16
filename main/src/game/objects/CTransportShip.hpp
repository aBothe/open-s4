/* game/objects/CTransportShip.hpp - the transport ship of the map (vtable 0x5CA698; a vehicle of the ship family, so a CVehicle).
   Its virtual slot 5 (0x468E20) runs the ship step 0x467600 (not rebuilt), then, when the state word at +0x14 has bit 10 (mask 0x400)
   set, stores the health frame (CVehicle::HealthFrame) in the byte at 0x732CAC; it returns the address 0x732C98. The inheritance from
   CVehicle is taken from the ship family's place in the vehicle layer, the layout of the ship's own fields is not decoded. */
#ifndef S4R_CTRANSPORTSHIP_HPP
#define S4R_CTRANSPORTSHIP_HPP

#include "msvc6.h"
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

class CTransportShip : public CVehicle {
public:
    /* 0x468E20 (thiscall, no arguments; ret 0): virtual slot 5 of CTransportShip 0x5CA698. Calls the ship step 0x467600 with this,
       then, when the state word at +0x14 has mask 0x400 set, stores the low byte of HealthFrame() at 0x732CAC. Returns 0x732C98
       (the address of a result the caller reads; its name is not known). */
    void *StepAndSetFrame();
};

}

/* the hook entry (thiscall; ret 0) */
void *CC_THISCALL S4R_CTransportShip_StepAndSetFrame(game::simulation::CTransportShip *self);

#endif
