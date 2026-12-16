/* game/ReleaseObjectTasks.cpp - see the header (0x469C70). The SEH frame of the original is not reproduced. */
#include "msvc6.h"
#include "game/CEntityEvent.hpp"
#include "game/ObjectIdList.hpp"
#include "game/RemoveFromOwnerBucket.hpp"
#include "game/ReleaseObjectTasks.hpp"
#include "game/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"

namespace game::simulation {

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
    task.vtbl = reinterpret_cast<void *>(0x005C2524);
    task.event = 9;
    task.type = 0;
    task.data0 = static_cast<int>(id);
    task.data1 = self->byte25;
    task.data2 = 0;

    NotifyObjectIdsSlot20(bytes + 0x98, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    NotifyObjectIdsAndClear(bytes + 0x98);

    const int32_t slot = self->logicUpdateSlot;
    CMapObjectMgr::Current()->UnregisterFromLogicUpdate(slot, static_cast<int32_t>(id));

    RemoveFromOwnerBucket(reinterpret_cast<void *>(0x00731EF8), id);

    const uint32_t owner = self->byte20 >> 4;
    void *global = *reinterpret_cast<void **>(0x0065F01C);
    void **globalVtbl = *reinterpret_cast<void ***>(global);
    ((void (CC_THISCALL *)(void *, int32_t, uint32_t, uint32_t, int32_t))globalVtbl[11])(global, 0x17, owner, id, 0);
}

}

CC_THISCALL void S4R_ReleaseObjectTasks(game::simulation::MovingEntity *self)
{
    game::simulation::ReleaseObjectTasks(self);
    S4R_NO_TAIL_JUMP();
}
