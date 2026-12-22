/* game/tasks/ReleaseObjectTasks.hpp - 0x469C70 (thiscall, no arguments; ret 0; SEH-framed in the original, the frame is not reproduced:
   the body has no destructor calls, so the frame only guards the exceptions of the calls below).
   Releases an object's tasks: the walking of CWalking::UnregisterIfListed (0x526040) on the object; a pos (+0x18)
   above 0 is handed to its vtable slot 50 and cleared; a task of type 9 (sub 0, value = the object id, pos = byte +0x25, tail 0)
   is sent to every object of the list at +0x98 (slot 20, NotifyObjectIdsSlot20), and the list is cleared (NotifyObjectIdsAndClear);
   the object is then removed from its task list (CMapObjectMgr::UnregisterFromLogicUpdate, 0x476940, with task = the dword at +0x30),
   from its owner's bucket (RemoveFromOwnerBucket on 0x731EF8), and virtual slot 11 of the global at 0x65F01C is called with
   (0x17, owner, id, 0), owner = byte +0x20 >> 4. The class name is not known; the caller is NotifyOwnerObject (0x46E0D0). */
#pragma once

#include "msvc6.h"

namespace game::simulation {
class MovingEntity;
}

namespace game::tasks {

void ReleaseObjectTasks(simulation::MovingEntity *self);

}

CC_THISCALL void S4R_ReleaseObjectTasks(game::simulation::MovingEntity *self);
