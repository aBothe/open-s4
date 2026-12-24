/* game/simulation/NearbyObjectIterator.cpp - the walk over the buildings near a position (see NearbyObjectIterator.hpp).

   0x51C730 (thiscall, three arguments; ret 0xC): Start. It calls BlockList::Collect (0x51C3E0, rebuilt) on the buffer, then stores
   the radius, the block index 0, no object, and the origin x (argument 1) and y (argument 2). Returns this.

   0x51C780 (thiscall, no arguments; ret 0; al is the result): Next. Read to the last ret (0x51C88E). Its only exit values are 1 and 0.
   The local word (the id) is kept in the buffer at +0xF0 on a hit and set to 0 at the end; nothing else of the buffer is written.

   Bug of the original kept: a chain entry that is not a building (or an empty table entry) is replaced by null, and the flag test
   that follows reads the null pointer at address 0x14 (the access violation the original would also raise). */
#include "game/simulation/NearbyObjectIterator.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/BlockList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

namespace {

/* the sign trick of the original: (v ^ s) - s with s = v >> 31 */
inline int32_t AbsOfOffset(int32_t v)
{
    const int32_t s = v >> 31;
    return (v ^ s) - s;
}

}

/* 0x51C730 (thiscall, arguments x, y, radius; ret 0xC; returns this). The original's order of the stores: radius, block index 0,
   object null, then the origin x and y. */
NearbyObjectIterator *NearbyObjectIterator::Start(int32_t x, int32_t y, int32_t radius)
{
    reinterpret_cast<game::map::BlockList *>(this)->Collect(x, y, radius); /* 0x51C3E0 */
    this->radius = radius;
    this->rangeIndex = 0;
    this->index = 0;
    this->object = nullptr;
    this->originX = x;
    this->originY = y;
    return this;
}

/* 0x51C780 (thiscall, no arguments; ret 0; al = 1 on a hit). */
bool NearbyObjectIterator::Next()
{
    /* the chain of the last object found continues from its nextId; the local index is 0 at the start */
    uint32_t next = (object != nullptr) ? static_cast<uint32_t>(object->nextId) : 0u;

    for (;;) {
        /* 0x51C822: no id left in the chain: the next block of the list (0x51C7A9 tests the index as well) */
        while (next == 0) {
            const game::map::BlockList *list = reinterpret_cast<const game::map::BlockList *>(this);
            if (static_cast<int32_t>(rangeIndex) >= static_cast<int32_t>(list->count)) {
                /* 0x51C873: the end of the walk */
                index = 0;
                object = nullptr;
                return false;
            }
            const uint32_t k = rangeIndex;
            const uint32_t blockX = static_cast<uint32_t>(list->cells[k].x);
            const uint32_t blockY = static_cast<uint32_t>(list->cells[k].y);
            rangeIndex = k + 1;
            /* the block's sector word: 0x9A4698 + 20 * (y * 64 + x); its first word is the first id of the chain */
            const uint32_t blockIndex = blockX + (blockY << 6);
            next = game::map::CellObjectRecord::At(blockIndex).firstObjectId;
        }

        /* 0x51C7B3: the object of the id; only a building (kind 8) is kept, anything else becomes null (see the file comment) */
        ObjectBase *candidate = CObjectList::Instance()[next];
        if (candidate == nullptr || candidate->kind != ObjectKind::Building)
            candidate = nullptr;

        /* 0x51C7C6: the flag 0x02000000 (Bit25), then the distance from the origin */
        if (candidate->HasFlag(ObjectFlags::Bit25)) {
            const uint32_t packed = static_cast<uint32_t>(static_cast<int>(candidate->pos));
            const int32_t dx = (static_cast<int32_t>(packed) >> 16) - originY; /* the high word, signed */
            const int32_t dy = static_cast<int32_t>(packed & 0xFFFFu) - originX; /* the low word, unsigned */
            const int32_t absX = AbsOfOffset(dx);
            const int32_t absY = AbsOfOffset(dy);
            /* the signs differ: the sum; else the larger of the two (the original's compare keeps the first when the second is smaller) */
            const int32_t distance = ((dx ^ dy) < 0) ? absX + absY : (absY < absX ? absX : absY);
            if (distance <= radius) {
                index = next;
                object = candidate;
                return true;
            }
        }

        /* 0x51C814: the next id of the chain is the candidate's nextId */
        next = static_cast<uint32_t>(candidate->nextId);
    }
}

}

/* hook entries (thiscall) */
game::simulation::NearbyObjectIterator *CC_THISCALL S4R_NearbyObjectIterator_Start(game::simulation::NearbyObjectIterator *self, int32_t x, int32_t y, int32_t radius)
{
    game::simulation::NearbyObjectIterator *const result = self->Start(x, y, radius);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_NearbyObjectIterator_Next(game::simulation::NearbyObjectIterator *self)
{
    const bool result = self->Next();
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}
