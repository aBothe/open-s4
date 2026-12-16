/* game/objects/CFerryShip.hpp - the ferry ship of the map (vtable 0x5CA328; a vehicle of the ship family, so a CVehicle).
   Its virtual slot 5 (0x466E00) runs the ship step 0x467600 (not rebuilt), then, when the state word at +0x14 has bit 9 (mask 0x200)
   set, stores the health frame (CVehicle::HealthFrame) in the byte at 0x732CAC; it returns the address 0x732C98. The inheritance from
   CVehicle is taken from the ship family's place in the vehicle layer, the layout of the ship's own fields is not decoded. */
#ifndef S4R_CFERRYSHIP_HPP
#define S4R_CFERRYSHIP_HPP

#include "msvc6.h"
#include "game/objects/CShip.hpp"

namespace game::simulation {

class CFerryShip : public CShip {
public:
    /* 0x464EE0 (thiscall, no arguments; ret 0): virtual slot 0 of CFerryShip 0x5CA328. Returns the dword of the global 0x62C2B8
       (its initial value is -1; the global is the ferry's type id, the transport ship's is 0x62C30C). */
    uint32_t TypeId();

    /* 0x464F10 (thiscall, no arguments; ret): the ferry's base destructor. Stores the ferry vtable (0x5CA328), frees the block at
       +0xB4 with 0x5AFEF6 (cdecl), clears the dwords at +0xB4, +0xB8 and +0xBC, then calls the ship base destructor 0x467500 (not
       rebuilt; called by address). The deleting destructor 0x464EF0 calls it first. */
    void BaseDestructor();

    /* 0x466E00 (thiscall, no arguments; ret 0): virtual slot 5 of CFerryShip 0x5CA328. Calls the ship step 0x467600 with this,
       then, when the state word at +0x14 has mask 0x200 set, stores the low byte of HealthFrame() at 0x732CAC. Returns 0x732C98
       (the address of a result the caller reads; its name is not known). */
    void *StepAndSetFrame();
};

}

/* the hook entry (thiscall; ret 0) */
void *CC_THISCALL S4R_CFerryShip_StepAndSetFrame(game::simulation::CFerryShip *self);
uint32_t CC_THISCALL S4R_CFerryShip_TypeId(game::simulation::CFerryShip *self);
void CC_THISCALL S4R_CFerryShip_BaseDestructor(game::simulation::CFerryShip *self);

#endif
