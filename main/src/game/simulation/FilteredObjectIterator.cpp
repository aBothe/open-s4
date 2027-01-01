/* game/simulation/FilteredObjectIterator.cpp - FilteredObjectIterator (FilteredObjectIterator.hpp): 0x51C890 (Start) and 0x51C900 (Next) */
#include "msvc6.h"
#include "game/simulation/FilteredObjectIterator.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ai/AIMaskTables.hpp"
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

/* the distance test of the original: the larger of the two axis distances when the signs of the offsets agree, their sum when
   they differ; the object's position is packed (high word y, low word x) */
bool WithinRadius(ObjectBase *candidate, int32_t originX, int32_t originY, int32_t radius)
{
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(candidate->pos));
    const int32_t dy = (static_cast<int32_t>(packed) >> 16) - originY;
    const int32_t dx = static_cast<int32_t>(packed & 0xFFFFu) - originX;
    const int32_t absX = AbsOfOffset(dx);
    const int32_t absY = AbsOfOffset(dy);
    const int32_t distance = ((dx ^ dy) < 0) ? absX + absY : (absY < absX ? absX : absY);
    return distance <= radius;
}

}

/* 0x51C890 (thiscall, five stack arguments; ret 0x14; returns this) */
FilteredObjectIterator *FilteredObjectIterator::Start(int32_t x, int32_t y, int32_t radius, uint32_t maskIndex, uint8_t filterFlag)
{
    reinterpret_cast<game::map::BlockList *>(this)->Collect(x, y, radius); /* 0x51C3E0 */
    originX = x;
    originY = y;
    this->radius = radius;
    mask = game::ai::AIMaskTables::SearchMasks()[maskIndex];
    filter = filterFlag;
    blockIndex = 0;
    foundId = 0;
    object = nullptr;
    return this;
}

/* 0x51C900 (thiscall, no arguments; ret 0; al = 1 on a hit). The chain of the object found last continues from its nextId; then the
   blocks of the list. A chain entry that is not a building becomes null, and its owner byte is then read from address 0x20 (the access
   violation the original also raises). */
bool FilteredObjectIterator::Next()
{
    uint32_t id = (object != nullptr) ? static_cast<uint32_t>(object->nextId) : 0u;
    for (;;) {
        /* 0x51C9D7: no id left: the next block of the list (the index is kept at +0xF4) */
        while (id == 0) {
            const game::map::BlockList *list = reinterpret_cast<const game::map::BlockList *>(this);
            if (static_cast<int32_t>(blockIndex) >= static_cast<int32_t>(list->count)) {
                foundId = 0;
                object = nullptr;
                return false;
            }
            const uint32_t k = blockIndex;
            const uint32_t blockX = static_cast<uint32_t>(list->cells[k].x);
            const uint32_t blockY = static_cast<uint32_t>(list->cells[k].y);
            blockIndex = k + 1;
            const uint32_t blockIdx = blockX + (blockY << 6);
            id = game::map::CellObjectRecord::At(blockIdx).firstObjectId;
        }

        /* 0x51C937: only a building (kind 8) is kept */
        ObjectBase *candidate = CObjectList::Instance()[id];
        if (candidate == nullptr || candidate->kind != ObjectKind::Building)
            candidate = nullptr;

        /* 0x51C94C: the owner bit (1 << (owner >> 4)) >> 1 against the mask; then the flag 0x02000000; then the class nibble 0xC when the
           filter is set; then the distance */
        const uint32_t shift = static_cast<uint32_t>(candidate->playerAndRace) >> 4;
        const int32_t bit = (static_cast<int32_t>(1) << shift) >> 1;
        bool accepted = false;
        if ((mask & static_cast<uint32_t>(bit)) != 0 && candidate->HasFlag(ObjectFlags::Bit25)) {
            if (filter == 0 || candidate->FlagClass() == game::simulation::ObjectClass::Building)
                accepted = WithinRadius(candidate, originX, originY, radius);
        }
        if (accepted) {
            foundId = id;
            object = candidate;
            return true;
        }

        /* 0x51C9C5: the next id of the chain is the candidate's nextId */
        id = static_cast<uint32_t>(candidate->nextId);
    }
}

}

game::simulation::FilteredObjectIterator *CC_THISCALL S4R_FilteredObjectIterator_Start(game::simulation::FilteredObjectIterator *self, int32_t x, int32_t y, int32_t radius, uint32_t maskIndex, uint8_t filter)
{
    game::simulation::FilteredObjectIterator *const result = self->Start(x, y, radius, maskIndex, filter);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_FilteredObjectIterator_Next(game::simulation::FilteredObjectIterator *self)
{
    const bool result = self->Next();
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}
