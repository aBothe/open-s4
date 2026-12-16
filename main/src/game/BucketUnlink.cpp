/* game/BucketUnlink.cpp - see the header (0x46C480). The original's link fields are read as uint16 and written as uint16. */
#include "msvc6.h"
#include "game/BucketUnlink.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

namespace {

uint8_t *ObjectAt(uint32_t id)
{
    return reinterpret_cast<uint8_t *>(CObjectList::Instance()[id]);
}

}

/* 0x46C480 (thiscall, three stack arguments; ret 0xC) */
void UnlinkFromBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    uint8_t *obj = ObjectAt(id);
    const uint16_t prev = *reinterpret_cast<uint16_t *>(obj + 0x28);
    const uint16_t next = *reinterpret_cast<uint16_t *>(obj + 0x2A);

    if (prev != 0) {
        /* the previous object takes this object's next link */
        uint16_t *prevNext = reinterpret_cast<uint16_t *>(ObjectAt(prev) + 0x2A);
        *prevNext = next;
    } else {
        /* this object was the bucket head: the head entry takes the next link */
        uint16_t *head = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0x160) + (arg2 + 6 * arg1);
        *head = next;
    }

    if (next != 0) {
        /* the next object takes this object's previous link */
        uint16_t *nextPrev = reinterpret_cast<uint16_t *>(ObjectAt(next) + 0x28);
        *nextPrev = prev;
    }

    *reinterpret_cast<uint16_t *>(obj + 0x2A) = 0;
    *reinterpret_cast<uint16_t *>(obj + 0x28) = 0;
}

/* 0x46C430 (thiscall, three stack arguments; ret 0xC) */
void InsertIntoBucket(void *self, uint32_t arg1, uint32_t arg2, uint32_t id)
{
    uint8_t *obj = ObjectAt(id);
    *reinterpret_cast<uint16_t *>(obj + 0x28) = 0;

    uint16_t *head = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0x160) + (arg2 + 6 * arg1);
    const uint16_t oldHead = *head;
    if (oldHead != 0) {
        /* the old head takes this object as its previous link */
        *reinterpret_cast<uint16_t *>(ObjectAt(oldHead) + 0x28) = static_cast<uint16_t>(id);
    }

    *reinterpret_cast<uint16_t *>(obj + 0x2A) = oldHead;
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
