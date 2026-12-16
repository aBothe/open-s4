/* game/OwnerNotify.cpp - 0x46E0D0 (see the header). */
#include "msvc6.h"
#include "game/OwnerNotify.hpp"
#include "game/CObjectList.hpp"
#include "game/ReleaseObjectTasks.hpp"

namespace game::simulation {

/* 0x46E0D0 (thiscall, no arguments; ret 0) */
void NotifyOwnerObject(void *self)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    const int32_t index = *reinterpret_cast<int32_t *>(o + 0xA8);
    if (index > 0) {
        void *obj = CObjectList::Instance()[static_cast<uint32_t>(index)];
        if (obj != nullptr) {
            void **vtbl = *reinterpret_cast<void ***>(obj);
            const uint32_t id = *reinterpret_cast<uint16_t *>(o + 8);
            ((void (CC_THISCALL *)(void *, uint32_t))vtbl[31])(obj, id);
        }
    }
    S4R_ReleaseObjectTasks(self);
}

}

CC_THISCALL void S4R_NotifyOwnerObject(void *self)
{
    game::simulation::NotifyOwnerObject(self);
    S4R_NO_TAIL_JUMP();
}
