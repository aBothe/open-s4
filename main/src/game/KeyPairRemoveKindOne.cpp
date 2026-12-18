/**
 * @file KeyPairRemoveKindOne.cpp
 * @brief game::simulation::KeyPairRemoveKindOne (0x43FF80)
 * @details
 *   KeyPairRemoveKindOne (0x43FF80, thiscall, one argument: the id; ret 4) is KeyPairRemove(self, id, 1); its bool
 *   result stays in eax. It is the kind 1 branch of RemoveKindPair (0x43C6B0). The owner is not named.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates.
 */
#include "msvc6.h"
#include "game/KeyPairList.hpp"
#include "game/KeyPairRemoveKindOne.hpp"

namespace game::simulation {

/* 0x43FF80 (thiscall, one stack argument; ret 4) */
bool KeyPairRemoveKindOne(void *self, uint32_t id)
{
    return KeyPairRemove(self, id, 1u);
}

}

CC_THISCALL bool S4R_KeyPairRemoveKindOne(void *self, uint32_t id)
{
    bool result = game::simulation::KeyPairRemoveKindOne(self, id);
    S4R_NO_TAIL_JUMP();
    return result;
}
