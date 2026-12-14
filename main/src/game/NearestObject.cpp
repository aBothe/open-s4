/* game/NearestObject.cpp - 0x4BB900 (see the header). Unverified in the original, recorded here and in the README row: when the chain
   reaches a null id or an object of the wrong kind, the original reads the link (+0x2A) of address 0 (or of the object before the
   check) and would fault; this rebuild stops the search there and returns the best candidate so far. */
#include "game/Landscape.hpp"
#include "msvc6.h"
#include "util/HexDistance.hpp"
#include "game/Table67.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/NearestObject.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

namespace {

/* the kinds the chain may hold: settlers in mode 1, vehicles otherwise. Both are moving entities (RTTI: CSettler and
   CVehicle derive from IMovingEntity), so their chain link is MovingEntity::nextSectorListId. */
bool WantedKind(int mode, const ObjectBase *obj)
{
    if (mode == 1)
        return obj->kind == ObjectKind::Settler;
    return obj->kind == ObjectKind::Vehicle || obj->kind == ObjectKind::VehicleAlt;
}

bool Predicate(ObjectBase *obj)
{
    void **vtbl = *reinterpret_cast<void ***>(obj);
    return ((bool (CC_THISCALL *)(void *))vtbl[29])(obj);
}

}

/* 0x4BB900 (cdecl, five arguments; ret 0) */
ObjectBase *FindNearestObject(int mode, uint32_t arg2, uint32_t arg3, int col, int row)
{
    const int32_t width = game::Landscape::Get().Size();
    const uint16_t *cells = *reinterpret_cast<uint16_t *const *>(0x00681DFC);

    /* the query cell's key: the low word of the 20-byte record of its cell word */
    const uint16_t queryWord = cells[static_cast<uint32_t>(row * width + col)];
    const uint32_t queryKey = *reinterpret_cast<const uint32_t *>(0x009040FC + 20u * queryWord);

    uint32_t id = 0;
    ObjectBase *cur = nullptr;

    if (mode == 1) {
        /* Table67Lookup(this, first, second) with first = arg3 and second = arg2, as the original pushes them */
        id = Table67Lookup(reinterpret_cast<void *>(0x0072C450), arg3, arg2);
    } else {
        id = *reinterpret_cast<const uint16_t *>(0x00732058 + 2u * (arg2 + 6u * arg3));
    }
    if (id == 0)
        return nullptr;
    cur = CObjectList::Instance()[id];
    if (cur == nullptr)
        return nullptr;
    if (!WantedKind(mode, cur))
        return nullptr;

    int32_t best = 0xFFFF;
    uint32_t bestId = 0;

    for (;;) {
        /* the body for cur with the id of cur */
        const uint16_t objWord = cells[cur->CellIndex()];
        const uint32_t objKey = *reinterpret_cast<const uint32_t *>(0x009040FC + 20u * objWord);
        if (((queryKey ^ objKey) & 0xFFFFu) == 0 && Predicate(cur)) {
            bool accept = true;
            if (mode == 1) {
                accept = ((static_cast<uint32_t>(cur->field14) >> 12) & 1u) != 0 && Predicate(cur);
            }
            if (accept) {
                const int32_t x = static_cast<int32_t>(cur->pos.x);
                const int32_t y = static_cast<int32_t>(cur->pos.y);
                const int32_t d = util::HexDistance(col - x, row - y);
                if (d < best) {
                    best = d;
                    bestId = id;
                }
            }
        }

        /* the next object of the chain */
        const uint16_t next = static_cast<const MovingEntity *>(cur)->nextSectorListId;
        if (next == 0)
            break;
        cur = CObjectList::Instance()[next];
        if (cur == nullptr || !WantedKind(mode, cur))
            break;
        id = next;
    }

    if (static_cast<int32_t>(bestId) > 0)
        return CObjectList::Instance()[bestId];
    return nullptr;
}

}

CC_CDECL void *S4R_FindNearestObject(int mode, uint32_t arg2, uint32_t arg3, int col, int row)
{
    return game::simulation::FindNearestObject(mode, arg2, arg3, col, row);
}
