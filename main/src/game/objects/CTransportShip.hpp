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

    /* 0x4682C0 (thiscall, one argument: the stream; ret 4; slot 1): the save side of the transport ship. CShip::Write runs first
       (CShip::Write, 0x4675A0). Then each field is written as ' ' value ' ': the version 4 (unsigned), the ints at +0xA8, +0xAC,
       +0xB0, the bool +0xB4, the bool +0xB5, the int +0xB8, the byte +0xBC as an int, eight elements of 12 bytes from +0xC0 (each
       element writes its fields +4, +8, +0 as ints), the bool +0xBD, the int +0x120 and the bool +0x124. The field names are
       guesses; the layout is taken from the disassembly. */
    void Write(msvc6::OStream &stream);

    /* 0x468D40 (thiscall, no arguments; ret 0; slot 47): the ship's record step. CShip::ApplyCurrentRecord (0x4677B0) runs
       first, then the kind byte at +0x67 is copied to the byte at +0xBC. The name is a guess from the two steps. */
    void ApplyCurrentRecordAndCopyKind();

    /* 0x468CF0 (thiscall, one argument: the event; ret 4; CTransportShip vtable slot 27). For an event of type 9 or 7, the event's
       data0 is compared with the int at +0xA8, and when equal the helper 0x4687F0 runs; then it is compared with the int at +0xAC,
       and when equal the helper 0x4688C0 runs. Then the ship's event handler (CShip::HandleEvent, 0x46A8F0) runs with the event. The
       helpers are not rebuilt; they are called at their addresses. The name is a guess. */
    void HandleEvent(const game::simulation::CEntityEvent *ev);
};

}

/* the hook entries (thiscall) */
void *CC_THISCALL S4R_CTransportShip_StepAndSetFrame(game::simulation::CTransportShip *self);
uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self);
game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags);
void CC_THISCALL S4R_CTransportShip_Write(game::simulation::CTransportShip *self, msvc6::OStream *stream);
void CC_THISCALL S4R_CTransportShip_ApplyCurrentRecordAndCopyKind(game::simulation::CTransportShip *self);
void CC_THISCALL S4R_CTransportShip_HandleEvent(game::simulation::CTransportShip *self, const game::simulation::CEntityEvent *ev);

#endif
