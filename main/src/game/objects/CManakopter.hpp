/* game/objects/CManakopter.hpp - the manakopter, a flying unit (vtable 0x5CBBE4, RTTI CManakopter; not the manakopter hall's role).
   Its damage is the virtual slot 8 (0x46FE90): an amount above the global at 0x732C68 takes the excess from the health, a
   smaller one takes 1. The global is not named yet (it is read as an int). */
#ifndef S4R_CMANAKOPTER_HPP
#define S4R_CMANAKOPTER_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CManakopter : public ObjectBase {
public:
    /* 0x46FE90 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8 of CManakopter 0x5CBBE4. */
    void TakeDamage(int amount);

    /* 0x46F830 (no arguments; ret): virtual slot 0 of CManakopter. Returns the dword at 0x0062C650 (set by the game at start-up). */
    uint32_t TypeId();

    /* 0x470590 (thiscall, no arguments; ret): virtual slot 5 of CManakopter. Returns 0. */
    int ReturnZero();

    /* 0x46EC40 (thiscall, one argument; ret 4): virtual slot 16 of CManakopter. Calls the walker helper 0x46EC70 with the argument,
       then virtual slot 30 of this with the same argument. The name is a guess until the walker is decoded. */
    void Slot16(uint32_t arg);
};

}

/* the hook entries (thiscall; ret 0 and ret 4) */
CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self);
CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self);
void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount);

#endif
