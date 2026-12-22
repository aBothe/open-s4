/* game/tasks/KeyPairRemoveKindOne.hpp - 0x43FF80 (thiscall, one stack argument: the id; ret 4): KeyPairRemove(self, id, 1), and the
   result of that call is left in eax (the original does not change it). It is the kind 1 branch of RemoveKindPair (0x43C6B0);
   the callee is 0x43D230 (KeyPairRemove, hooked). Owner not named. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

bool KeyPairRemoveKindOne(void *self, uint32_t id);

}

CC_THISCALL bool S4R_KeyPairRemoveKindOne(void *self, uint32_t id);
