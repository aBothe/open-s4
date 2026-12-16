/**
 * @file CTransportShip.cpp
 * @brief CTransportShip: virtual slot 5 (0x468E20), the ship step and the health frame of the transport ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CTransportShip.hpp"

namespace game::simulation {

/* the ship step of the vehicle layer (thiscall, no arguments; not rebuilt) */
#define SHIP_STEP_ADDR            0x00467600u
/* the state word at +0x14 and its bit that selects the frame store (test ah, 4 = mask 0x400) */
#define TRANSPORT_STATE_OFFSET    0x14u
#define TRANSPORT_FRAME_FLAG      0x00000400u
/* the frame byte of the transport ship and the address of the returned result */
#define TRANSPORT_FRAME_BYTE      ((uint8_t *)(uintptr_t)0x00732CACu)
#define TRANSPORT_RESULT_ADDR     0x00732C98u

void *CTransportShip::StepAndSetFrame()
{
    ((void(CC_THISCALL *)(void *))(uintptr_t)SHIP_STEP_ADDR)(this);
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
