/* game/map/TileWalkQueue_CountFloodMismatches.cpp - TileWalkQueue::CountFloodMismatches, the original at 0x520460 (cdecl, two stack
 * arguments: the tile record index, the value; plain ret; returns eax). The name is a guess from what the counts test; no caller of
 * 0x520460 is found in the exe by a scan of the direct calls and the stored pointers.
 *
 * The original's frame is 0x114 bytes. The id set of the flood is 0x100 bytes at the bottom of the frame (its count at +0, its
 * ids from +8), so the storage here is 0x100 bytes; an id set longer than that would overwrite the return address in the original
 * (no bound check, as the original). The counter is the result.
 *
 * Steps of the original: (1) an index outside 10 .. 0x8004 (unsigned) or a free record (flags >= 0xFFFFFFFD) returns 0. (2) Two
 * masks A and B come from the record's class (flags & 0x3C000000): 0x4000000 gives 0x8000000 for both; 0x8000000 gives 0x34000000
 * for both; 0x10000000 gives A = 0x28000000, B = 0x8000000; 0x20000000 gives A = 0x18000000, B = 0x8000000; others give 0 for both.
 * (3) The flood FloodFill(set, bit 27 of the flags, the position) fills the set. (4) For each id of the set the counter goes up when
 * the id is a link of the record and the id is not the value, or when it is not a link and it is the value. (5) For each link of the
 * record the counter goes up when the index is out of range or the record is free or has no class bit; otherwise when its flags
 * masked with 0xFFC01FFF equal the record's, and when B or A shares a bit with its flags; and always when the set does not hold it.
 */
#include "s4.h"
#include "game/map/TileWalkQueue.hpp"
#include "game/map/TileIdSet.hpp"
#include "game/map/TileRecord.hpp"

namespace game::map {

namespace {

constexpr uint32_t kRecordIndexBase = 10;
constexpr uint32_t kRecordIndexSpan = 0x7FF4;
constexpr uint32_t kFreeFlagsThreshold = 0xFFFFFFFDu;
constexpr uint32_t kClassBits = 0x3C000000u;
constexpr uint32_t kCellCountClearMask = 0xFFC01FFFu;

/* the masks A and B of the record's class (see the comment above) */
void ClassMasks(uint32_t recordClass, uint32_t &maskA, uint32_t &maskB)
{
    switch (recordClass)
    {
    case 0x08000000u:
        maskA = 0x34000000u;
        maskB = 0x34000000u;
        break;
    case 0x04000000u:
        maskA = 0x08000000u;
        maskB = 0x08000000u;
        break;
    case 0x10000000u:
        maskA = 0x28000000u;
        maskB = 0x08000000u;
        break;
    case 0x20000000u:
        maskA = 0x18000000u;
        maskB = 0x08000000u;
        break;
    default:
        maskA = 0;
        maskB = 0;
        break;
    }
}

/* the link at index j of the list: a word from +4 on, after the count byte at +0 */
uint32_t LinkWord(const uint8_t *links, uint32_t j)
{
    return *reinterpret_cast<const uint16_t *>(links + 4 + 2 * j);
}

} // namespace

/* 0x520460 (cdecl, two stack arguments; plain ret; returns eax: the counter). */
int32_t TileWalkQueue::CountFloodMismatches(uint32_t recordIndex, uint32_t value)
{
    int32_t counter = 0;
    if (recordIndex - kRecordIndexBase > kRecordIndexSpan)
        return counter;

    const TileRecord &record = TileRecord::At(recordIndex);
    const uint32_t flags = record.Flags();
    if (flags >= kFreeFlagsThreshold)
        return counter;

    uint32_t maskA = 0;
    uint32_t maskB = 0;
    ClassMasks(flags & kClassBits, maskA, maskB);

    alignas(4) uint8_t setStorage[0x100];
    TileIdSet *const set = reinterpret_cast<TileIdSet *>(setStorage);
    set->Reset(0);
    TileWalkQueue::FloodFill(set, (flags >> 27) & 1u, record.RawPosition());

    const uint8_t *const links = record.Links();
    const uint32_t linkCount = links[0];

    /* the ids of the flood against the links of the record */
    const uint32_t *const ids = reinterpret_cast<const uint32_t *>(setStorage + 8);
    for (int32_t i = 0; i < static_cast<int32_t>(set->count_); ++i)
    {
        const uint32_t id = ids[i];
        bool linked = false;
        for (uint32_t j = 0; j < linkCount; ++j)
        {
            if (LinkWord(links, j) == id)
            {
                linked = true;
                break;
            }
        }
        if (id == value)
        {
            if (linked)
                ++counter;
        }
        else if (!linked)
        {
            ++counter;
        }
    }

    if (linkCount == 0)
        return counter;

    /* the links of the record against the set and the masks */
    const uint32_t maskedFlags = flags & kCellCountClearMask;
    for (uint32_t k = 0; k < linkCount; ++k)
    {
        const uint32_t linkIndex = LinkWord(links, k);
        if (linkIndex - kRecordIndexBase > kRecordIndexSpan)
        {
            ++counter;
        }
        else
        {
            const uint32_t linkFlags = TileRecord::At(linkIndex).Flags();
            if (linkFlags >= kFreeFlagsThreshold || (linkFlags & kClassBits) == 0)
            {
                ++counter;
            }
            else
            {
                if ((linkFlags & kCellCountClearMask) == maskedFlags)
                    ++counter;
                if ((maskB & linkFlags) != 0 || (maskA & linkFlags) != 0)
                    ++counter;
            }
        }
        if (!set->Contains(linkIndex))
            ++counter;
    }
    return counter;
}

} // namespace game::map

/* hook entry: 0x520460 (see TileWalkQueue::CountFloodMismatches) */
int32_t CC_CDECL S4R_TileWalkQueue_CountFloodMismatches(uint32_t recordIndex, uint32_t value)
{
    const int32_t result = game::map::TileWalkQueue::CountFloodMismatches(recordIndex, value);
    S4R_NO_TAIL_JUMP();
    return result;
}
