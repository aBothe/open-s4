/* game/KeyPairRemoveKindOne.cpp - see the header (0x43FF80). */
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
