/* game/tasks/ObjectTaskRelease.cpp - ClearTaskPairTwo (0x4408F0) and RemoveTaskPairThree (0x441140), thiscall, the id (ret 4).
   ClearTaskPairTwo removes the pair (id, 2) with KeyPairRemove (0x43D230), then clears the owner dword +0x284, the byte +0x288 and the
   dword +0x28C. RemoveTaskPairThree removes the pair (id, 3). The original passes the caller's `this` through to KeyPairRemove, so the
   removal runs on the same owner. Their callers are not identified yet. Checked: checkrets 0 mismatches; romans1 identical (6 of 6);
   random-map runs through. */
#include "msvc6.h"
#include "game/tasks/ObjectTaskRelease.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"

namespace game::tasks {

/* 0x4408F0 (thiscall, the id; ret 4) */
void ClearTaskPairTwo(void *self, unsigned id)
{
    KeyPairRemove(self, id, 2);
    auto &role = *static_cast<game::roles::buildings::CTradingBuildingRole *>(self);
    role.donkeyTargetId = 0;
    role.hasDonkeyTarget = 0;
    role.secondDonkeyTargetId = 0;
}

/* 0x441140 (thiscall, the id; ret 4) */
void RemoveTaskPairThree(void *self, unsigned id)
{
    KeyPairRemove(self, id, 3);
}

}

CC_THISCALL void S4R_ObjectTaskRelease_ClearPairTwo(void *self, unsigned id)
{
    game::tasks::ClearTaskPairTwo(self, id);
}

CC_THISCALL void S4R_ObjectTaskRelease_RemovePairThree(void *self, unsigned id)
{
    game::tasks::RemoveTaskPairThree(self, id);
}
