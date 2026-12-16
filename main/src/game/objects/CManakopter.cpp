/**
 * @file CManakopter.cpp
 * @brief CManakopter
 * @details
 *   `src/game/objects/CManakopter.cpp` (with `CManakopter.hpp`)
 *   CManakopter::TakeDamage (0x46FE90, virtual slot 8 of 0x5CBBE4). Calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 */
#include "s4.h"
#include "game/objects/CManakopter.hpp"

namespace game::simulation {

/* the threshold global of the manakopter's damage (0x732C68; its name is not known yet) */
#define MANAKOPTER_DAMAGE_THRESHOLD_GLOBAL ((int *)(uintptr_t)0x00732C68)

/* 0x46FE90: an amount above the threshold takes the excess from the health; otherwise 1 is taken */
void CManakopter::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    int threshold = *MANAKOPTER_DAMAGE_THRESHOLD_GLOBAL;
    if (amount > threshold) {
        SubHealth(amount - threshold);
    } else {
        SubHealth(1);
    }
}

/* 0x46F830 (no arguments; ret): virtual slot 0 of CManakopter. Returns the dword at 0x0062C650, which the game sets at start-up
   (it reads 0xFFFFFFFF until then). The global is not named yet, so the method is named after the slot's result. */
uint32_t CManakopter::TypeId()
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(0x0062C650u));
}

}

CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}
