/* game/MapObjectMgrKill.hpp - 0x476070 (CMapObjectMgr::Kill, thiscall, two stack arguments: the object id and the attacker; ret 8). */
#ifndef S4R_MAPOBJECTMGRKILL_HPP
#define S4R_MAPOBJECTMGRKILL_HPP

#include "msvc6.h"

namespace game {
/* 0x476070: marks the object CObjectList::Instance()[id] as killed and records the event (the trace line, the statistics when the attacker
   is set, the owned members released) and pushes the id onto the event record of the manager's ring. */
void KillObjectMgr(void *mgr, uint32_t id, int attacker);
}

void CC_THISCALL S4R_MapObjectMgrKill(void *mgr, uint32_t id, int attacker);

#endif
