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

/* 0x470590 (thiscall, no arguments; ret): virtual slot 5 of CManakopter. Returns 0. */
int game::simulation::CManakopter::ReturnZero()
{
    return 0;
}

/* 0x46EC40 (thiscall, one argument; ret 4): virtual slot 16 of CManakopter. The walker helper 0x46EC70 (not rebuilt) gets the argument
   first; then virtual slot 30 of this gets it too. */
void game::simulation::CManakopter::Slot16(uint32_t arg)
{
    using ArgFn = void(CC_THISCALL *)(void *, uint32_t);
    reinterpret_cast<ArgFn>(static_cast<uintptr_t>(0x0046EC70u))(this, arg);
    void *const *vtable = *reinterpret_cast<void *const *const *>(this);
    reinterpret_cast<ArgFn>(vtable[30])(this, arg);
}

void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg)
{
    self->Slot16(arg);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self)
{
    auto result = self->ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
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
