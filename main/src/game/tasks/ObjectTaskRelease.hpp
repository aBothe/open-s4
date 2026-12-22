/* game/tasks/ObjectTaskRelease.hpp - two thiscall functions (one argument: the id; ret 4) that remove an id's pair from the owner's
   table (KeyPairRemove, 0x43D230). Their owner class is not named yet, so the owner is void *. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x4408F0 (thiscall, the id; ret 4): removes the pair (id, 2); then the owner's dword +0x284 and +0x28C are cleared and the
   byte +0x288 is cleared */
void ClearTaskPairTwo(void *self, unsigned id);

/* 0x441140 (thiscall, the id; ret 4): removes the pair (id, 3) */
void RemoveTaskPairThree(void *self, unsigned id);

}

CC_THISCALL void S4R_ObjectTaskRelease_ClearPairTwo(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskRelease_RemovePairThree(void *self, unsigned id);
