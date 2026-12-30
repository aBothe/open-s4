/**
 * @file NearestObject.cpp
 * @brief game::simulation::FindNearestObject (0x4BB900): the nearest object of a cell chain
 * @details
 *   FindNearestObject (0x4BB900, cdecl, five arguments; ret 0; the owner and table names are not known). Mode 1 takes
 *   the first id from Table67Lookup (0x455720, rebuilt, CSettlers.cpp) and needs kind 1. Other modes take it from the
 *   uint16 table 0x732058 and need kind 2 or 4. Each object of the chain (+0x2A links) is a candidate when its cell word
 *   key (0x9040FC, low word) equals the query cell key and its predicate (vtable slot 29) holds. In mode 1, bit 12 of
 *   field14 must also be set and the predicate must hold again. The distance is game::map::HexDistance (rebuilt).
 *   Unverified in the original: a null id or a wrong-kind object in the chain makes the original read the +0x2A link at
 *   address 0 (or of the rejected object), which would fault. This rebuild stops the search there and returns the best
 *   candidate so far.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates; the search may not run in romans1.
 */
#include "game/objects/CVehicle.hpp"
#include "game/objects/CSettler.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/map/HexDistance.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

namespace {

/* the kinds the chain may hold: settlers in mode 1, vehicles otherwise. Both are moving entities (RTTI: CSettler and
   CVehicle derive from IMovingEntity), so their chain link is MovingEntity::nextListId. */
bool WantedKind(int mode, const ObjectBase *obj)
{
    if (mode == 1)
        return obj->kind == ObjectKind::Settler;
    return obj->kind == ObjectKind::Vehicle || obj->kind == ObjectKind::VehicleAlt;
}

bool Predicate(ObjectBase *obj)
{
    /* slot 29 of the two kinds of the chain (see WantedKind); a settler answers in the low byte */
    if (obj->kind == ObjectKind::Settler)
        return static_cast<uint8_t>(static_cast<CSettler *>(obj)->RoleSlot19()) != 0;
    return static_cast<CVehicle *>(obj)->VirtualTestKind();
}

}

/* 0x4BB900 (cdecl, five arguments; ret 0) */
ObjectBase *FindNearestObject(int mode, uint32_t kind, uint32_t player, int col, int row)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cells = game::map::Landscape::Get().TileIds();

    /* the query cell's key: the sector of the TileRecord of its cell word */
    const uint16_t queryWord = cells[static_cast<uint32_t>(row * width + col)];
    const uint16_t querySector = ::game::map::TileRecord::At(queryWord).Sector();

    uint32_t id = 0;
    ObjectBase *cur = nullptr;

    if (mode == 1) {
        /* CSettlers::Lookup(first, second) with first = player and second = kind, as the original pushes them */
        id = CSettlers::Instance().Lookup(player, kind);
    } else {
        id = KindHeadTable::Head(kind, player);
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
        if (::game::map::TileRecord::At(objWord).Sector() == querySector && Predicate(cur)) {
            bool accept = true;
            if (mode == 1) {
                accept = cur->HasFlag(ObjectFlags::Working) && Predicate(cur);
            }
            if (accept) {
                const int32_t x = static_cast<int32_t>(cur->pos.x);
                const int32_t y = static_cast<int32_t>(cur->pos.y);
                const int32_t d = game::map::HexDistance(col - x, row - y);
                if (d < best) {
                    best = d;
                    bestId = id;
                }
            }
        }

        /* the next object of the chain */
        const uint16_t next = static_cast<const MovingEntity *>(cur)->nextListId;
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

CC_CDECL void *S4R_FindNearestObject(int mode, uint32_t kind, uint32_t player, int col, int row)
{
    return game::simulation::FindNearestObject(mode, kind, player, col, row);
}
