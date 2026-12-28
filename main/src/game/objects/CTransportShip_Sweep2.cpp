/* game/objects/CTransportShip_Sweep2.cpp - two small CTransportShip methods of the sweep 2 (see CTransportShip.hpp). */
#include "game/objects/CTransportShip.hpp"

namespace game::simulation {

/* 0x4687E0 (thiscall, no arguments; ret 0; eax = the dword at +0xA8): mov eax, [ecx+0xA8]; ret. */
uint32_t CTransportShip::GetObjectIdA8() const
{
    return objectIdA8;
}

/* 0x468920 (thiscall, no arguments; ret 0; void): ret. A single ret with no caller in the image. */
void CTransportShip::NoOpUnreferenced()
{
}

}

uint32_t CC_THISCALL S4R_CTransportShip_GetObjectIdA8(game::simulation::CTransportShip *self)
{
    uint32_t result = self->GetObjectIdA8();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CTransportShip_NoOpUnreferenced(game::simulation::CTransportShip *self)
{
    self->NoOpUnreferenced();
    S4R_NO_TAIL_JUMP();
}
