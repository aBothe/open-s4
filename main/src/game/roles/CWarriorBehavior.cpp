/**
 * @file CWarriorBehavior.cpp
 * @brief CWarriorBehavior (RTTI, vtable 0x5CC704), the warrior-behaviour mixin embedded in the soldier at +0x30
 * @details
 *   `src/game/roles/CWarriorBehavior.cpp` (with `CWarriorBehavior.hpp`)
 *   Construct (0x47B320: the mixin's vtables 0x5CC704 and the embedded 0x778A68, the counters +8, +0xC, +0x10, +0x14 cleared; hooked). Original: the other mixin functions (see `docs/remaining-vehicles-ships.md`). Checked: checkrets 2131 hooks, 0 mismatches; seed traces identical with the hooks on and off for romans1, vikings1, mayans1 (6/6 each). The soldier constructor calls this function directly, so it runs inside the soldier's probe hits; its own thunk did not fire in these missions.
 */

/* CWarriorBehavior.cpp - CWarriorBehavior (CWarriorBehavior.hpp): 0x47B320 (the constructor). */
#include "s4.h"
#include "game/roles/CWarriorBehavior.hpp"

/* the vtable of the sub-object at +4 of the mixin (its class is not known) */
#define WARRIOR_EMBEDDED_VTABLE 0x00778A68
/* the vtable of the mixin itself (RTTI CWarriorBehavior) */
#define WARRIOR_BEHAVIOR_VTABLE 0x005CC704

namespace game {
namespace roles {

/* 0x47B320 (thiscall, no arguments; ret 0; returns this) */
CWarriorBehavior *CWarriorBehavior::Construct()
{
    char *s = reinterpret_cast<char *>(this);
    *(uint32_t *)(s + 0x08) = 0;
    *(uint32_t *)(s + 0x0C) = 0;
    *(uint32_t *)(s + 0x10) = 0;
    *(uint32_t *)(s + 0x14) = 0;
    *(void **)(s + 0x04) = (void *)WARRIOR_EMBEDDED_VTABLE;
    *(void **)s = (void *)WARRIOR_BEHAVIOR_VTABLE;
    return this;
}

}
}

/* the hook thunk (thiscall; this in ecx, no arguments, the callee's ret 0) */
CC_THISCALL game::roles::CWarriorBehavior *S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self)
{
    return self->Construct();
}
