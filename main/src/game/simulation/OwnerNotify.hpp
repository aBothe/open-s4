/* game/simulation/OwnerNotify.hpp - 0x46E0D0 (thiscall, no arguments; ret 0). The owner class is not named yet, so the functions take the object
   as its MovingEntity base; what is past that base is read by the the offsets are the original's. */
#pragma once

#include "msvc6.h"

namespace game::simulation {
class MovingEntity;
}

namespace game::simulation {

/* 0x46E0D0: when the int at +0xA8 is positive and the object table (CObjectList) has an object at that index, the object's virtual
   slot 31 (+0x7C) is called with this object's id word (+8, zero-extended); then 0x469C70 (ReleaseObjectTasks)
   runs with this. The name is a guess from the behaviour. */
void NotifyOwnerObject(MovingEntity *self);

}

CC_THISCALL void S4R_NotifyOwnerObject(game::simulation::MovingEntity *self);
