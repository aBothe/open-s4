/* game/objects/CTransportShip_DtorBody.cpp - CTransportShip::DtorBody (0x467F00).
 * Listing: mov [ecx], 0x5CA698; jmp 0x467500 (the CShip destructor body, hooked as S4R_CShip_Dtor).
 * The CShip destructor is a ret 0 thiscall, so calling it and returning gives the same result as the tail jump. */
#include "engine/ExeImage.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CShip.hpp"

/* 0x467F00 (thiscall, no arguments; ret 0): stores the CTransportShip vtable 0x5CA698 at +0, then the ship destructor body. */
void game::simulation::CTransportShip::DtorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CA698));
    S4R_CShip_Dtor(reinterpret_cast<game::simulation::CShip *>(this)); /* 0x467500: the CShip destructor body */
}

void CC_THISCALL S4R_CTransportShip_DtorBody(game::simulation::CTransportShip *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}
