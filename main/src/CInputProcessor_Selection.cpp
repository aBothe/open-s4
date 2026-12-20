/**
 * @file CInputProcessor_Selection.cpp
 * @brief game::CInputProcessor, the selection part: RemoveId (0x4AF230)
 * @details
 *   `src/CInputProcessor_Selection.cpp` (with `CInputProcessor.hpp`)
 *   The selection is part of the input processor object at 0x794B98: the mode at +0x50 and the vector of the selected
 *   object ids at +0x70 (first +0x74, last +0x78).
 *   RemoveId (0x4AF230, thiscall, the id; ret 4, hooked): an id above zero clears bits 0x200 and 0x400 of the object's flags
 *   (+0x14) when the object exists; the first matching id is removed from the vector (the later ids shift down); when the
 *   vector is then empty, the originals 0x4AF340 (with 0) and 0x4AF560 run.
 *   Boundary (original): 0x4AF340 (an EH-framed helper, with a try frame) and 0x4AF560. Callers rebuilt: CMapObjectMgr_Kill,
 *   CCart, CBuilding_Release, CPioneerRole, CPriestRole, CThiefRole (TailCall).
 *   ClearIds (0x4B0240, thiscall; no arguments; ret): clears the selection (bits 0x200 and 0x400 of each selected object, the
 *   building roles' slot 12) and empties the vector. Its original callers are 0x4AF560 and 0x4B02F0.
 */

/* CInputProcessor_Selection.cpp - game::CInputProcessor, the selection: 0x4AF230 (RemoveId), 0x4B0240 (ClearIds) */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"

using game::simulation::CObjectList;

namespace game {

/* 0x4AF230 (thiscall, the id; ret 4) */
void CInputProcessor::RemoveId(int id)
{
    if (id <= 0) {
        return;
    }
    simulation::ObjectBase *obj = CObjectList::Instance()[id];
    if (obj != nullptr) {
        obj->field14 &= ~(CInputProcessor::kFieldSelected | CInputProcessor::kFieldSelectionAux);
    }
    uint16_t *first = selectedIds.first;
    if (first == nullptr) {
        return;
    }
    uint16_t *last = selectedIds.last;
    if (last == first) {
        return;
    }
    uint16_t *found = first;
    while (found != last && static_cast<int>(*found) != id) {
        ++found;
    }
    if (found == last) {
        return;
    }
    /* the elements after the found one move down by one */
    for (uint16_t *q = found; q + 1 != last; ++q) {
        *q = q[1];
    }
    uint16_t *newEnd = last - 1;
    selectedIds.last = newEnd;
    if (newEnd == first) {
        /* the vector is empty: the originals 0x4AF340 (with 0) and 0x4AF560 */
        ((void(CC_THISCALL *)(void *, int))0x004AF340)(this, 0);
        ((void(CC_THISCALL *)(void *))0x004AF560)(this);
    }
}

/* 0x4B0240 (thiscall, no arguments; ret): the selection is cleared. For each selected id, in order: the object's flags lose
   0x200 and 0x400; a building (kind 8) gets virtual slot 12 of its role (+0x58). Then the vector is emptied (last = first).
   As in the original, the vector is read again for every element: the virtual call may change it. */
void CInputProcessor::ClearIds()
{
    if (selectedIds.first == nullptr || selectedIds.last == selectedIds.first) {
        return;
    }
    for (unsigned i = 0;; ++i) {
        uint16_t *first = selectedIds.first;
        if (first == nullptr || i >= static_cast<unsigned>(selectedIds.last - first)) {
            break;
        }
        simulation::ObjectBase *obj = simulation::CObjectList::Instance()[first[i]];
        if (obj == nullptr) {
            continue;
        }
        obj->field14 &= ~(CInputProcessor::kFieldSelected | CInputProcessor::kFieldSelectionAux);
        if (obj->kind == simulation::ObjectKind::Building) {
            game::roles::IBuildingRole *role = static_cast<simulation::CBuilding *>(obj)->role;
            ((void (CC_THISCALL *)(void *))VFUNC(role, 12))(role); /* slot 12: NoOpSlot12 in the base role */
        }
    }
    selectedIds.last = selectedIds.first;
}

}

CC_THISCALL void S4R_CInputProcessor_RemoveId(game::CInputProcessor *self, int id)
{
    self->RemoveId(id);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CInputProcessor_ClearIds(game::CInputProcessor *self)
{
    self->ClearIds();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}
