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
#include "game/movement/WalkTables.hpp"

namespace game::simulation {

namespace {

/* the sign trick of the original: (v ^ s) - s with s = v >> 31 */
inline int32_t AbsOfOffset(int32_t v)
{
    const int32_t s = v >> 31;
    return (v ^ s) - s;
}

/* the distance of two axis offsets: the sum when their signs differ, else the larger of the two absolute values
   (the original's compare keeps the first when the second is smaller) */
inline int32_t CellDistanceOfOffsets(int32_t dx, int32_t dy)
{
    const int32_t absX = AbsOfOffset(dx);
    const int32_t absY = AbsOfOffset(dy);
    return ((dx ^ dy) < 0) ? absX + absY : (absY < absX ? absX : absY);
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
            if (CellDistanceOfOffsets(dx, dy) <= radius) {
                index = next;
                object = candidate;
                return true;
            }
        }

        /* 0x51C814: the next id of the chain is the candidate's nextId */
        next = static_cast<uint32_t>(candidate->nextId);
    }
}

/* 0x51CF60 (cdecl, arguments x, y, radius and player; ret 0; al is the result). Its own walk: the window of Collect, and in every
   block both sector heads (+0 and +4 of the 20-byte record at 0x9A4690, the entries of WalkTables::CellLists) with their chains.
   An object of the player whose distance from (x, y) is at most the radius ends the search with 1.

   Bug of the original kept: an empty table entry in a chain is dereferenced (its player byte at 0x20 is read from address 0x20). */
bool NearbyObjectIterator::HasObjectOfPlayerWithin(int32_t x, int32_t y, int32_t radius, int32_t player)
{
    NearbyObjectIterator search;
    search.Start(x, y, radius); /* 0x51C3E0: the block window (BlockList::Collect) */
    const game::map::BlockList &blocks = reinterpret_cast<const game::map::BlockList &>(search);

    for (int32_t blockIndexInList = 0; blockIndexInList < static_cast<int32_t>(blocks.count); ++blockIndexInList) {
        const game::map::BlockCell &block = blocks.cells[blockIndexInList];
        /* the record of the block: 20 bytes, five walk entries of four bytes; the head is the first word of entries 0 and 1 */
        const int32_t recordEntry = 5 * (block.x + (block.y << 6));
        for (int32_t head = 0; head < 2; ++head) {
            uint32_t id = game::movement::WalkTables::CellLists()[recordEntry + head].head;
            while (id != 0) {
                ObjectBase *candidate = CObjectList::Instance()[id];
                if (static_cast<int32_t>(candidate->Player()) == player) {
                    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(candidate->pos));
                    const int32_t dx = static_cast<int32_t>(packed & 0xFFFFu) - x;
                    const int32_t dy = (static_cast<int32_t>(packed) >> 16) - y;
                    if (CellDistanceOfOffsets(dx, dy) <= radius)
                        return true;
                }
                id = candidate->nextId;
            }
        }
    }
    return false;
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

/* 0x51CF60 (cdecl, four stack arguments; ret 0) */
uint8_t CC_CDECL S4R_NearbyObjectIterator_HasObjectOfPlayerWithin(int32_t x, int32_t y, int32_t radius, int32_t player)
{
    const bool result = game::simulation::NearbyObjectIterator::HasObjectOfPlayerWithin(x, y, radius, player);
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}
