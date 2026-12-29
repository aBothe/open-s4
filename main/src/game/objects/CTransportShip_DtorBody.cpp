/* game/objects/CTransportShip_DtorBody.cpp - CTransportShip::DtorBody (0x467F00).
 * Listing: mov [ecx], 0x5CA698; jmp 0x467500 (the CShip destructor body, hooked as S4R_CShip_Dtor).
 * The CShip destructor is a ret 0 thiscall, so calling it and returning gives the same result as the tail jump. */
#include "game/objects/CTransportShip.hpp"

/* 0x467F00 (thiscall, no arguments; ret 0): the destructor; the transport ship adds nothing to the ship's. */
void game::simulation::CTransportShip::DtorBody()
{
    this->CTransportShip::~CTransportShip();
}

void CC_THISCALL S4R_CTransportShip_DtorBody(game::simulation::CTransportShip *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}
