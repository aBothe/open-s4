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

    /* 0x470570 (thiscall, one argument; ret 4): virtual slot 28 of CManakopter. Sets bit 2 and clears bit 1 of the word at +0x50,
       then calls 0x46EC20 (thiscall, one argument, not rebuilt; it adds the object's id to the walker list at +0x54). */
    void Slot28(uint32_t arg);

    /* 0x46EC60 (thiscall, one argument; ret 4): virtual slot 29 of CManakopter. Passes the argument to 0x47A240 (thiscall, not
       rebuilt) on the walker list at +0x54, which calls virtual slot 20 of each walker with the argument. The name is a guess. */
    void NotifyWalkers(uint32_t arg);
};

}

/* the hook entries (thiscall; ret 0 and ret 4) */
CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self);
CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self);
void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_Slot28(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_NotifyWalkers(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount);

#endif
