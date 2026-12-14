/* game/ReleaseObjectTasks.cpp - see the header (0x469C70). The SEH frame of the original is not reproduced. */
#include "msvc6.h"
#include "game/CEntityEvent.hpp"
#include "game/ObjectIdList.hpp"
#include "game/RemoveFromOwnerBucket.hpp"
#include "game/ReleaseObjectTasks.hpp"

namespace game::simulation {

namespace {

uint8_t *ObjectAt(void *obj)
{
    return static_cast<uint8_t *>(obj);
}

}

/* 0x469C70 (thiscall, no arguments; ret 0) */
void ReleaseObjectTasks(void *self)
{
    uint8_t *obj = ObjectAt(self);

    /* 0x526040 (cdecl, one argument): CWalking::UnregisterIfListed, called at its address */
    ((void (*)(void *))0x00526040)(self);

    int32_t pending = *reinterpret_cast<int32_t *>(obj + 0x18);
    if (pending > 0) {
        void **vtbl = *reinterpret_cast<void ***>(obj);
        ((void (CC_THISCALL *)(void *, int32_t))vtbl[50])(self, pending);
        *reinterpret_cast<int32_t *>(obj + 0x18) = 0;
    }

    const uint16_t id = *reinterpret_cast<uint16_t *>(obj + 0x08);

    CEntityEvent task{};
    task.vtbl = reinterpret_cast<void *>(0x005C2524);
    task.type = 9;
    task.sub = 0;
    task.value = static_cast<int>(id);
    task.pos = obj[0x25];
    task.tail = 0;

    NotifyObjectIdsSlot20(obj + 0x98, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task)));
    NotifyObjectIdsAndClear(obj + 0x98);

    const int32_t taskIndex = *reinterpret_cast<int32_t *>(obj + 0x30);
    /* 0x476940 (CObjectManager::RemoveFromTask) on the object manager at 0xA32A2C: called at its address (thiscall, two arguments: task, id) */
    void *manager = *reinterpret_cast<void **>(0x00A32A2C);
    ((void (CC_THISCALL *)(void *, int32_t, int32_t))0x00476940)(manager, taskIndex, static_cast<int32_t>(id));

    RemoveFromOwnerBucket(reinterpret_cast<void *>(0x00731EF8), id);

    const uint32_t owner = obj[0x20] >> 4;
    void *global = *reinterpret_cast<void **>(0x0065F01C);
    void **globalVtbl = *reinterpret_cast<void ***>(global);
    ((void (CC_THISCALL *)(void *, int32_t, uint32_t, uint32_t, int32_t))globalVtbl[11])(global, 0x17, owner, id, 0);
}

}

CC_THISCALL void S4R_ReleaseObjectTasks(void *self)
{
    game::simulation::ReleaseObjectTasks(self);
    S4R_NO_TAIL_JUMP();
}
