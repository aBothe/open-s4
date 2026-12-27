/* game/simulation/OwnerTables_NearestOfBucket.cpp - OwnerTables::NearestOfBucket (0x46C2D0), see OwnerTables.hpp. The name is a guess; the
   bucket is the uint16 head at +0x160 with index type + 6 * player (as BucketUnlink.cpp), and the objects link through the word at +0x2A
   (nextListId, as FlyingEntityBuckets::FindNearest). The distance is game::map::HexDistance of the difference between the position and
   the object's position. The first object of the smallest distance wins (a strict less-than); no flag check, unlike FindNearest. */
#include "s4.h"
#include "game/simulation/OwnerTables.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/map/HexDistance.hpp"

/* 0x46C2D0 (thiscall, four stack arguments: player, type, x, y; ret 0x10; returns the id in eax, 0 when the bucket is empty).
   The object of each id is read through CObjectList (no null test, as the original). */
uint32_t game::simulation::OwnerTables::NearestOfBucket(int32_t player, int32_t type, int32_t x, int32_t y)
{
    const uint16_t *heads = reinterpret_cast<const uint16_t *>(tables160);
    uint32_t id = heads[type + 6 * player];
    if (id == 0)
        return 0;

    uint32_t result = 0;
    unsigned bestDistance = 0xFFFFFFFFu;
    do {
        MovingEntity *object = static_cast<MovingEntity *>(CObjectList::Instance()[id]);
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(object->pos));
        const int objX = static_cast<int>(pos & 0xFFFF);
        const int objY = static_cast<int>(static_cast<int16_t>(pos >> 16));
        const unsigned distance = static_cast<unsigned>(game::map::HexDistance(x - objX, y - objY));
        if (distance < bestDistance) {
            bestDistance = distance;
            result = id;
        }
        id = object->nextListId;
    } while (id != 0);
    return result;
}

/* hook entry of 0x46C2D0: thiscall, four stack arguments (ret 0x10) */
uint32_t CC_THISCALL S4R_OwnerTables_NearestOfBucket(game::simulation::OwnerTables *self, int32_t player, int32_t type, int32_t x, int32_t y)
{
    const uint32_t result = self->NearestOfBucket(player, type, x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
