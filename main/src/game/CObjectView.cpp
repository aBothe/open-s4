/* CObjectView.cpp - CObjectView (CObjectView.hpp): read-only walks of the shared object table */
#include "s4.h"
#include "game/CObjectView.hpp"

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
