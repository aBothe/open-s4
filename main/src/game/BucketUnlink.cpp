/**
 * @file BucketUnlink.cpp
 * @brief game::simulation::UnlinkFromBucket (0x46C480): unlinks an object from a bucket chain
 * @details
 *   UnlinkFromBucket (0x46C480, thiscall, three stack arguments; ret 0xC) unlinks an object from a bucket chain of the
 *   object table. The chain uses the uint16 links +0x28 (previous id) and +0x2A (next id). When the object has no
 *   previous one, the bucket head (uint16 at the owner's +0x160, index arg2 + 6 * arg1) takes the next id. Both links
 *   are cleared. The owner is not named; the link fields are read and written as uint16.
 *   Its caller 0x46C3A0 (RemoveFromOwnerBucket) also calls 0x4B96D0 (a counter subtract, not rebuilt), so that one stays
 *   original.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates; this unlink may not run in romans1.
 */
#include "msvc6.h"
#include "game/BucketUnlink.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

namespace {

/* the bucket links (+0x28, +0x2A) are MovingEntity's sector list ids */
MovingEntity *ObjectAt(uint32_t id)
{
    return static_cast<MovingEntity *>(CObjectList::Instance()[id]);
}

}

/* 0x46C480 (thiscall, three stack arguments; ret 0xC) */
void UnlinkFromBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    MovingEntity *obj = ObjectAt(id);
    const uint16_t prev = obj->previousSectorListId;
    const uint16_t next = obj->nextSectorListId;

    if (prev != 0) {
        /* the previous object takes this object's next link */
        ObjectAt(prev)->nextSectorListId = next;
    } else {
        /* this object was the bucket head: the head entry takes the next link */
        uint16_t *head = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0x160) + (arg2 + 6 * arg1);
        *head = next;
    }

    if (next != 0) {
        /* the next object takes this object's previous link */
        ObjectAt(next)->previousSectorListId = prev;
    }

    obj->nextSectorListId = 0;
    obj->previousSectorListId = 0;
}

/* 0x46C430 (thiscall, three stack arguments; ret 0xC) */
void InsertIntoBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    MovingEntity *obj = ObjectAt(id);
    obj->previousSectorListId = 0;

    uint16_t *head = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0x160) + (arg2 + 6 * arg1);
    const uint16_t oldHead = *head;
    if (oldHead != 0) {
        /* the old head takes this object as its previous link */
        ObjectAt(oldHead)->previousSectorListId = static_cast<uint16_t>(id);
    }

    obj->nextSectorListId = oldHead;
    *head = static_cast<uint16_t>(id);
}

}

CC_THISCALL void S4R_UnlinkFromBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    game::simulation::UnlinkFromBucket(self, arg1, arg2, id);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_InsertIntoBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    game::simulation::InsertIntoBucket(self, arg1, arg2, id);
    S4R_NO_TAIL_JUMP();
}
