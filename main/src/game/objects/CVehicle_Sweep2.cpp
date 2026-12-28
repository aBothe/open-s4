/* game/objects/CVehicle_Sweep2.cpp - one small CVehicle method of the sweep 2 (see CVehicle.hpp). */
#include "game/objects/CVehicle.hpp"

namespace game::simulation {

/* 0x469D60 (thiscall, no arguments; ret 0; eax = 1): mov eax, 1; ret. No caller in the image. */
uint32_t CVehicle::ReturnsOneUnreferenced()
{
    return 1;
}

}

uint32_t CC_THISCALL S4R_CVehicle_ReturnsOneUnreferenced(game::simulation::CVehicle *self)
{
    uint32_t result = self->ReturnsOneUnreferenced();
    S4R_NO_TAIL_JUMP();
    return result;
}
