/* game/tasks/ArmTask.hpp - 0x440920 (thiscall, three stack arguments; ret 0xC; bool). The owner (`self`, with the KeyPair table at +0x2A0 and
   the word at +0x290) is not named yet, so it is taken as void *. The name is a guess from the behaviour. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x440920: refuses when the KeyPair count of (3, flag) is nonzero or +0x290 is set. Chooses the object `chosen`: when
   HasPendingOrCellIdFour(self, target) is false, FindNearestObject(4, 5, byte+0x20 >> 4, the packed position of target) (the
   nearest of kinds 2 and 4); otherwise the object of PendingOrCellIdFour (or self when that id is 0). Refuses when chosen is null
   or its +0x138 is set. Refuses unless AStarTiling::FindPath finds a path from chosen to target or from target to second.
   Then: KeyPairAdd(self, chosen's id, 3, flag); chosen: SetObjectIdB(target's id), SetObjectIdA(second's id), SetPending138(2).
   Pending: SetFlag128(0), NotifyBuildings, SetFlag13D(flag). Otherwise: +0x12C = chosen's position, SetFlag128(1), SetFlag12A(0),
   the CEntityEvent {vtable 0x5C2524, type 0x11, sub 0xD, value 0, position of target, 0} through chosen's vtable slot 20, then
   SetFlag13D(flag). Returns true. The original's SEH frame is not reproduced: the body has no destructor calls. */
bool ArmTask(void *self, void *target, void *second, uint8_t flag);

}

CC_THISCALL bool S4R_ArmTask(void *self, void *target, void *second, unsigned flag);
