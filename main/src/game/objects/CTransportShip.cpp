/**
 * @file CTransportShip.cpp
 * @brief CTransportShip: virtual slot 5 (0x468E20), the ship step and the health frame of the transport ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CTransportShip.hpp"

namespace game::simulation {

/* the state word at +0x14 and its bit that selects the frame store (test ah, 4 = mask 0x400) */
#define TRANSPORT_STATE_OFFSET    0x14u
#define TRANSPORT_FRAME_FLAG      0x00000400u
/* the frame byte of the transport ship and the address of the returned result */
#define TRANSPORT_FRAME_BYTE      ((uint8_t *)(uintptr_t)0x00732CACu)
#define TRANSPORT_RESULT_ADDR     0x00732C98u

void *CTransportShip::StepAndSetFrame()
{
    Step();
    const uint32_t state = *(const uint32_t *)((const uint8_t *)this + TRANSPORT_STATE_OFFSET);
    if (state & TRANSPORT_FRAME_FLAG) {
        *TRANSPORT_FRAME_BYTE = (uint8_t)HealthFrame();
    }
    return (void *)(uintptr_t)TRANSPORT_RESULT_ADDR;
}

}

void *CC_THISCALL S4R_CTransportShip_StepAndSetFrame(game::simulation::CTransportShip *self)
{
    void *result = self->StepAndSetFrame();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x467ED0 (slot 0): mov eax, [0x62C30C]; ret. The argument is not used. */
uint32_t game::simulation::CTransportShip::ReadGlobal62C30C()
{
    return GAME_VAR(uint32_t, 0x0062C30Cu);
}

uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self)
{
    (void)self;
    auto r = game::simulation::CTransportShip::ReadGlobal62C30C();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x467EE0 (slot 2): the deleting destructor. Sets the vtable to 0x5CA698 (as 0x467F00 does), then the ship destructor,
   then frees through 0x468510 when bit 0 is set. */
game::simulation::CTransportShip *game::simulation::CTransportShip::DeletingDestructor(unsigned flags)
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005CA698u));
    this->CShip::~CShip();
    if (flags & 1u) {
        ((void(CC_CDECL *)(void *))(uintptr_t)0x00468510u)(this);
    }
    return this;
}

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags)
{
    auto r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
