/* CSelection.cpp - CSelection (CSelection.hpp, a guess): 0x4AF230 (RemoveId) */
#include "s4.h"
#include "game/CSelection.hpp"
#include "game/ObjectBase.hpp"

namespace game {

/* 0x4AF230 (thiscall, the id; ret 4) */
void CSelection::RemoveId(int id)
{
    if (id <= 0) {
        return;
    }
    simulation::ObjectBase *obj = reinterpret_cast<simulation::ObjectBase *const *>(0x00738A4C)[id];
    if (obj != nullptr) {
        obj->field14 &= ~0x600;
    }
    uint16_t *first = ids.first;
    if (first == nullptr) {
        return;
    }
    uint16_t *last = ids.last;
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
    ids.last = newEnd;
    if (newEnd == first) {
        /* the vector is empty: the originals 0x4AF340 (with 0) and 0x4AF560 */
        ((void(CC_THISCALL *)(void *, int))0x004AF340)(this, 0);
        ((void(CC_THISCALL *)(void *))0x004AF560)(this);
    }
}

}

CC_THISCALL void S4R_CSelection_RemoveId(game::CSelection *self, int id)
{
    self->RemoveId(id);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}
