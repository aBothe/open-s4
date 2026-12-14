/* game/ObjectTaskRelease.cpp - 0x4408F0 and 0x441140 (see the header). The original passes the caller's `this` through to
   KeyPairRemove, so the removal runs on the same owner. */
#include "s4.h"
#include "game/ObjectTaskRelease.hpp"
#include "game/KeyPairList.hpp"

namespace game::simulation {

/* 0x4408F0 (thiscall, the id; ret 4) */
void ClearTaskPairTwo(void *self, unsigned id)
{
    KeyPairRemove(self, id, 2);
    uint8_t *s = static_cast<uint8_t *>(self);
    *reinterpret_cast<uint32_t *>(s + 0x284) = 0;
    s[0x288] = 0;
    *reinterpret_cast<uint32_t *>(s + 0x28C) = 0;
}

/* 0x441140 (thiscall, the id; ret 4) */
void RemoveTaskPairThree(void *self, unsigned id)
{
    KeyPairRemove(self, id, 3);
}

}

CC_THISCALL void S4R_ObjectTaskRelease_ClearPairTwo(void *self, unsigned id)
{
    game::simulation::ClearTaskPairTwo(self, id);
}

CC_THISCALL void S4R_ObjectTaskRelease_RemovePairThree(void *self, unsigned id)
{
    game::simulation::RemoveTaskPairThree(self, id);
}
