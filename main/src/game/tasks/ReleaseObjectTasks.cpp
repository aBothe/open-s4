/**
 * @file ReleaseObjectTasks.cpp
 * @brief game::tasks::ReleaseObjectTasks (0x469C70): the release of an object's tasks
 * @details
 *   ReleaseObjectTasks (0x469C70, thiscall, no arguments; ret 0; the SEH frame is not reproduced). Walks 0x526040 on the
 *   object; a pending value at +0x18 goes to vtable slot 50; a type 9 task goes to the list at +0x98, which is then
 *   cleared; then UnregisterFromLogicUpdate (0x476940), RemoveFromOwnerBucket, and virtual slot 11 of the global at
 *   0x65F01C. The class name is not known.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 7 lines, 6 compared, 0 different); random-map runs
 *   through. Verified by reading and the gates; the release may not run in romans1.
 */
#include "msvc6.h"
#include "util/BlockPool.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"
#include "game/tasks/ReleaseObjectTasks.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/ai/CAIMain.hpp"

using game::simulation::CMapObjectMgr;
using game::simulation::MovingEntity;
using game::simulation::NotifyObjectIdsAndClear;
using game::simulation::NotifyObjectIdsSlot20;
using game::simulation::RemoveFromOwnerBucket;

namespace game::tasks {

/* 0x469C70 (thiscall, no arguments; ret 0) */
void ReleaseObjectTasks(MovingEntity *self)
{
    uint8_t *bytes = reinterpret_cast<uint8_t *>(self);   /* for the list at +0x98, past MovingEntity */

    /* 0x526040 (cdecl, one argument): CWalking::UnregisterIfListed */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(self));

    const int32_t pending = static_cast<int>(self->pos);
    if (pending > 0) {
        void **vtbl = *reinterpret_cast<void ***>(self);
        ((void (CC_THISCALL *)(void *, int32_t))vtbl[50])(self, pending);
        *reinterpret_cast<int32_t *>(&self->pos) = 0;
    }

    const uint16_t id = self->id;

    CEntityEvent task{};
    task.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524));
    task.event = 9;
    task.type = 0;
    task.data0 = static_cast<int>(id);
    task.data1 = self->byte25;
    task.data2 = 0;

    NotifyObjectIdsSlot20(bytes + 0x98, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    NotifyObjectIdsAndClear(bytes + 0x98);

    const int32_t slot = self->logicUpdateSlot;
    CMapObjectMgr::Current()->UnregisterFromLogicUpdate(slot, static_cast<int32_t>(id));

    RemoveFromOwnerBucket(static_cast<void *>(&util::BlockPool::Instance()), id);

    const uint32_t owner = self->Player();
    void *global = game::ai::CAIMain::Current();
    void **globalVtbl = *reinterpret_cast<void ***>(global);
    ((void (CC_THISCALL *)(void *, int32_t, uint32_t, uint32_t, int32_t))globalVtbl[11])(global, 0x17, owner, id, 0);
}

}

CC_THISCALL void S4R_ReleaseObjectTasks(game::simulation::MovingEntity *self)
{
    game::tasks::ReleaseObjectTasks(self);
    S4R_NO_TAIL_JUMP();
}
