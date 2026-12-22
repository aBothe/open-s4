/**
 * @file CSettlers_Place.cpp
 * @brief CSettlers
 * @details
 *   `src/game/simulation/CSettlers_Place.cpp` (with `CSettlers.hpp`)
 *   `CSettlers::PlaceSettler` (0x455740): the settler's flags (bit 30 set, bit 6 cleared), the second count of its (kind, word) index at +0x12F4, the id list at +0x1C (the old id goes to the settler's word at +0x2A), and the old object's word at +0x28 when it is a kind-1 object. Bug of the original kept: with no such object the write goes to address 0x28 (BUGS row to add). Checked: checkrets 0 mismatches (2120 hooks); romans1 seed trace identical with the placement skipped and on.
 */

/* game/simulation/CSettlers_Place.cpp - CSettlers::PlaceSettler (0x455740).
   Bug of the original kept: when the old object of the list is missing or not kind 1, the original sets its local to 0 and
   then still writes the word at +0x28 of address 0 (the write goes to the address 0x28); the rebuilt code does the same. */
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

/* 0x455740 (thiscall, the settler as the stack argument; ret 4) */
void CSettlers::PlaceSettler(void *settler)
{
    CSettler *s = static_cast<CSettler *>(settler);

    /* the settler's flags: bit 30 set, bit 6 cleared (the dword at +0x14) */
    s->RemoveFlag(ObjectFlags::InCellList);
    s->AddFlag(ObjectFlags::Bit30);

    uint16_t id = s->id;
    int index = (int)s->type + (int)(s->OwnerPlayer() * 0x43);

    /* the second count of the index (+0x12F4) goes up */
    *(int *)((char *)this + 0x12F4 + index * 4) += 1;

    /* the list of the index (+0x1C): the old id is taken, the settler's id is stored */
    int old = *(int *)((char *)this + 0x1C + index * 4);
    *(uint32_t *)((char *)this + 0x1C + index * 4) = (uint32_t)id;

    s->previousListId = 0;
    s->nextListId = static_cast<uint16_t>(old);

    if (old != 0) {
        ObjectBase *o = CObjectList::Instance()[old];
        if (o == nullptr || (uint8_t)o->kind != 1)
            o = nullptr;
        /* bug of the original kept: with o null the write below goes to address 0x28 */
        static_cast<MovingEntity *>(o)->previousListId = id;
    }
}

}

void CC_THISCALL S4R_CSettlers_PlaceSettler(game::simulation::CSettlers *self, void *settler)
{
    self->PlaceSettler(settler);
}
