/**
 * @file CObjectView.cpp
 * @brief game (class CObjectView, a guess: no original class)
 * @details
 *   read-only view of the shared object table (CObjectList, last index CObjectList::LastId) by kind, the kinds' flags at +0xA as the save writers select them: `ObjectKind` (settler 0x01, vehicle 0x02/0x04, building 0x08/0x0A, pile 0x10, deco object 0x20, flying entity 0x40, animal 0x80), `Count` and `ForEach` (table order, from index `first`, 0 by default). Used by the object writers of `SaveGameWriter_Objects.cpp` (animals, piles, vehicles, deco objects, settlers, flying entities, buildings; the settlers and flying entities start at index 1 as before). The other original loops and single-object checks (CLogic, CStateGame_Render) stay as they are. Checked: a save written with the view (414387 bytes) loads in the rebuilt game and the Romans 1 mission runs; the save bytes are not compared with the previous build's.
 */

/* CObjectView.cpp - CObjectView (CObjectView.hpp): read-only walks of the shared object table */
#include "msvc6.h"
#include "game/simulation/CObjectView.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"


namespace game::simulation {

/* the byte of an object's kind is in the category of `kind`; the vehicle and building categories take both of their values */
bool CObjectView::Matches(uint8_t kindByte, ObjectKind kind)
{
    switch (kind) {
    case ObjectKind::Vehicle:
    case ObjectKind::VehicleAlt:
        return kindByte == (uint8_t)ObjectKind::Vehicle || kindByte == (uint8_t)ObjectKind::VehicleAlt;
    case ObjectKind::Building:
    case ObjectKind::BuildingAlt:
        return kindByte == (uint8_t)ObjectKind::Building || kindByte == (uint8_t)ObjectKind::BuildingAlt;
    default:
        return kindByte == (uint8_t)kind;
    }
}

unsigned CObjectView::Count(ObjectKind kind, int first)
{
    unsigned count = 0;
    for (const int id : CObjectList::Instance().OccupiedIds(first, CObjectList::LastId())) {
        ObjectBase *p = CObjectList::Instance()[id];
        if (Matches(static_cast<uint8_t>(p->kind), kind))
            count++;
    }
    return count;
}

void CObjectView::ForEach(ObjectKind kind, void (*fn)(void *object, void *ctx), void *ctx, int first)
{
    for (const int id : CObjectList::Instance().OccupiedIds(first, CObjectList::LastId())) {
        ObjectBase *p = CObjectList::Instance()[id];
        if (Matches(static_cast<uint8_t>(p->kind), kind))
            fn(p, ctx);
    }
}

}
