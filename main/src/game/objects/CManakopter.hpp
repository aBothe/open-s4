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
};

}

/* the hook entry (thiscall; ret 4) */
void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount);

#endif
