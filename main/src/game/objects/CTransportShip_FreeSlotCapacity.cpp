/* game/objects/CTransportShip_FreeSlotCapacity.cpp - CTransportShip::FreeSlotCapacity (0x4686F0).
 * Listing: eax = 0; for the eight elements at +0xC0 (12 bytes each): if the key (dword +0) is 0, eax += 8. ret.
 * The name is a guess: the room of the free cargo slots, 8 per free element. */
#include "game/objects/CTransportShip.hpp"

/* 0x4686F0 (thiscall, no arguments; ret 0; returns eax). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::FreeSlotCapacity() const
{
    uint32_t room = 0;
    for (const TransportCargo &slot : cargo)
    {
        if (slot.key == 0)
            room += 8u;
    }
    return room;
}

uint32_t CC_THISCALL S4R_CTransportShip_FreeSlotCapacity(game::simulation::CTransportShip *self)
{
    const uint32_t result = self->FreeSlotCapacity();
    S4R_NO_TAIL_JUMP();
    return result;
}
