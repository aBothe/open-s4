/* game/simulation/BucketUnlink.hpp - 0x46C480 (thiscall, three stack arguments; ret 0xC): unlinks an object from a bucket chain of the object
   table. The chain runs through the uint16 links of the objects (+0x28 the previous id, +0x2A the next id). The bucket head is a
   uint16 in the owner's table at +0x160, index kind + 6 * owner. The owner class is not named yet, so it is taken as void *. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* owner (owner index, 0..0x1F from the caller's byte >> 4), kind (the caller's uint16 at +0xC), id (the object id) */
void UnlinkFromBucket(void *self, uint32_t owner, uint32_t kind, uint32_t id);

/* 0x46C430 (thiscall, three stack arguments; ret 0xC): the inverse of UnlinkFromBucket. Puts the object at the head of the
   bucket (kind + 6 * owner) of the owner table: its previous link is 0, its next link is the old head, and the old head's
   previous link is the object. */
void InsertIntoBucket(void *self, uint32_t owner, uint32_t kind, uint32_t id);

}

CC_THISCALL void S4R_UnlinkFromBucket(void *self, uint32_t owner, uint32_t kind, uint32_t id);
CC_THISCALL void S4R_InsertIntoBucket(void *self, uint32_t owner, uint32_t kind, uint32_t id);
