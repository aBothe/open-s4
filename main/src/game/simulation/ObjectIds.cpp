/**
 * @file ObjectIds.cpp
 * @brief two lookups by object id in the shared object list (CObjectList)
 * @details
 *   `FlyingEntityOfId` 0x46F3D0 (stdcall, one argument, ret 4: the object of the id when its `kind` is `ObjectKind::FlyingEntity`, else null; used by the logic step of CSlaveRole 0x45A600). `ReleaseObjectInCell` 0x45B000 (stdcall, one argument, ret 4; a guess of its job: sets flag 0x100 at +0x14 when the flag 0x8000 is clear and the cell word is the object's id, then `CMapObjectMgr::Current()->Kill(id, 0)`; callers 0x45A7EA in the logic step of CSlaveRole and 0x45ACBD). Checked: stack check 2172 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, 0 non-probe exceptions; neither logged in that save, verified by stack check and reading only.
 */

#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/simulation/ObjectIds.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* 0x46F3D0 (one argument: the id; ret 4). The object of the table at the id, when its kind byte (+0x0A) is FlyingEntity */
ObjectBase *FlyingEntityOfId(int id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind == ObjectKind::FlyingEntity)
        return obj;
    return nullptr;
}

/* 0x45B000 (stdcall, one argument; ret 4). The cell word of the object's cell is GAME_VAR at 0x681E08 (one word per cell) */
void ReleaseObjectInCell(ObjectBase *obj)
{
    if (obj->HasNoFlag(ObjectFlags::Held)) {
        unsigned cell = obj->CellIndex();
        if (::game::map::Landscape::Get().CellWords()[cell] == obj->id)
            obj->AddFlag(ObjectFlags::Visible);
    }
    game::simulation::CMapObjectMgr::Current()->Kill(obj->id, 0);
}

}

/* the hook entries */
void *CC_STDCALL S4R_FlyingEntityOfId(int id) { return game::simulation::FlyingEntityOfId(id); }
void CC_STDCALL S4R_ReleaseObjectInCell(game::simulation::ObjectBase *obj) { game::simulation::ReleaseObjectInCell(obj); }
