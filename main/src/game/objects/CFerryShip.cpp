/**
 * @file CFerryShip.cpp
 * @brief CFerryShip: virtual slot 5 (0x466E00), the ship step and the health frame of the ferry ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CFerryShip.hpp"

namespace game::simulation {

/* the ship step of the vehicle layer (thiscall, no arguments; not rebuilt) */
#define FERRY_SHIP_STEP_ADDR      0x00467600u
/* the state word at +0x14 and its bit that selects the frame store (test ah, 2 = mask 0x200) */
#define FERRY_STATE_OFFSET        0x14u
#define FERRY_FRAME_FLAG          0x00000200u
/* the frame byte of the ferry ship and the address of the returned result */
#define FERRY_FRAME_BYTE          ((uint8_t *)(uintptr_t)0x00732CACu)
#define FERRY_RESULT_ADDR         0x00732C98u

void *CFerryShip::StepAndSetFrame()
{
    ((void(CC_THISCALL *)(void *))(uintptr_t)FERRY_SHIP_STEP_ADDR)(this);
    const uint32_t state = *(const uint32_t *)((const uint8_t *)this + FERRY_STATE_OFFSET);
    if (state & FERRY_FRAME_FLAG) {
        *FERRY_FRAME_BYTE = (uint8_t)HealthFrame();
    }
    return (void *)(uintptr_t)FERRY_RESULT_ADDR;
}

}

void *CC_THISCALL S4R_CFerryShip_StepAndSetFrame(game::simulation::CFerryShip *self)
{
    void *result = self->StepAndSetFrame();
    S4R_NO_TAIL_JUMP();
    return result;
}
