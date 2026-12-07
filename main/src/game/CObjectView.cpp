/* CObjectView.cpp - CObjectView (CObjectView.hpp): read-only walks of the shared object table */
#include "s4.h"
#include "game/CObjectView.hpp"

#define OBJECT_TABLE ((void **)0x00738A4C)
#define OBJECT_LAST  GAME_VAR(int, 0x00778A50)
#define OBJECT_FLAG  0x0A /* the kind byte of an object */

namespace game {

bool CObjectView::Matches(uint8_t flag, ObjectKind kind)
{
    switch (kind) {
    case ObjectKind::Settler:      return flag == 0x01;
    case ObjectKind::Vehicle:      return flag == 0x02 || flag == 0x04;
    case ObjectKind::Building:     return flag == 0x08 || flag == 0x0A;
    case ObjectKind::Pile:         return flag == 0x10;
    case ObjectKind::DecoObject:   return flag == 0x20;
    case ObjectKind::FlyingEntity: return flag == 0x40;
    case ObjectKind::Animal:       return flag == 0x80;
    }
    return false;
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
