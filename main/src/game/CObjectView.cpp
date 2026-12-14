/**
 * @file CObjectView.cpp
 * @brief game (class CObjectView, a guess: no original class)
 * @details
 *   read-only view of the shared object table (0x738A4C, last index 0x778A50) by kind, the kinds' flags at +0xA as the save writers select them: `ObjectKind` (settler 0x01, vehicle 0x02/0x04, building 0x08/0x0A, pile 0x10, deco object 0x20, flying entity 0x40, animal 0x80), `Count` and `ForEach` (table order, from index `first`, 0 by default). Used by the object writers of `SaveGameWriter_Objects.cpp` (animals, piles, vehicles, deco objects, settlers, flying entities, buildings; the settlers and flying entities start at index 1 as before). The other original loops and single-object checks (CLogic, CStateGame_Render) stay as they are. Checked: a save written with the view (414387 bytes) loads in the rebuilt game and the Romans 1 mission runs; the save bytes are not compared with the previous build's.
 */

/* CObjectView.cpp - CObjectView (CObjectView.hpp): read-only walks of the shared object table */
#include "s4.h"
#include "game/CObjectView.hpp"
#include "game/objects/ObjectKind.hpp"

#define OBJECT_TABLE ((void **)0x00738A4C)
#define OBJECT_LAST  GAME_VAR(int, 0x00778A50)
#define OBJECT_FLAG  0x0A /* the kind byte of an object */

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
    int last = OBJECT_LAST;
    for (int i = first; i <= last; i++) {
        uint8_t *p = (uint8_t *)OBJECT_TABLE[i];
        if (p != 0 && Matches(p[OBJECT_FLAG], kind))
            count++;
    }
    return count;
}

void CObjectView::ForEach(ObjectKind kind, void (*fn)(void *object, void *ctx), void *ctx, int first)
{
    int last = OBJECT_LAST;
    for (int i = first; i <= last; i++) {
        uint8_t *p = (uint8_t *)OBJECT_TABLE[i];
        if (p != 0 && Matches(p[OBJECT_FLAG], kind))
            fn(p, ctx);
    }
}

}
