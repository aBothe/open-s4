/* game/NearestObject.cpp - 0x4BB900 (see the header). Unverified in the original, recorded here and in the README row: when the chain
   reaches a null id or an object of the wrong kind, the original reads the +0x2A link of address 0 (or of the object before the
   check) and would fault; this rebuild stops the search there and returns the best candidate so far. */
#include "game/Landscape.hpp"
#include "msvc6.h"
#include "util/HexDistance.hpp"
#include "game/Table67.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/NearestObject.hpp"

namespace game::simulation {

namespace {

ObjectBase *ObjectAt(uint32_t id)
{
    return reinterpret_cast<ObjectBase *const *>(0x00738A4C)[id];
}

uint8_t KindByte(const ObjectBase *obj)
{
    return *(reinterpret_cast<const uint8_t *>(obj) + 0x0A);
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
    const uint8_t wantA = (mode == 1) ? 1 : 0;

    if (mode == 1) {
        /* Table67Lookup(this, first, second) with first = arg3 and second = arg2, as the original pushes them */
        id = Table67Lookup(reinterpret_cast<void *>(0x0072C450), arg3, arg2);
    } else {
        id = *reinterpret_cast<const uint16_t *>(0x00732058 + 2u * (arg2 + 6u * arg3));
    }
    if (id == 0)
        return nullptr;
    cur = ObjectAt(id);
    if (cur == nullptr)
        return nullptr;
    const uint8_t kind = KindByte(cur);
    if (mode == 1 ? (kind != wantA) : (kind != 2 && kind != 4))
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

        /* the next object of the chain: the +0x2A link of cur */
        const uint16_t next = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(cur) + 0x2A);
        if (next == 0)
            break;
        cur = ObjectAt(next);
        if (cur == nullptr)
            break;
        const uint8_t nextKind = KindByte(cur);
        if (mode == 1 ? (nextKind != wantA) : (nextKind != 2 && nextKind != 4))
            break;
        id = next;
    }

    if (static_cast<int32_t>(bestId) > 0)
        return ObjectAt(bestId);
    return nullptr;
}

}

CC_CDECL void *S4R_FindNearestObject(int mode, uint32_t arg2, uint32_t arg3, int col, int row)
{
    return game::simulation::FindNearestObject(mode, arg2, arg3, col, row);
}
