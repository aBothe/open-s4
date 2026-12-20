/**
 * @file CInputProcessor_Selection.cpp
 * @brief game::CInputProcessor, the selection part: RemoveId (0x4AF230)
 * @details
 *   `src/CInputProcessor_Selection.cpp` (with `CInputProcessor.hpp`)
 *   The selection is part of the input processor object at 0x794B98: the mode at +0x50 and the vector of the selected
 *   object ids at +0x70 (first +0x74, last +0x78).
 *   RemoveId (0x4AF230, thiscall, the id; ret 4, hooked): an id above zero clears bits 0x200 and 0x400 of the object's flags
 *   (+0x14) when the object exists; the first matching id is removed from the vector (the later ids shift down); when the
 *   vector is then empty, the originals 0x4AF340 (with 0) and 0x4AF560 run. Boundary (original): 0x4AF340 (an EH-framed
 *   helper, with a try frame) and 0x4AF560. Callers rebuilt: CMapObjectMgr_Kill, CCart, CBuilding_Release, CPioneerRole,
 *   CPriestRole, CThiefRole (TailCall).
 */

/* CInputProcessor_Selection.cpp - game::CInputProcessor, the selection: 0x4AF230 (RemoveId) */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"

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

}

CC_THISCALL void S4R_CInputProcessor_RemoveId(game::CInputProcessor *self, int id)
{
    self->RemoveId(id);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}
