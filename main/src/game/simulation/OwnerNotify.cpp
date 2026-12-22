/**
 * @file OwnerNotify.cpp
 * @brief game::simulation::NotifyOwnerObject (0x46E0D0)
 * @details
 *   NotifyOwnerObject (0x46E0D0, thiscall, no arguments, ret 0; a name guess; the owner class is not named): when the
 *   int at +0xA8 is positive and the object table (CObjectList) has an object at that index, its virtual slot 31 (+0x7C) is
 *   called with this object's id word (+8). Then the original 0x469C70 (not rebuilt; SEH-framed; calls the EntityTask
 *   vtable 0x5C2524, the open discrepancy) runs with this.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates; the slot-31 path may not run in romans1.
 */
#include "msvc6.h"
#include "game/simulation/OwnerNotify.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/tasks/ReleaseObjectTasks.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/CCart.hpp"

namespace game::simulation {

/* 0x46E0D0 (thiscall, no arguments; ret 0) */
void NotifyOwnerObject(MovingEntity *self)
{
    /* objectIdA8 of the cart layout (CCatapult shares it) */
    const int32_t index = static_cast<int32_t>(static_cast<const CCart *>(self)->objectIdA8);
    if (index > 0) {
        void *obj = CObjectList::Instance()[static_cast<uint32_t>(index)];
        if (obj != nullptr) {
            void **vtbl = *reinterpret_cast<void ***>(obj);
            const uint32_t id = self->id;
            ((void (CC_THISCALL *)(void *, uint32_t))vtbl[31])(obj, id);
        }
    }
    S4R_ReleaseObjectTasks(self);
}

}

CC_THISCALL void S4R_NotifyOwnerObject(game::simulation::MovingEntity *self)
{
    game::simulation::NotifyOwnerObject(self);
    S4R_NO_TAIL_JUMP();
}
