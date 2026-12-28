/* game/objects/CTransportShip_ArmCargoDrain.cpp - CTransportShip::ArmCargoDrain (0x468EC0).
 * Listing: xor eax,eax; mov [ecx+0xBD],al; mov [ecx+0x120],eax; or [ecx+0x14],0x30000; ret.
 * The name is a guess: it sets the drain bits that DrainAllKeys (0x468A60) clears again.
 * eax is 0 at the ret, so the hook returns 0. */
#include "game/objects/CTransportShip.hpp"

/* 0x468EC0 (thiscall, no arguments; ret 0; eax = 0 at the ret). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::ArmCargoDrain()
{
    signedCountMode = 0;
    targetIdSelector = 0;
    AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
}

uint32_t CC_THISCALL S4R_CTransportShip_ArmCargoDrain(game::simulation::CTransportShip *self)
{
    self->ArmCargoDrain();
    S4R_NO_TAIL_JUMP();
    return 0u;
}
