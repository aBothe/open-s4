/**
 * @file CAIDarkTribe.cpp
 * @brief CAIDarkTribe (namespace game::ai, vtable 0x5F5790): the member functions of the owner object and the hook thunks.
 * @details
 *   The class has named fields at pinned offsets; its functions are members, and the S4R_CAIDarkTribe_* hooks are thunks.
 *   CAIDarkTribe::Current() is the live object pointer at 0x7D2814. Landscape, HexOffset, MapSector and CTiling own the map globals it reads.
 *   Slot 1 (0x4FEEF0, stdcall, ret 4): the teardown wrapper, rebuilt as S4R_CAIDarkTribe_Slot1_4FEEF0. It calls the original 0x5014D0,
 *   0x500700 and 0x500F30 in that order.
 *     0x500F30 is ported as CAIDarkTribe::SweepRecords (hooked as S4R_CAIDarkTribe_RecordSweep_500F30); it shares RecordCellIfNew with 0x4FFC90.
 *     0x5014D0 is ported as CAIDarkTribe::RequestManakopterHall (hooked as S4R_CAIDarkTribe_RequestManakopterHall_5014D0): it orders a
 *     manakopter hall (building kind 0x50) when none stands, the timer is due and 0x428AE0 finds a site. The timer and site branches are
 *     checked by reading only.
 *     0x500700 is ported as CAIDarkTribe::ExpandFrontier (hooked as S4R_CAIDarkTribe_ExpandFrontier_500700). The frame read at 0x50079E is
 *     the zeroed vector `first`; see docs/open-points.md, section 3.3. The insert, remove and candidate branches are not observed by the seed runs.
 *   Slot 2 (0x4FF040, stdcall with the object and the packed position; ret 8): returns a list id or a cell id near the position, or 0
 *     (list node in the block, then the own cell, then the neighbouring blocks). Rebuilt as S4R_CAIDarkTribe_Slot2_4FF040. Not reached by the
 *     dark-test or romans1 seed runs.
 *   Slot 3 (0x4FF320, stdcall with the object; ret 4): removes every node of the list (head at +0x206C, count at +0x2070) whose id is the first
 *     id, and sets the flag byte +0x24 when the count falls below 10. Rebuilt as S4R_CAIDarkTribe_Slot3, with the list index helper 0x5005D0
 *     (S4R_CAIDarkTribe_ListIdAt, stdcall, ret 8). Not reached in a 20 s specialist run.
 *   Slot 4 (0x4FF3B0, stdcall with the object and a kind; ret 8): for kind 0x31 the difference of the dwords at +0x2078 and +0x207C, with its
 *     two low bits cleared, is above 0 (and the start is not 0). Rebuilt as S4R_CAIDarkTribe_Slot4. For any other kind the result is false.
 *   Slot 5 (0x4FF3E0, stdcall with the type; ret 8; CAIDarkTribe::Slot5): for type 0x31, when the cell lookup 0x500C20 (called by address;
 *     stdcall, ret 4) gives a non-zero result, a CEvn_Logic (type 0x13A1, wParam the type, lParam the result, sender the byte at +4, now named
 *     `player`) goes to the session through CNetGame::Send (0x57C980, thiscall, ret 4; src/game/net/CNetGame.hpp). Returns true
 *     when sent. The original's SEH frame is not modelled. Whether the lookup result is non-zero in the one dark-test hit is not verified, so
 *     the send path is not seen at runtime.
 *   Slot 6 (0x4FEF10, stdcall with the object, x, y and a flag; ret 0x10): removes the list nodes with the id, sets +0x24 when the count is below
 *     10, and takes the flagged exit (eax = cell | 1) or visits 0x4FFA10. Rebuilt as S4R_CAIDarkTribe_Slot6_4FEF10. Not reached by the seed or
 *     specialist runs. Its leaves are rebuilt too: the vector index search 0x500460 (S4R_CAIDarkTribe_IndexOfValue, stdcall, ret 8; -1 when
 *     absent), the entry flag test 0x501350 (S4R_CAIDarkTribe_EntryFlagged, stdcall, ret 8) and the list node removal 0x501730
 *     (S4R_CAIDarkTribe_ListRemove, thiscall on the list at +0x2068 with the count at +8, ret 8). Slot 6 also needs 0x4FFA10 (large), 0x500310
 *     and 0x4FFC90, which are not rebuilt.
 *   ListIdAt (0x5005D0, stdcall, object and index; ret 8): the id of the node at the index (the head's next, then the next pointer for each
 *     step); 0 when the index is negative or not below the count.
 *   The free S4R_CAIDarkTribe_* functions at the end are the hook thunks: they keep the calling convention of the original and forward to the member.
 */

/* game/ai/CAIDarkTribe.cpp - CAIDarkTribe */
#include "engine/ExeImage.hpp"
#include "game/CDarkTribe.hpp"
#include "s4.h"
#include "game/GoalFinder.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/HexOffset.hpp"
#include "game/map/MapSector.hpp"
#include "game/map/CTiling.hpp"
#include "util/DwordVector.hpp"
#include "game/map/HexDistance.hpp"
#include "engine/IEventEngine.hpp"
#include "game/net/CNetGame.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CGameClock.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/BlockList.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"

using game::ai::darktribe::CAIDarkTribe;

namespace {



/* the cell index of a packed key (x in the low word, y in the high word) */
game::map::CellIndex CellOf(uint32_t key)
{
    const game::map::MapPosition p(static_cast<int>(key));
    return game::map::CellIndex((static_cast<uint32_t>(p.Y()) << 6) + static_cast<uint32_t>(p.X()));
}

/* the dword of a position (y in the high word, x in the low word) */
uint32_t RawOfPosition(game::map::MapPosition p)
{
    return (static_cast<uint32_t>(static_cast<uint16_t>(p.Y())) << 16) + static_cast<uint32_t>(p.X());
}

/* the block position of a building's position word (0x4FF4D0's and Start's packing): the column is (x >> 4) & 0xFFF of the
   signed word, the row is the signed high word >> 4 (the original's sar 4, and sar 20 for the row), packed as (row << 16) + col */
uint32_t BlockPositionOfWord(uint32_t raw)
{
    const uint32_t col = static_cast<uint32_t>(static_cast<int32_t>(raw) >> 4) & 0xFFFu;
    const uint32_t row = static_cast<uint32_t>(static_cast<int32_t>(raw) >> 20);
    return (row << 16) + col;
}

} /* namespace */

namespace game::ai::darktribe {

/* 0x4FF3B0 (slot 4) */
bool CAIDarkTribe::Slot4(uint32_t kind) const
{
    if (kind != 0x31)
        return false;
    int32_t start = static_cast<int32_t>(reinterpret_cast<uintptr_t>(cells.first));
    if (start == 0)
        return false;
    int32_t diff = static_cast<int32_t>(reinterpret_cast<uintptr_t>(cells.last)) - start;
    return (diff & ~3) > 0;
}

/* 0x500EA0 (thiscall on `cells`, one stack argument: the index; ret 4): removes the cell at index. When it is not the last
 * cell, the last cell moves into its place and its cellSlots entry becomes index + 1; the removed cell's entry is cleared and
 * the end drops by one entry. An index past the end does nothing. The callers read no eax. */
void CAIDarkTribe::EraseCell(uint32_t index)
{
    if (cells.first == nullptr)
        return;
    const uint32_t count = cells.Size();
    if (index >= count)
        return;

    const uint32_t removed = cells.first[index];
    const int32_t removedKey = ((static_cast<int32_t>(removed) >> 16) << 6) + static_cast<int32_t>(removed & 0xFFFFu);
    cellSlots[removedKey] = 0;
    if (index < count - 1) {
        const uint32_t moved = cells.first[count - 1];
        cells.first[index] = moved;
        const int32_t movedKey = ((static_cast<int32_t>(moved) >> 16) << 6) + static_cast<int32_t>(moved & 0xFFFFu);
        cellSlots[movedKey] = static_cast<uint16_t>(index + 1);
    }
    cells.last = cells.first + (count - 1);
}

/* 0x500C20 (stdcall with the object; ret 4). See the header. 0x5011E0 and the
 * virtual calls stay original. */
uint32_t CAIDarkTribe::FindBuildCell()
{
    if (!Slot4(0x31))
        return 0;

    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(position));
    const int32_t px = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t py = static_cast<int32_t>(packed) >> 16;
    int32_t best = 0xFFFF;
    int32_t bestIndex = -1;

    for (int32_t i = 0; i < static_cast<int32_t>(cells.Size()); ++i) {
        const uint32_t v = static_cast<uint32_t>(i) < cells.Size() ? cells.first[i] : 0;
        const int32_t x = static_cast<int32_t>(v & 0xFFFFu);
        const int32_t y = static_cast<int32_t>(v) >> 16;
        const uint32_t cellPos = ((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x)) << 4;
        if (game::buildings::CBuildingLists::Instance().HasManakopterHallWithin(
                static_cast<int>(cellPos), *reinterpret_cast<const int32_t *>(&player)))
            continue;
        if (EntryFlagged(game::map::MapSector::Table() + ((y << 6) + x)))
            continue;
        const int32_t distance = game::map::HexDistance(px - x, py - y);
        if (distance < best) {
            best = distance;
            bestIndex = i;
        }
    }
    if (bestIndex == -1)
        return 0;

    const uint32_t sector =
        game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[homeCell]).Sector();
    const uint32_t v = static_cast<uint32_t>(bestIndex) < cells.Size() ? cells.first[bestIndex] : 0;
    S4R_CAIDarkTribe_EraseCell_500EA0(&cells, static_cast<uint32_t>(bestIndex)); /* 0x500EA0 */

    const int32_t x0 = static_cast<int32_t>((v & 0xFFFFu) << 4);
    const int32_t y0 = (static_cast<int32_t>(v) >> 12) & ~0xF;
    const uint8_t *const step = game::ecosector::CEcoManager::Singleton()->TableEntry(3, 0x31);

    for (int32_t y = y0; y < y0 + 16; ++y) {
        int32_t x = x0;
        while (x < x0 + 16) {
            const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
            const uint32_t b = game::map::Landscape::Get().LevelBytes()[width * y + x];
            if (((b & 0xF0) == 0x70 && (b & 0xF) != 0) || ((b & 0xF0) == 0x60 && (b & 0xF) != 0)) {
                x -= static_cast<int8_t>(*step);
            } else if (game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[width * y + x]).Sector() == sector) {
                if (game::buildings::CBuildingLists::Instance().FindSite427610(
                        x, y, *reinterpret_cast<const int32_t *>(&player), 0x31, 0) > game::buildings::LevellingRating::None) {
                    CDarkTribe *const finder = game::GoalFinder::Current();
                    if (finder->CallSlot5(*reinterpret_cast<const int32_t *>(&player), x, y)) {
                        if (NoObjectNear(x, y))
                            return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
                    }
                }
            }
            ++x;
        }
    }
    return 0;
}

/* 0x4FF3E0 (slot 5, stdcall with the object and the type; ret 8). For type 0x31, when the cell lookup 0x500C20 gives a
 * non-zero result, a command (type 0x13A1, wParam the type, lParam the result, sender the byte at +4) goes to the session
 * at g_pNetGame, and the result is true. The original's SEH frame (fs:[0]) is not modelled. */
bool CAIDarkTribe::Slot5(uint32_t type)
{
    if (type != 0x31)
        return false;
    uint32_t result = FindBuildCell();
    if (result == 0)
        return false;
    engine::CEvn_Logic ev(engine::EvnEventType::kConstructBuilding, type, player);
    ev.lParam = result;
    game::net::CNetGame::Current()->Send(&ev);
    return true;
}

/* 0x5005D0 */
uint32_t CAIDarkTribe::ListIdAt(int32_t index) const
{
    if (index < 0 || index >= list.count)
        return 0;
    const ListNode *node = list.head->next;
    for (int32_t i = 0; i < index; ++i)
        node = node->next;
    return node->id;
}

/* unlinks and deletes every list node with the id (the count goes down by one for each) */
void CAIDarkTribe::RemoveListNodesWithId(uint32_t id)
{
    ListNode *head = list.head;
    ListNode *node = head->next;
    while (node != head) {
        ListNode *next = node->next;
        if (node->id == id) {
            node->prev->next = next;
            next->prev = node->prev;
            game_delete(node);
            list.count -= 1;
        }
        node = next;
    }
}

/* 0x4FF320 (slot 3) */
uint32_t CAIDarkTribe::Slot3()
{
    uint32_t first = 0;
    if (list.count == 0)
        return first;

    first = ListIdAt(0);
    RemoveListNodesWithId(first);
    if (list.count < 10)
        fewListEntries = 1;
    return first;
}

/* 0x500460: the index of the value in the block vector, -1 when absent */
int32_t CAIDarkTribe::IndexOfValue(uint32_t value) const
{
    const uint32_t *begin = blocks.first;
    int32_t count = begin ? static_cast<int32_t>(blocks.last - begin) : 0;
    for (int32_t i = 0; i < count; ++i) {
        if (begin[i] == value)
            return i;
    }
    return -1;
}

/* 0x501350: the entry is flagged when bit 0 of byte +0x27 is set and one of bytes +0x21 to +0x23 is set */
bool CAIDarkTribe::EntryFlagged(const map::MapSector *entry)
{
    if ((entry->flags & 1) == 0)
        return false;
    return entry->weight[0] != 0 || entry->weight[1] != 0 || entry->weight[2] != 0;
}

/* 0x5012D0: for each of the six hex neighbours (x + dx, y + dy), in the order of the offset pairs, the cell is taken when it
 * lies inside the area (0 to the maximum on both axes; the maxima are the fields +8 and +0xC, signed, as inclusive bounds).
 * Its cell entry is checked with EntryFlagged: when the entry is not flagged and its byte +0x20 is set, the result is true.
 * False when none qualifies. */
bool CAIDarkTribe::HasMarkedNeighbour(int32_t x, int32_t y) const
{
    const int32_t maxX = width;
    const int32_t maxY = height;
    for (int i = 0; i < 6; ++i) {
        const int32_t cx = x + map::HexOffset::Neighbours()[i].dx;
        const int32_t cy = y + map::HexOffset::Neighbours()[i].dy;
        if (cy < 0 || cy > maxY || cx < 0 || cx > maxX)
            continue;
        const map::MapSector *entry = map::MapSector::Table() + ((cy << 6) + cx);
        if (!EntryFlagged(entry) && entry->level != 0)
            return true;
    }
    return false;
}

/* 0x5013A0: counts the six hex neighbours of (x, y) whose cell is on the map (both coordinates below the width, unsigned) and
 * has bit 4 set in its cell flag byte (index = y * width + x) */
uint32_t CAIDarkTribe::NeighbourFlagCount(int32_t x, int32_t y)
{
    const uint32_t mapWidth = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    uint32_t count = 0;
    for (int i = 0; i < 6; ++i) {
        int32_t dx = map::HexOffset::Neighbours()[i].dx;
        int32_t dy = map::HexOffset::Neighbours()[i].dy;
        uint32_t cx = static_cast<uint32_t>(x + dx);
        uint32_t cy = static_cast<uint32_t>(y + dy);
        if (cx < mapWidth && cy < mapWidth && (flags[cy * mapWidth + cx] & 4) != 0)
            ++count;
    }
    return count;
}

/* 0x500AA0: the 16 x 16 cells of the block at (blockX * 16, blockY * 16) are scanned twice, in the order of the original (rows
 * y, columns x). A cell is only taken when it is not flagged (flags & 5 == 0). The cell is packed as (y << 16) | x and
 * appended when the number of flagged neighbours is more than 4 (first pass) or at least 1 (second pass). The vector is
 * emptied first. Returns true when the vector is not empty. */
bool CAIDarkTribe::ScanBlockCells(uint32_t blockX, uint32_t blockY, util::DwordVector *vec)
{
    vec->last = vec->first;

    const uint32_t x0 = blockX * 16;
    const uint32_t y0 = blockY * 16;
    const uint32_t mapWidth = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();

    for (int pass = 0; pass < 2; ++pass) {
        for (uint32_t j = 0; j < 16; ++j) {
            uint32_t y = y0 + j;
            for (uint32_t i = 0; i < 16; ++i) {
                uint32_t x = x0 + i;
                if ((flags[y * mapWidth + x] & 5) != 0)
                    continue;
                uint32_t flagged = NeighbourFlagCount(x, y);
                bool take = (pass == 0) ? (flagged > 4) : (flagged != 0);
                if (take) {
                    uint32_t packed = (y << 16) + x;
                    vec->InsertN(vec->last, 1, &packed);
                }
            }
        }
    }
    return vec->first != nullptr && vec->last != vec->first;
}

/* 0x501380: the sum of the bytes at +0x21, +0x22 and +0x23 of the entry */
uint32_t CAIDarkTribe::EntryByteSum(const map::MapSector *entry)
{
    return entry->weight[2] + entry->weight[1] + entry->weight[0];
}

/* 0x500600: the index of value among the list ids (ListIdAt), in order; -1 when it is not there */
int32_t CAIDarkTribe::IndexOfId(uint32_t value) const
{
    int32_t count = list.count;
    for (int32_t i = 0; i < count; ++i) {
        if (ListIdAt(i) == value)
            return i;
    }
    return -1;
}

/* 0x500910: the nearest search over the search vector from the packed position and the cursor.
 * Round: the cursor steps forward (wrapping to 0 at the size); the element there is measured with HexDistance; the first
 * element within the threshold is returned with its index. When a round passes the start again, the threshold goes up by
 * one; after 100 rounds the nearest element of the whole vector is returned (its index, or -1 for an empty vector). An empty
 * vector (or one below four bytes) returns -1. */
int32_t CAIDarkTribe::NearestEntry()
{
    util::DwordVector &vec = search;
    if (vec.first == nullptr || ((reinterpret_cast<uintptr_t>(vec.last) - reinterpret_cast<uintptr_t>(vec.first)) & ~static_cast<uintptr_t>(3)) == 0)
        return -1;

    const int32_t x = position.X();
    const int32_t y = position.Y();
    const int32_t start = cursor;
    cursor = start + 1;
    int32_t count = static_cast<int32_t>(vec.Size());
    if (cursor >= count)
        cursor = 0;

    /* the element at index i (0 outside the vector), measured from (x, y) */
    auto distanceAt = [&](int32_t i) -> int32_t {
        uint32_t elem = (i >= 0 && i < count) ? vec.first[i] : 0;
        const game::map::MapPosition e(static_cast<int>(elem));
        int32_t ex = e.X();
        int32_t ey = e.Y();
        return S4R_HexDistance(x - ex, y - ey);
    };

    for (;;) {
        /* one round: from the cursor, until the cursor is back at its start */
        for (;;) {
            int32_t cur = cursor;
            if (distanceAt(cur) <= static_cast<int32_t>(threshold))
                return cur;
            cur = cursor + 1;
            cursor = cur;
            count = static_cast<int32_t>(vec.Size());
            if (cur >= count)
                cursor = 0;
            if (cursor == start)
                break;
        }
        uint32_t rounds = threshold + 1;
        threshold = rounds;
        if (rounds >= 100)
            break;
    }

    /* fallback: the nearest element of the whole vector (the first one at the smallest distance) */
    int32_t best = -1;
    int32_t bestDist = 0xFFFF;
    for (int32_t i = 0; i < count; ++i) {
        int32_t d = distanceAt(i);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

/* 0x5004D0: removes the entry at index from the search vector by moving the last entry into its place and shrinking last by
 * one. A negative index or one not below the size does nothing. (The original also runs a move loop over an empty range; it is
 * left out.) */
void CAIDarkTribe::VectorRemoveAt(int32_t index)
{
    util::DwordVector &vec = search;
    if (index < 0)
        return;
    int32_t size = static_cast<int32_t>(vec.Size());
    if (index >= size)
        return;
    vec.first[index] = vec.first[size - 1];
    vec.last -= 1;
}

/* 0x501720 (ret 8): empty stub; the teardown calls it and it does nothing */
void CAIDarkTribe::NodeList::Stub()
{
}

/* 0x501660 (thiscall, the address of the allocator byte as the stack argument; ret 4; returns this): the constructor. The allocator
 * byte is stored, then a 12-byte sentinel (game_new, the original's operator new) points to itself in both links, the head is the
 * sentinel and the count is 0. */
CAIDarkTribe::NodeList *CAIDarkTribe::NodeList::Construct(const uint8_t *allocByte)
{
    alloc = *allocByte;
    ListNode *sentinel = static_cast<ListNode *>(game_new(sizeof(ListNode)));
    sentinel->next = sentinel;
    sentinel->prev = sentinel;
    head = sentinel;
    count = 0;
    return this;
}

/* 0x501730 (ret 8): unlinks the node, frees it and stores the old next in *outNext */
void CAIDarkTribe::NodeList::Erase(ListNode **outNext, ListNode *node)
{
    ListNode *next = node->next;
    ListNode *prev = node->prev;
    prev->next = next;
    next->prev = prev;
    game_delete(node);
    count -= 1;
    *outNext = next;
}

/* 0x501770 (ret 8): pops the front of the list whose cursor slot is given; the popped node goes to *outNode */
void CAIDarkTribe::NodeList::PopFront(ListNode **cursorSlot, ListNode **outNode)
{
    ListNode *node = *cursorSlot;
    *cursorSlot = node->next;
    *outNode = node;
}

/* 0x4FF920: the base-class reset used by the teardown. Zeroes 0x1000 words at +0x28 and again at +0x2084, and clears four
 * vectors by setting last = first (the copy loops in the binary start at their own end pointer, so they never run; the port
 * keeps only the stores that happen): the records, the blocks, the block counts and the cells. */
void CAIDarkTribe::BaseReset()
{
    for (uint32_t i = 0; i < 0x1000; ++i)
        cellWords[i] = 0;
    records.last = records.first;
    blockCounts.last = blockCounts.first;
    blocks.last = blocks.first;
    cells.last = cells.first;
    for (uint32_t i = 0; i < 0x1000; ++i)
        cellSlots[i] = 0;
}

/* 0x4FECF0 (thiscall, ret 0): teardown. Sets the vtable, runs the base reset, then frees each owned block and clears its
 * slot. The original installs an SEH frame (fs:[0]) around this body and restores it at the end; that frame is not modelled
 * here (nothing in this path throws), so the port has no exception frame. */
void CAIDarkTribe::Teardown()
{
    vptr = EXE_ADDRESS(0x005F5790);
    BaseReset();
    Current() = nullptr;

    game_delete(cells.first);
    cells.first = nullptr;
    cells.last = nullptr;
    cells.end = nullptr;

    /* the list: free every node, then the sentinel */
    ListNode *sentinel = list.head;
    ListNode *head = sentinel->next;
    while (head != sentinel) {
        ListNode *node = nullptr;
        ListNode *nextScratch = nullptr;
        NodeList::PopFront(&head, &node);
        list.Erase(&nextScratch, node);
    }
    game_delete(sentinel);
    list.head = nullptr;
    list.count = 0;

    game_delete(search.first);
    search.first = nullptr;
    search.last = nullptr;
    search.end = nullptr;

    game_delete(blockCounts.first);
    blockCounts.first = nullptr;
    blockCounts.last = nullptr;
    blockCounts.end = nullptr;

    game_delete(blocks.first);
    blocks.first = nullptr;
    blocks.last = nullptr;
    blocks.end = nullptr;

    /* the original passes two words of the cell word table (+0x2004, +0x2008) to the empty stub */
    NodeList::Stub();

    game_delete(records.first);
    records.first = nullptr;
    records.last = nullptr;
    records.end = nullptr;
}

/* 0x4FEBB0 (thiscall on the sub-object at this + 0x28, ret 0): the members are freed in the order of Teardown: the cells, the
 * list (each node popped and erased, then the sentinel), the search, the block counts, the blocks and the records; each first
 * is zeroed with last and end. The object itself is this (the caller's pointer minus 0x28). */
void CAIDarkTribe::ReleaseMembers()
{
    game_delete(cells.first);
    cells.first = nullptr;
    cells.last = nullptr;
    cells.end = nullptr;

    ListNode *sentinel = list.head;
    ListNode *head = sentinel->next;
    while (head != sentinel) {
        ListNode *node = nullptr;
        ListNode *nextScratch = nullptr;
        NodeList::PopFront(&head, &node);
        list.Erase(&nextScratch, node);
    }
    game_delete(sentinel);
    list.head = nullptr;
    list.count = 0;

    game_delete(search.first);
    search.first = nullptr;
    search.last = nullptr;
    search.end = nullptr;

    game_delete(blockCounts.first);
    blockCounts.first = nullptr;
    blockCounts.last = nullptr;
    blockCounts.end = nullptr;

    game_delete(blocks.first);
    blocks.first = nullptr;
    blocks.last = nullptr;
    blocks.end = nullptr;

    game_delete(records.first);
    records.first = nullptr;
    records.last = nullptr;
    records.end = nullptr;
}

/* 0x4FEED0 (slot 0, stdcall, ret 4): deleting destructor. Runs the teardown, then frees the object (unconditionally, as the
 * binary does; the flag argument is not read). The caller has checked for a null object. */
void CAIDarkTribe::Destroy()
{
    Teardown();
    game_delete(this);
}

/* 0x5016E0 (thiscall, ret 8): copies the dwords from begin up to the end pointer (+8 of the vector) into dest, then sets the
 * end pointer to the end of the copy. The binary also writes the old end into its second stack argument, which the
 * caller never reads after the return, so the port omits that store. */
void CAIDarkTribe::CopyTail(void *vector, uint32_t *dest, uint32_t *begin)
{
    uint32_t **endSlot = reinterpret_cast<uint32_t **>(static_cast<uint8_t *>(vector) + 8);
    uint32_t *end = *endSlot;
    uint32_t *d = dest;
    for (uint32_t *p = begin; p != end; ++p)
        *d++ = *p;
    *endSlot = d;
}

/* 0x501410 (stdcall, ret 0x14; the first argument is unused): true when (tx, ty) is one of the six neighbour offsets of (x, y) */
bool CAIDarkTribe::IsNeighbourOffset(int32_t x, int32_t y, int32_t tx, int32_t ty)
{
    const map::HexOffset *offsets = map::HexOffset::Neighbours();
    for (int i = 0; i < map::HexOffset::kNeighbourCount; ++i) {
        if (x + offsets[i].dx == tx && y + offsets[i].dy == ty)
            return true;
    }
    return false;
}

/* 0x500330: the cell word at pos minus 1. pos packs x in its low word and y in its high word, the cell is (y << 6) + x (a stored
 * 0 gives -1). */
int32_t CAIDarkTribe::CellWordMinus1(game::map::MapPosition pos) const
{
    const game::map::CellIndex cell((static_cast<uint32_t>(pos.Y()) << 6) + static_cast<uint32_t>(pos.X()));
    return static_cast<int32_t>(static_cast<uint32_t>(cellWords[cell]) - 1u);
}

/* 0x500310: true when the cell word at pos (CellWordMinus1) is not -1, i.e. the cell has a stored value */
bool CAIDarkTribe::CellHasWord(game::map::MapPosition pos) const
{
    return CellWordMinus1(pos) != -1;
}

/* 0x4FF5B0 (stdcall, object, x, y; ret 0xC): the block of the cell (x >> 4, y >> 4, arithmetic shifts) is packed as
   (by << 16) + bx and tested with CellHasWord; with a word the result is width * by + bx (the width is the area's
   width at +8), otherwise 0. */
int32_t CAIDarkTribe::BlockIndexOfWord(int32_t x, int32_t y) const
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t packed = (static_cast<uint32_t>(by) << 16) + static_cast<uint32_t>(bx);
    if (!CellHasWord(game::map::MapPosition(static_cast<int>(packed))))
        return 0;
    return static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(by) + static_cast<uint32_t>(bx));
}

/* 0x4FF560 (stdcall, object, x, y; ret 0xC): the block (x >> 4, y >> 4) is packed as (by << 16) + bx; the cellSlots entry at
 * (by << 6) + (bx & 0xFFFF) (the cell's index in `cells` + 1) decides: a stored slot gives width * by + bx (the width at +8),
 * a zero slot gives 0. The row is the packed value's signed high word, as the original's sar 16 reads it. */
int32_t CAIDarkTribe::BlockIndexOfSlot(int32_t x, int32_t y) const
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t packed = (static_cast<uint32_t>(by) << 16) + static_cast<uint32_t>(bx);
    const int32_t row = static_cast<int32_t>(packed) >> 16;
    const int32_t col = static_cast<int32_t>(packed & 0xFFFFu);
    if (cellSlots[row * 64 + col] == 0)
        return 0;
    return static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(by) + static_cast<uint32_t>(bx));
}

/* 0x4FF5F0 (stdcall, object, x, y; ret 0xC): the packed block (by << 16) + bx is searched in the block vector (IndexOfValue);
 * a found block gives width * by + bx (the width at +8), otherwise 0. */
int32_t CAIDarkTribe::BlockIndexOfValue(int32_t x, int32_t y) const
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t packed = (static_cast<uint32_t>(by) << 16) + static_cast<uint32_t>(bx);
    if (IndexOfValue(packed) == -1)
        return 0;
    return static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(by) + static_cast<uint32_t>(bx));
}

/* 0x4FF630 (stdcall, object, x, y; ret 0xC; returns bool): the block (x >> 4, y >> 4) is tested with CellHasWord (as in
 * BlockIndexOfWord). With a word, its index (CellWordMinus1) must lie in `records` (signed: -1 and anything past the count
 * give false) and that record's flag word, the high word of the 8 bytes, must be 4. */
bool CAIDarkTribe::BlockRecordFlagIs4(int32_t x, int32_t y) const
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t packed = (static_cast<uint32_t>(by) << 16) + static_cast<uint32_t>(bx);
    const game::map::MapPosition pos(static_cast<int>(packed));
    if (!CellHasWord(pos))
        return false;
    const int32_t index = CellWordMinus1(pos);
    if (index < 0 || index >= static_cast<int32_t>(records.Size()))
        return false;
    return static_cast<uint16_t>(records.first[index] >> 32) == 4;
}

/* 0x4FF4D0 (stdcall, object, x, y; ret 0xC; returns bool): the block (x >> 4, y >> 4) is packed as (by << 16) + bx, tested with
 * CellHasWord, and its index (CellWordMinus1) must lie in `records` (signed: -1 and anything past the count give false). That
 * record's flag word (the low word of its high dword, the original's cmp ax) must be 1 or 2. */
bool CAIDarkTribe::BlockRecordFlagIs1Or2(int32_t x, int32_t y) const
{
    const int32_t bx = x >> 4;
    const int32_t by = y >> 4;
    const uint32_t packed = (static_cast<uint32_t>(by) << 16) + static_cast<uint32_t>(bx);
    const game::map::MapPosition pos(static_cast<int>(packed));
    if (!CellHasWord(pos))
        return false;
    const int32_t index = CellWordMinus1(pos);
    if (index < 0 || index >= static_cast<int32_t>(records.Size()))
        return false;
    const uint16_t flag = static_cast<uint16_t>(records.first[index] >> 32);
    return flag == 1 || flag == 2;
}

/* 0x501640 (thiscall, no arguments, plain ret): the element count of the 8-byte record vector (0 when its first is null) */
uint32_t CAIDarkTribe::RecordCount(const CellRecordVector *recordVector)
{
    return static_cast<uint32_t>(recordVector->Size());
}

/* 0x500640: walks the entries by index (ListIdAt gives the id). An entry whose key ((id >> 4) & 0xFFFF0000 plus (id >> 4) &
 * 0xFFF) equals key has its list nodes removed (and freed with game_delete) and the count is decreased for each; the index
 * then stays, since the next id moves into it. The flag at +0x24 is set when fewer than 10 are left. */
void CAIDarkTribe::RemoveKeyed(uint32_t key)
{
    int32_t bound = list.count;
    if (bound <= 0)
        return;
    int32_t index = 0;
    do {
        const uint32_t id = ListIdAt(index);
        const int32_t shifted = static_cast<int32_t>(id) >> 4;
        const uint32_t entryKey = (static_cast<uint32_t>(shifted) & 0xFFFF0000u) + (static_cast<uint32_t>(shifted) & 0xFFFu);
        if (entryKey == key) {
            if (list.count != 0)
                RemoveListNodesWithId(id);
            bound = list.count;
            if (bound < 10)
                fewListEntries = 1;
        } else {
            ++index;
        }
    } while (index < bound);
}

/* 0x5001D0: the 8-byte record at index of the record vector is replaced by the 6 bytes at record (a dword key, then a word).
 * The cell word of the old key (cell (y << 6) + x, the key being (y << 16) + x) is cleared; the cell word of the new key is set
 * to index + 1 (its low 16 bits). Returns false when index is negative or past the end (nothing changes). */
bool CAIDarkTribe::SetRecord(int32_t index, const uint8_t *record)
{
    if (index < 0)
        return false;
    if (index >= static_cast<int32_t>(records.Size()))
        return false;
    uint8_t *rec = reinterpret_cast<uint8_t *>(records.first + index);
    const uint32_t oldKey = *reinterpret_cast<uint32_t *>(rec);
    cellWords[CellOf(oldKey)] = 0;
    *reinterpret_cast<uint32_t *>(rec) = *reinterpret_cast<const uint32_t *>(record);
    *reinterpret_cast<uint16_t *>(rec + 4) = *reinterpret_cast<const uint16_t *>(record + 4);
    const uint32_t newKey = *reinterpret_cast<const uint32_t *>(record);
    cellWords[CellOf(newKey)] = static_cast<uint16_t>(index + 1);
    return true;
}

/* 0x500180 (thiscall, one stack argument, ret 4): appends the 8-byte record at the pointer to the record vector (the generic
 * InsertN at its end, the instance 0x501780), then sets the cell word of its key to the new count, which is the new index + 1. */
void CAIDarkTribe::AppendRecord(const uint64_t *record)
{
    const uint32_t oldCount = records.Size();
    records.InsertN(records.last, 1, record);
    cellWords[CellOf(static_cast<uint32_t>(*record))] = static_cast<uint16_t>(oldCount + 1);
}

/* 0x500260: removes the record at index of the record vector. The cell word of the last record's key is cleared and the last
 * record is dropped; when index is not the last one, the record at index is replaced by it through SetRecord. Negative or
 * past-the-end indices change nothing. The original's copy loop before the drop starts at the end of the vector and never
 * runs, so it is not ported. */
void CAIDarkTribe::RemoveRecord(int32_t index)
{
    const int32_t count = static_cast<int32_t>(records.Size());
    if (index < 0 || index >= count)
        return;
    const uint64_t last = records.first[count - 1];
    cellWords[CellOf(static_cast<uint32_t>(last))] = 0;
    records.last -= 1;
    if (index < count - 1)
        SetRecord(index, reinterpret_cast<const uint8_t *>(&last));
}

/* 0x500360: the entry at index (the block vector, the block count vector). Its key (the block vector's element at index)
 * removes the list nodes with RemoveKeyed; then in each vector the element at index is replaced by the last one and the
 * vector shrinks by one (the original's copy loop runs over an empty range, so nothing else moves). An index outside the
 * block vector does nothing. */
void CAIDarkTribe::RemoveIndex(int32_t index)
{
    if (index < 0)
        return;
    if (index >= static_cast<int32_t>(blocks.Size()))
        return;
    RemoveKeyed(blocks.first[index]);
    /* the last element takes the place of the removed one (the count vector is assumed to be the same size, as the original
     * assumes) */
    blocks.first[index] = blocks.first[blocks.Size() - 1];
    blocks.last -= 1;
    blockCounts.first[index] = blockCounts.first[blockCounts.Size() - 1];
    blockCounts.last -= 1;
}

/* 0x500560: the index of value in the search vector, -1 when absent or when the vector is empty (the generic
 * msvc6::Vector::IndexOf) */
int32_t CAIDarkTribe::IndexOfVectorValue(uint32_t value) const
{
    return search.IndexOf(value);
}

/* 0x4FFC90 helpers. A cell record is the 8-byte entry of the record vector: its key in the low dword and its value in the
 * high dword (only the low word of the value is tested by the original). */
void CAIDarkTribe::VisitSetRecord(int32_t index, uint32_t key, uint16_t value)
{
    uint8_t rec[6];
    *reinterpret_cast<uint32_t *>(rec) = key;
    *reinterpret_cast<uint16_t *>(rec + 4) = value;
    SetRecord(index, rec);
}

/* true when the record at the cell word of pos has value word 1 or 2 (0x4FFC90's neighbour probes; -1 and out of range give false) */
bool CAIDarkTribe::VisitNeighbourMarked(game::map::MapPosition pos) const
{
    const int32_t index = CellWordMinus1(pos);
    if (index < 0)
        return false;
    if (static_cast<uint32_t>(index) >= RecordCount(&records))
        return false;
    const uint16_t value = static_cast<uint16_t>(records.first[index] >> 32);
    return value == 1 || value == 2;
}

/* the flagged branch of 0x4FFC90: the packed position joins the block vector (with a 0 in the count vector) when it is not
 * there yet, and the search vector when it is not there */
void CAIDarkTribe::VisitFlaggedInsert(uint32_t packed)
{
    if (IndexOfValue(packed) == -1) {
        const uint32_t key = packed;
        S4R_DwordVector_InsertN_42F6E0(&blocks, blocks.last, 1, &key);
        const uint32_t zero = 0;
        S4R_DwordVector_InsertN_42F6E0(&blockCounts, blockCounts.last, 1, &zero);
    }
    if (IndexOfVectorValue(packed) == -1) {
        const uint32_t value = packed;
        S4R_DwordVector_InsertN_42F6E0(&search, search.last, 1, &value);
    }
}

/* the unflagged branch of 0x4FFC90 (after the flagged test failed): the record of the cell word is set to 4 when the cell above
 * is a marked record, nothing when the cell below is, and otherwise to 1; a new cell is then recorded in the cell vector
 * with its count plus one in the slot table */
void CAIDarkTribe::VisitNeighbours(uint32_t packed, uint32_t x, int32_t y)
{
    const int32_t index = CellWordMinus1(game::map::MapPosition(static_cast<int>(packed)));
    if (index == -1)
        return;
    uint32_t key = 0;
    uint32_t value = 0;
    if (index >= 0 && static_cast<uint32_t>(index) < RecordCount(&records)) {
        key = static_cast<uint32_t>(records.first[index]);
        value = static_cast<uint32_t>(records.first[index] >> 32);
    }
    if (static_cast<uint16_t>(value) != 0)
        return;
    const bool upFlag = y > 0 && VisitNeighbourMarked(game::map::MapPosition::Pack(static_cast<int32_t>(x), y - 1));
    const bool downFlag = y < height && VisitNeighbourMarked(game::map::MapPosition::Pack(static_cast<int32_t>(x), y + 1));
    if (upFlag) {
        VisitSetRecord(index, key, 4);
        return;
    }
    if (downFlag)
        return;
    VisitSetRecord(index, key, 1);
    RecordCellIfNew(key);
}

/* the cell tail of 0x4FFC90 and 0x500F30: when the cell of key has no slot, the key joins the cells vector and the slot takes
 * the new count (the old size plus one) */
void CAIDarkTribe::RecordCellIfNew(uint32_t key)
{
    uint16_t *slot = &cellSlots[CellOf(key)];
    if (*slot != 0)
        return;
    const uint32_t oldSize = cells.Size();
    const uint32_t newKey = key;
    S4R_DwordVector_InsertN_42F6E0(&cells, cells.last, 1, &newKey);
    *slot = static_cast<uint16_t>(oldSize + 1);
}

/* 0x500F30 (stdcall, ret 4): the teardown sweep. It does nothing unless cellChanged is set, which it then clears. For each record
 * in order (the count is taken once, at the start): a record with value 0 is skipped when its position is in the block vector;
 * otherwise a marked cell above it (value 1 or 2 in the neighbour's record) sets it to 4, and a marked cell below it leaves it
 * alone, and when neither holds the record is set to 1 and its cell recorded. A record with value 1 only records its cell when
 * the cell has no slot yet. The result is true when a record was set (1 or 4). */
bool CAIDarkTribe::SweepRecords()
{
    if (cellChanged == 0)
        return false;
    cellChanged = 0;
    bool result = false;
    const int32_t count = static_cast<int32_t>(RecordCount(&records));
    for (int32_t i = 0; i < count; ++i) {
        const uint64_t entry = records.first[i];
        const uint32_t pos = static_cast<uint32_t>(entry);
        const uint16_t value = static_cast<uint16_t>(entry >> 32);
        const game::map::MapPosition at(static_cast<int>(pos));
        const int32_t x = at.X();
        const int32_t y = at.Y();
        if (value != 0) {
            if (value == 1)
                RecordCellIfNew(pos);
            continue;
        }
        if (IndexOfValue(pos) != -1)
            continue;
        const bool upFlag = y > 0 && VisitNeighbourMarked(game::map::MapPosition::Pack(x, y - 1));
        if (upFlag) {
            VisitSetRecord(i, pos, 4);
            result = true;
            continue;
        }
        const bool downFlag = y < height && VisitNeighbourMarked(game::map::MapPosition::Pack(x, y + 1));
        if (downFlag)
            continue;
        VisitSetRecord(i, pos, 1);
        RecordCellIfNew(pos);
        result = true;
    }
    return result;
}

/* 0x4FFC90 (stdcall, ret 8): visits the cell at the packed position (x in the low word, y in the high word) inside the area
 * given by the width and height (exclusive). An unflagged cell with a marked neighbour is recorded (its record is appended
 * when the cell has no word yet); a flagged one goes to the block and search vectors, and an unflagged one to the neighbour
 * branch above. The original's callers do not read a result. */
void CAIDarkTribe::VisitCell(uint32_t packed)
{
    const game::map::MapPosition at(static_cast<int>(packed));
    const uint32_t x = static_cast<uint32_t>(at.X());
    const int32_t y = at.Y();
    if (static_cast<int32_t>(x) >= width || y < 0 || y >= height)
        return;
    map::MapSector *cell = map::MapSector::At(x, static_cast<uint32_t>(y));
    if (cell->level != 0) {
        if (!CellHasWord(at)) {
            const uint64_t record = packed;
            AppendRecord(&record);
        }
        if (!EntryFlagged(cell)) {
            VisitNeighbours(packed, x, y);
            return;
        }
    } else {
        if (!HasMarkedNeighbour(static_cast<int32_t>(x), y))
            return;
        if (!EntryFlagged(cell))
            return;
    }
    VisitFlaggedInsert(packed);
}

/* 0x4FFA10 (stdcall, ret 0xC): the visit of one cell with a flag byte (the low byte of the second argument). The original's
 * branches, in order: the bounds (x below the width, y inside the height; x is the low word and never negative). Unflagged: a
 * cell with a word and a zero byte at +0x20 loses its record, index and vector entries, is visited again, and gets its flag
 * byte set; anything else returns. Flagged: a cell without a word is visited, the packed position goes to the search vector
 * (and, when absent from the block vector, to the block and count vectors with 0), and the cell's entry test 0x501350 ends the
 * call when it passes. Otherwise the flag byte is set and each of the six neighbours that lie inside (both bounds inclusive)
 * and that CTiling slot 8 accepts is visited. Last, the entries are removed from the search and block vectors, and the record
 * of the cell below (word minus 1 in the table) is returned.
 *
 * Result: the original returns that record in edx (first dword) and eax (second dword), and the port returns it as a 64-bit
 * value with the first dword in the high half. Every other exit leaves edx:eax undefined in the original, and the port
 * returns 0. The only caller, CAIDarkTribe slot 6 (0x4FEF10), passes edx:eax through, so only the success value is a contract.
 * Its return value is read only at that exit. The out-record writes of the original land in its own locals and are dead. */
uint64_t CAIDarkTribe::VisitFlagged(uint32_t packed, uint32_t flagArg)
{
    const game::map::MapPosition at(static_cast<int>(packed));
    const int32_t x = at.X();
    const int32_t y = at.Y();
    if (x >= width || y < 0 || y >= height)
        return 0;
    map::MapSector *cell = map::MapSector::At(static_cast<uint32_t>(x), static_cast<uint32_t>(y));

    if (static_cast<uint8_t>(flagArg) == 0) {
        if (!CellHasWord(at) || cell->level != 0)
            return 0;
        RemoveRecord(CellWordMinus1(at));
        RemoveIndex(IndexOfValue(packed));
        VectorRemoveAt(IndexOfVectorValue(packed));
        VisitCell(packed);
        cellChanged = 1;
        return 0;
    }

    if (!CellHasWord(at))
        VisitCell(packed);
    if (IndexOfVectorValue(packed) == -1) {
        const uint32_t value = packed;
        S4R_DwordVector_InsertN_42F6E0(&search, search.last, 1, &value);
    }
    if (IndexOfValue(packed) == -1) {
        const uint32_t key = packed;
        S4R_DwordVector_InsertN_42F6E0(&blocks, blocks.last, 1, &key);
        const uint32_t zero = 0;
        S4R_DwordVector_InsertN_42F6E0(&blockCounts, blockCounts.last, 1, &zero);
    }
    if (EntryFlagged(cell))
        return 0;
    cellChanged = 1;

    /* the six neighbours, in the table order (dx, dy pairs), both bounds inclusive */
    for (uint32_t k = 0; k < 6; ++k) {
        const int32_t nx = map::HexOffset::Neighbours()[k].dx + x;
        const int32_t ny = map::HexOffset::Neighbours()[k].dy + y;
        if (ny < 0 || ny > height || nx < 0 || nx > width)
            continue;
        if (map::TileRecord::FindLinkedMatch(x, y, nx, ny))
            VisitCell((static_cast<uint32_t>(ny) << 16) + static_cast<uint32_t>(nx));
    }

    const int32_t searchAt = IndexOfVectorValue(packed);
    if (searchAt != -1)
        VectorRemoveAt(searchAt);
    const int32_t idsAt = IndexOfValue(packed);
    if (idsAt != -1)
        RemoveIndex(idsAt);

    /* the word of the cell below (x, y + 1) gives the index of the record to return */
    const uint32_t below = (static_cast<uint32_t>(y + 1) << 16) + static_cast<uint32_t>(x);
    const int32_t t = CellWordMinus1(game::map::MapPosition(static_cast<int>(below)));
    if (t < 0)
        return 0;
    const uint32_t begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records.first));
    const uint32_t end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records.last));
    const int32_t count = begin ? static_cast<int32_t>(end - begin) >> 3 : 0;
    if (t >= count)
        return 0;
    const uint32_t *rec = reinterpret_cast<const uint32_t *>(begin + 8u * static_cast<uint32_t>(t));
    return (static_cast<uint64_t>(rec[0]) << 32) | rec[1];
}

/* The search of slot 2 (0x4FF040). Every exit returns its result here; the caller frees the local vector. In order:
 *  1. the list (ListIdAt): when the block of a node is this block and the node is a neighbour of (x, y), return its id;
 *  2. the own cell, when its entry byte sum is nonzero and the block scan of the cell fills the vector: the first vector cell
 *     that is a neighbour of (x, y) is returned at once;
 *  3. the block vector, last hit wins: for each block that is a neighbour of (cx, cy), with a nonzero byte sum and a nonempty
 *     block scan, the first vector cell that neighbours (x, y) becomes the result and sets the found flag, and the loop
 *     continues. A block with no neighbouring cell returns vec[0] at once when no block has been found yet, and otherwise the
 *     loop continues. The result is 0 when nothing matched. */
uint32_t CAIDarkTribe::Slot2Search(uint32_t packed, util::DwordVector &vec)
{
    const game::map::MapPosition at(static_cast<int>(packed));
    const uint32_t x = static_cast<uint32_t>(at.X());
    const int32_t y = at.Y();
    const int32_t cx = static_cast<int32_t>(x) >> 4;
    const int32_t cy = y >> 4;
    const uint32_t block = (static_cast<uint32_t>(cy) << 16) + static_cast<uint32_t>(cx);
    const int32_t xi = static_cast<int32_t>(x);

    if (IndexOfValue(block) != -1) {
        const int32_t count = list.count;
        for (int32_t i = 0; i < count; ++i) {
            const uint32_t id = ListIdAt(i);
            const game::map::MapPosition t(static_cast<int>(id));
            const uint32_t tx = static_cast<uint32_t>(t.X());
            const int32_t ty = t.Y();
            const uint32_t tblock = (static_cast<uint32_t>(ty >> 4) << 16) + (tx >> 4);
            if (tblock == block && IsNeighbourOffset(xi, y, static_cast<int32_t>(tx), ty))
                return id;
        }
    }

    map::MapSector *cell = map::MapSector::At(static_cast<uint32_t>(cx), static_cast<uint32_t>(cy));
    if (EntryByteSum(cell) != 0 && ScanBlockCells(static_cast<uint32_t>(cx), static_cast<uint32_t>(cy), &vec)) {
        for (uint32_t *p = vec.first; p != nullptr && p != vec.last; ++p) {
            const uint32_t cand = *p;
            if (IsNeighbourOffset(xi, y, game::map::MapPosition(static_cast<int>(cand)).X(), game::map::MapPosition(static_cast<int>(cand)).Y()))
                return cand;
        }
    }

    uint32_t ret = 0;
    bool found = false;
    const uint32_t *begin = blocks.first;
    const int32_t blockCount = begin ? static_cast<int32_t>(blocks.last - begin) : 0;
    for (int32_t i = 0; i < blockCount; ++i) {
        const uint32_t b = begin[i];
        const game::map::MapPosition bp(static_cast<int>(b));
        const uint32_t bx = static_cast<uint32_t>(bp.X());
        const int32_t by = bp.Y();
        if (!IsNeighbourOffset(cx, cy, static_cast<int32_t>(bx), by))
            continue;
        map::MapSector *entry = map::MapSector::At(bx, static_cast<uint32_t>(by));
        if (EntryByteSum(entry) == 0)
            continue;
        if (!ScanBlockCells(bx, static_cast<uint32_t>(by), &vec))
            continue;
        bool hit = false;
        for (uint32_t *p = vec.first; p != nullptr && p != vec.last; ++p) {
            const uint32_t cand = *p;
            if (IsNeighbourOffset(xi, y, game::map::MapPosition(static_cast<int>(cand)).X(), game::map::MapPosition(static_cast<int>(cand)).Y())) {
                ret = cand;
                found = true;
                hit = true;
                break;
            }
        }
        if (!hit && !found) {
            ret = *vec.first;
            return ret;
        }
    }
    return ret;
}

/* 0x4FF040 (slot 2, stdcall, ret 8: self, packed). The local vector is freed on every exit (0x5AFEF6 in the binary). */
uint32_t CAIDarkTribe::Slot2(uint32_t packed)
{
    util::DwordVector vec{};
    const uint32_t result = Slot2Search(packed, vec);
    game_delete(vec.first);
    return result;
}

/* 0x4FEF10 (slot 6, stdcall, ret 0x10: self, x, y, flagArg). The id (y << 16) + x is searched in the list; when it is found,
 * every node with that id is removed (the cursor is advanced by PopFront before Erase frees the node), and the flag at
 * +0x24 is set when fewer than 10 nodes are left. Then the block position ((y >> 4) << 16) + (x >> 4) is looked up in the
 * block vector: when absent it is visited through VisitFlagged. When present, its count is incremented in place;
 * a count above 0x10 visits, and otherwise the cell is visited unless it is flagged (EntryFlagged). On that flagged exit the
 * original returns the entry pointer's low byte replaced by 1 in eax (the 0x501350 result); edx is not set there. */
uint64_t CAIDarkTribe::Slot6(int32_t x, int32_t y, uint32_t flagArg)
{
    const uint32_t id = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const int32_t cx = x >> 4;
    const int32_t cy = y >> 4;
    const uint32_t block = (static_cast<uint32_t>(cy) << 16) + static_cast<uint32_t>(cx);

    if (IndexOfId(id) != -1) {
        ListNode *sentinel = list.head;
        if (list.count != 0) {
            ListNode *cur = sentinel->next;
            while (cur != sentinel) {
                ListNode *node = cur;
                if (node->id == id) {
                    ListNode *popped = nullptr;
                    NodeList::PopFront(&cur, &popped);
                    ListNode *scratch = nullptr;
                    list.Erase(&scratch, popped);
                } else {
                    cur = node->next;
                }
            }
        }
        if (list.count < 10)
            fewListEntries = 1;
    }

    const int32_t index = IndexOfValue(block);
    if (index == -1)
        return VisitFlagged(block, flagArg);

    uint32_t *counts = blockCounts.first;
    counts[index] += 1;
    if (static_cast<int32_t>(counts[index]) > 0x10)
        return VisitFlagged(block, flagArg);

    const map::MapSector *cell = map::MapSector::At(static_cast<uint32_t>(cx), static_cast<uint32_t>(cy));
    if (EntryFlagged(cell))
        return static_cast<uint64_t>((static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cell)) & 0xFFFFFF00u) | 1u);
    return VisitFlagged(block, flagArg);
}

} /* namespace game::ai::darktribe */

/* 0x5014D0 (stdcall, ret 4): slot 1's first call. Orders a manakopter hall (building kind 0x50) when the player has none
   (CBuildingLists::FirstObject returns 0), the player's hall timer is due, and 0x428AE0 finds a site for it. The order is
   the event 0x13A1 with wParam 0x50 and lParam = the site, sent to the session (CNetGame::Send, 0x57C980).
   The timer: the tick minus the table value of the player (0x72C250) divided by 14 (the original's multiply-shift
   sequence) must exceed the record's word at +0x4C. The table at 0x72C22C must be above 0 for the player.
   The player index is the dword at +4 (the original's load; the three padding bytes are zero in practice). The original's
   SEH frame is not rebuilt: there are no C++ exceptions in this build. */
void CAIDarkTribe::RequestManakopterHall()
{
    /* the unnamed per-player tables: a limit (0x72C22C) and the timer origin (0x72C250), dwords by player */
    static const int32_t *const kHallLimit = reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x0072C22C));
    static const uint32_t *const kHallOrigin = reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0072C250));
    /* the player records: a pointer table indexed by 95 * player (AIPlayerRecordSlot, 0x805F50) */
    static const uint8_t *const *const kPlayerRecords = reinterpret_cast<const uint8_t *const *>(EXE_ADDRESS(0x00805F50));

    const uint32_t p = *reinterpret_cast<const uint32_t *>(&player);
    if (kHallLimit[p] <= 0)
        return;
    if (game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(p), 0x50) != 0)
        return;

    const uint8_t *record = kPlayerRecords[p * 95];
    const uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t delta = tick - kHallOrigin[p];
    /* the unsigned division by 14 as the original computes it: a multiply by 1/7 and a shift */
    const uint32_t hi = static_cast<uint32_t>((static_cast<uint64_t>(delta) * 0x24924925u) >> 32);
    const uint32_t due = (((delta - hi) >> 1) + hi) >> 3;
    if (static_cast<int32_t>(due) <= *reinterpret_cast<const int32_t *>(record + 0x4C))
        return;

    /* the hall site: the first manakopter hall position of the player that the site test accepts, 0 when there is none */
    const uint32_t site = game::buildings::CBuildingLists::Instance().FindManakopterHallSite(p);
    if (site == 0)
        return;

    engine::CEvn_Logic ev(engine::EvnEventType::kConstructBuilding, 0x50, player);
    ev.lParam = site;
    game::net::CNetGame::Current()->Send(&ev);
}

/* 0x500700 (stdcall, ret 4): the slot 1 teardown drain. It returns at once unless fewListEntries is set, which it clears.
   With 0x14 or more list nodes it stops there too. Otherwise it walks from the nearest search entry: when that entry's sector
   has no bytes, the entry is removed from the search vector; else the candidate cells of its block are gathered, and the first
   candidate not yet in the list is appended to the list, and the walk goes on from the new nearest entry. The walk stops when
   the flag is clear, the entry is -1, the list reaches 0x14 nodes, or no candidate is new. The candidates vector is freed on
   exit. The original's SEH frame (the try state at esp-4) is not rebuilt: there are no C++ exceptions in this build. */
void CAIDarkTribe::ExpandFrontier()
{
    if (fewListEntries == 0)
        return;
    fewListEntries = 0;
    if (list.count >= 0x14)
        return;

    util::DwordVector vec{};
    bool flag = true;
    int32_t index = NearestEntry();
    while (list.count < 0x14) {
        if (index == -1 || !flag)
            break;
        flag = false;

        const uint32_t key = (index >= 0 && static_cast<unsigned>(index) < search.Size()) ? search.first[index] : 0u;
        const uint32_t x = key & 0xFFFFu;
        const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(key) >> 16);
        map::MapSector *entry = map::MapSector::At(x, y);

        int32_t next = -1;
        if (EntryByteSum(entry) == 0) {
            VectorRemoveAt(index);
        } else if (ScanBlockCells(x, y, &vec)) {
            for (uint32_t *p = vec.first; p != nullptr && p != vec.last; ++p) {
                const uint32_t value = *p;
                if (IndexOfId(value) == -1) {
                    /* the node is linked before the old tail: head->prev is the tail, the node's prev and next are set
                       as the original does (a null tail links the node to itself) */
                    ListNode *head = list.head;
                    ListNode *tail = head->prev;
                    ListNode *node = static_cast<ListNode *>(game_new(sizeof(ListNode)));
                    node->next = head;
                    node->prev = tail ? tail : node;
                    head->prev = node;
                    node->prev->next = node;
                    node->id = value;
                    flag = true;
                    list.count++;
                    next = NearestEntry();
                    break;
                }
            }
        }
        index = next;
    }
    game_delete(vec.first);
}

/* ---- hook entry points: the originals' calling conventions, each forwards to the member ---- */

namespace {
inline CAIDarkTribe *Tribe(void *self) { return static_cast<CAIDarkTribe *>(self); }
}

bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind) { return Tribe(self)->Slot4(kind); }
bool CC_STDCALL S4R_CAIDarkTribe_Slot5(void *self, uint32_t type) { return Tribe(self)->Slot5(type); }
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self) { return Tribe(self)->Slot3(); }
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index) { return Tribe(self)->ListIdAt(index); }
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfValue(void *self, uint32_t value) { return Tribe(self)->IndexOfValue(value); }

bool CC_STDCALL S4R_CAIDarkTribe_RecordSweep_500F30(void *self) { return Tribe(self)->SweepRecords(); }
void CC_STDCALL S4R_CAIDarkTribe_ExpandFrontier_500700(void *self) { Tribe(self)->ExpandFrontier(); }
void CC_STDCALL S4R_CAIDarkTribe_RequestManakopterHall_5014D0(void *self) { Tribe(self)->RequestManakopterHall(); }

bool CC_STDCALL S4R_CAIDarkTribe_EntryFlagged(void *self, const void *entry)
{
    (void)self;
    return CAIDarkTribe::EntryFlagged(static_cast<const game::map::MapSector *>(entry));
}

/* 0x5019D0 (cdecl, three arguments first, last, dest): copies the dwords of [first, last) to dest; returns the end of the copy */
uint32_t *CC_CDECL S4R_DwordCopy_5019D0(const uint32_t *first, const uint32_t *last, uint32_t *dest)
{
    while (first != last)
        *dest++ = *first++;
    return dest;
}

/* 0x417E10 (thiscall with two stack arguments, ret 8): an empty function of the vector code (the original is `ret 8`) */
void CC_THISCALL S4R_Vector_417E10(void *self, uint32_t a, uint32_t b)
{
    (void)self;
    (void)a;
    (void)b;
}

/* 0x501A00 (cdecl): if dst is not null, *dst = *src */
void CC_CDECL S4R_CopyDwordIfSet_501A00(uint32_t *dst, const uint32_t *src)
{
    if (dst != nullptr)
        *dst = *src;
}

bool CC_STDCALL S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(void *area, int32_t x, int32_t y) { return Tribe(area)->HasMarkedNeighbour(x, y); }
void CC_STDCALL S4R_CAIDarkTribe_Visit_4FFC90(void *self, uint32_t packed) { Tribe(self)->VisitCell(packed); }
uint64_t CC_STDCALL S4R_CAIDarkTribe_Visit_4FFA10(void *self, uint32_t packed, uint32_t flagArg) { return Tribe(self)->VisitFlagged(packed, flagArg); }
uint64_t CC_STDCALL S4R_CAIDarkTribe_Slot6_4FEF10(void *self, int32_t x, int32_t y, uint32_t flagArg) { return Tribe(self)->Slot6(x, y, flagArg); }

uint32_t CC_STDCALL S4R_CAIDarkTribe_NeighbourFlagCount(uint32_t unused, int32_t x, int32_t y)
{
    (void)unused;
    return CAIDarkTribe::NeighbourFlagCount(x, y);
}

void CC_STDCALL S4R_CAIDarkTribe_VectorRemoveAt_5004D0(void *self, int32_t index) { Tribe(self)->VectorRemoveAt(index); }

void CC_THISCALL S4R_CAIDarkTribe_ListStub_501720(void *self, uint32_t unusedA, uint32_t unusedB)
{
    (void)self;
    (void)unusedA;
    (void)unusedB;
    CAIDarkTribe::NodeList::Stub();
}

/* argument order as the caller pushes it: outNext first, then node */
void CC_THISCALL S4R_CAIDarkTribe_ListErase_501730(void *self, uint32_t *outNext, uint32_t *node)
{
    static_cast<CAIDarkTribe::NodeList *>(self)->Erase(reinterpret_cast<CAIDarkTribe::ListNode **>(outNext), reinterpret_cast<CAIDarkTribe::ListNode *>(node));
}

/* the second stack argument is not read */
uint32_t *CC_THISCALL S4R_CAIDarkTribe_ListPopFront_501770(uint32_t *headSlot, uint32_t *outNode, uint32_t unused)
{
    (void)unused;
    CAIDarkTribe::NodeList::PopFront(reinterpret_cast<CAIDarkTribe::ListNode **>(headSlot), reinterpret_cast<CAIDarkTribe::ListNode **>(outNode));
    return outNode; /* the callers read through eax */
}

void *CC_THISCALL S4R_CAIDarkTribe_NodeList_Construct_501660(void *self, const uint8_t *allocByte)
{
    return static_cast<CAIDarkTribe::NodeList *>(self)->Construct(allocByte);
}

void CC_STDCALL S4R_CAIDarkTribe_BaseReset_4FF920(void *self) { Tribe(self)->BaseReset(); }
void CC_THISCALL S4R_CAIDarkTribe_Teardown_4FECF0(void *self) { Tribe(self)->Teardown(); }
/* 0x4FEBB0: the caller's pointer is the sub-object at this + 0x28 */
void CC_THISCALL S4R_CAIDarkTribe_ReleaseMembers_4FEBB0(void *self) { Tribe(static_cast<uint8_t *>(self) - 0x28)->ReleaseMembers(); }

void CC_STDCALL S4R_CAIDarkTribe_Slot0_4FEED0(void *self)
{
    if (self == nullptr)
        return;
    Tribe(self)->Destroy();
}

namespace {
/* a stdcall function with the object as its one argument and ret 4 */
}

/* 0x4FEEF0 (slot 1, stdcall, ret 4): the teardown wrapper. It calls three helpers with the object, in this order: 0x5014D0
   (RequestManakopterHall, rebuilt and hooked), 0x500700 (ExpandFrontier, rebuilt and hooked) and 0x500F30 (the
   record sweep, rebuilt as SweepRecords and hooked). All three are stdcall with ret 4, so they are called at their original addresses. */
void CC_STDCALL S4R_CAIDarkTribe_Slot1_4FEEF0(void *self)
{
    S4R_CAIDarkTribe_RequestManakopterHall_5014D0(self);
    S4R_CAIDarkTribe_ExpandFrontier_500700(self);
    S4R_CAIDarkTribe_RecordSweep_500F30(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CAIDarkTribe_CopyTail_5016E0(void *self, uint32_t *dest, uint32_t *begin) { CAIDarkTribe::CopyTail(self, dest, begin); }

bool CC_STDCALL S4R_CAIDarkTribe_IsNeighbourOffset_501410(uint32_t unusedA, int32_t x, int32_t y, int32_t tx, int32_t ty)
{
    (void)unusedA;
    return CAIDarkTribe::IsNeighbourOffset(x, y, tx, ty);
}

uint32_t CC_STDCALL S4R_CAIDarkTribe_EntryByteSum(void *unused, const uint8_t *entry)
{
    (void)unused;
    return CAIDarkTribe::EntryByteSum(reinterpret_cast<const game::map::MapSector *>(entry));
}

int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfId(void *self, uint32_t value) { return Tribe(self)->IndexOfId(value); }
int32_t CC_STDCALL S4R_CAIDarkTribe_NearestEntry(void *self) { return Tribe(self)->NearestEntry(); }
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot2_4FF040(void *self, uint32_t packed) { return Tribe(self)->Slot2(packed); }

bool CC_STDCALL S4R_CAIDarkTribe_ScanBlockCells_500AA0(uint32_t unusedArg1, uint32_t blockX, uint32_t blockY, uint32_t unusedArg4, util::DwordVector *vec)
{
    (void)unusedArg1;
    (void)unusedArg4;
    return CAIDarkTribe::ScanBlockCells(blockX, blockY, vec);
}

int32_t CC_STDCALL S4R_CAIDarkTribe_CellWordMinus1_500330(void *self, uint32_t pos) { return Tribe(self)->CellWordMinus1(game::map::MapPosition(static_cast<int>(pos))); }
bool CC_STDCALL S4R_CAIDarkTribe_CellHasWord_500310(void *self, uint32_t pos) { return Tribe(self)->CellHasWord(game::map::MapPosition(static_cast<int>(pos))); }
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfWord_4FF5B0(void *self, int32_t x, int32_t y)
{
    const int32_t result = Tribe(self)->BlockIndexOfWord(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfSlot_4FF560(void *self, int32_t x, int32_t y)
{
    const int32_t result = Tribe(self)->BlockIndexOfSlot(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockIndexOfValue_4FF5F0(void *self, int32_t x, int32_t y)
{
    const int32_t result = Tribe(self)->BlockIndexOfValue(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockRecordFlagIs4_4FF630(void *self, int32_t x, int32_t y)
{
    const int32_t result = Tribe(self)->BlockRecordFlagIs4(x, y) ? 1 : 0; /* the original sets all of eax */
    S4R_NO_TAIL_JUMP();
    return result;
}
int32_t CC_STDCALL S4R_CAIDarkTribe_BlockRecordFlagIs1Or2_4FF4D0(void *self, int32_t x, int32_t y)
{
    const int32_t result = Tribe(self)->BlockRecordFlagIs1Or2(x, y) ? 1 : 0; /* the original sets all of eax (mov 1 / xor) */
    S4R_NO_TAIL_JUMP();
    return result;
}
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordCount_501640(CAIDarkTribe::CellRecordVector *self) { return CAIDarkTribe::RecordCount(self); }
void CC_STDCALL S4R_CAIDarkTribe_RemoveKeyed_500640(void *self, uint32_t key) { Tribe(self)->RemoveKeyed(key); }
bool CC_STDCALL S4R_CAIDarkTribe_SetRecord_5001D0(void *self, int32_t index, const uint8_t *record) { return Tribe(self)->SetRecord(index, record); }
void CC_THISCALL S4R_CAIDarkTribe_AppendRecord_500180(void *self, const uint64_t *record) { Tribe(self)->AppendRecord(record); }
void CC_STDCALL S4R_CAIDarkTribe_RemoveRecord_500260(void *self, int32_t index) { Tribe(self)->RemoveRecord(index); }
void CC_STDCALL S4R_CAIDarkTribe_RemoveIndex_500360(void *self, int32_t index) { Tribe(self)->RemoveIndex(index); }
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfVectorValue_500560(void *self, uint32_t value) { return Tribe(self)->IndexOfVectorValue(value); }
/* 0x500EA0: the ecx is &cells (+0x2074), so the thunk maps it back to the owner before the member runs */
void CC_THISCALL S4R_CAIDarkTribe_EraseCell_500EA0(void *cellsVector, uint32_t index)
{
    Tribe(reinterpret_cast<uint8_t *>(cellsVector) - offsetof(game::ai::darktribe::CAIDarkTribe, cells))->EraseCell(index);
}

namespace game::ai::darktribe {

/* 0x5011E0 (stdcall, three stack arguments: the object (not read), x, y; ret 0xC; returns bool). BlockList::Collect (0x51C3E0)
   gives the blocks around (x, y) with radius 22. For each block the first object id is the word at 0x9A4698 + 20 * (by * 64 + bx)
   (zero: none), and the next id of an object is its nextId (+0x1E). The object's packed position at +0x4C (low word x, high word y,
   both signed in the high word) gives the distance from (x, y): when dx and dy have different signs it is |dx| + |dy|, else the
   larger of |dx| and |dy|. A distance of 22 or less returns false; no such object gives true. */
bool CAIDarkTribe::NoObjectNear(int32_t x, int32_t y)
{
    game::map::BlockList list;
    list.Collect(x, y, 22);
    const int32_t count = static_cast<int32_t>(list.count);
    for (int32_t k = 0; k < count; ++k) {
        const int32_t sector = list.cells[k].y * 64 + list.cells[k].x;
        uint32_t id = game::map::CellObjectRecord::At(static_cast<uint32_t>(sector)).firstObjectId;
        while (id != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
            const uint32_t packed = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point4C);
            const int32_t dx = static_cast<int32_t>(packed & 0xFFFFu) - x;
            const int32_t dy = (static_cast<int32_t>(packed) >> 16) - y;
            const int32_t ax = dx < 0 ? -dx : dx;
            const int32_t ay = dy < 0 ? -dy : dy;
            const int32_t dist = ((dx ^ dy) < 0) ? ax + ay : (ax < ay ? ay : ax);
            if (dist <= 22)
                return false;
            id = obj->nextId;
        }
    }
    return true;
}

/* 0x4FF6E0 (stdcall, the object; ret 4): the object's start, run by Construct once Current() is set. Steps, as the listing does them:
   1. BaseReset (0x4FF920). 2. The player's first building: FirstObject(player, 0x32), else (player, 0x33); it must exist and be a
   building (kind 8), else the start ends here with no flag. 3. VisitCell for every cell of the area, packed (y << 16) + x, rows
   then columns, with the width and height read again on each step. 4. The building's position word is kept in sourcePos, its
   block position in `position` (BlockPositionOfWord) and its cell (CellOfPoint4C) in homeCell. 5. The record of the position's cell
   word gets flag 2 (VisitSetRecord; a cell word of -1 or an index past the records does nothing, as SetRecord does). 6. The chain
   of the player's buildings of kind 0x31 (FirstObject(player, 0x31), then the next id at +0x2A): each building's block position gets
   its record flag 2, and the cell one row below gets flag 4. The start ends by setting fewListEntries (+0x24) to 1. The original
   builds the record of 0x5001D0 in a 16-bit stack slot whose upper bits are padding; SetRecord copies only 6 bytes, so the port
   builds the same 6 bytes. A building that is missing in step 6 would be read at address 0x18 by the original (a crash): the
   port ends the chain there. */
void CAIDarkTribe::Start()
{
    BaseReset();
    const int playerKey = static_cast<int>(*reinterpret_cast<const uint32_t *>(&player));

    int32_t firstId = game::buildings::CBuildingLists::Instance().FirstObject(playerKey, 0x32);
    if (firstId == 0)
        firstId = game::buildings::CBuildingLists::Instance().FirstObject(playerKey, 0x33);
    game::simulation::ObjectBase *building = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(firstId)];
    if (building == nullptr || building->kind != game::simulation::ObjectKind::Building)
        return;

    for (int32_t y = 0; y < height; ++y)
        for (int32_t x = 0; x < width; ++x)
            VisitCell((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));

    const uint32_t raw = RawOfPosition(building->pos);
    sourcePos = raw;
    position = game::map::MapPosition(static_cast<int>(BlockPositionOfWord(raw)));
    homeCell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(building)->CellOfPoint4C());

    const int32_t index = CellWordMinus1(position);
    if (index >= 0 && index < static_cast<int32_t>(records.Size()))
        VisitSetRecord(index, static_cast<uint32_t>(records.first[index]), 2);

    int32_t id = game::buildings::CBuildingLists::Instance().FirstObject(playerKey, 0x31);
    if (id == 0) {
        fewListEntries = 1;
        return;
    }
    do {
        game::simulation::ObjectBase *cur = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(id)];
        if (cur == nullptr || cur->kind != game::simulation::ObjectKind::Building)
            break;
        const uint32_t home = BlockPositionOfWord(RawOfPosition(cur->pos));
        const int32_t own = CellWordMinus1(game::map::MapPosition(static_cast<int>(home)));
        if (own >= 0 && own < static_cast<int32_t>(records.Size()))
            VisitSetRecord(own, static_cast<uint32_t>(records.first[own]), 2);
        const int32_t below = CellWordMinus1(game::map::MapPosition(static_cast<int>(home + 0x10000u)));
        if (below >= 0 && below < static_cast<int32_t>(records.Size()))
            VisitSetRecord(below, static_cast<uint32_t>(records.first[below]), 4);
        id = static_cast<game::simulation::CBuilding *>(cur)->nextInList;
    } while (id != 0);
    fewListEntries = 1;
}

/* 0x4FE9A0 (thiscall, one stack argument: the player, read as a dword; ret 4; returns this): the constructor. The vptr 0x5F57B0
   first; records, blocks and block counts get the player's byte as their allocator byte and no storage; the search vector
   (0x5015F0) and the node list (0x501660, which makes its sentinel) are built by their constructors, which take the allocator byte
   by pointer (the search one gets the low byte of the cell words' address, the list one a zero: the allocator bytes are not read).
   The cell vector (0x4FEAD0, still original) takes no argument: it reads an uninitialised stack byte as its allocator and also
   zeroes cellSlots after the vector. Then the fields from +4 to the cell words are zeroed, the vptr 0x5F5790 is set,
   the width and height are the map width >> 4, the threshold is 1, the player dword is stored (the
   object's player byte and the three after it), the object becomes the current one (0x7D2814) and its start (0x4FF6E0, stdcall, the
   object) runs. The original's exception frame (it destroys the members built so far when a later constructor throws) is not
   kept. */
CAIDarkTribe *CAIDarkTribe::Construct(uint32_t playerArg)
{
    const uint8_t playerByte = static_cast<uint8_t>(playerArg);
    vptr = EXE_ADDRESS(0x005F57B0u);
    records.alloc = playerByte;
    records.first = nullptr;
    records.last = nullptr;
    records.end = nullptr;
    blocks.alloc = playerByte;
    blocks.first = nullptr;
    blocks.last = nullptr;
    blocks.end = nullptr;
    blockCounts.alloc = playerByte;
    blockCounts.first = nullptr;
    blockCounts.last = nullptr;
    blockCounts.end = nullptr;

    uint8_t searchAlloc = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&cellWords[0]));
    search.Construct(&searchAlloc);
    uint8_t listAlloc = 0;
    list.Construct(&listAlloc);
    S4R_CAIDarkTribe_CellsConstruct_4FEAD0(&cells);

    for (size_t i = offsetof(CAIDarkTribe, player); i < offsetof(CAIDarkTribe, cellWords); ++i)
        reinterpret_cast<uint8_t *>(this)[i] = 0;

    vptr = EXE_ADDRESS(0x005F5790u);
    width = game::map::Landscape::Get().Size() >> 4;
    height = game::map::Landscape::Get().Size() >> 4;
    threshold = 1;
    *reinterpret_cast<uint32_t *>(&player) = playerArg;   /* the whole dword: FindBuildCell reads it as one */
    Current() = this;
    Start();
    return this;
}

/* 0x501460 (stdcall, one stack argument: the pointer to {player, id}; ret 4; returns the object): the factory. The block of 0x4084
   bytes (operator new, 0x5B0242, cdecl) gets the constructor (Construct, 0x4FE9A0). The constructor returns the block (eax = this),
   which is the result; a null block gives null. */
CAIDarkTribe *CAIDarkTribe::Create(const uint32_t *key)
{
    void *block = msvc6::OperatorNew(0x4084u);
    if (block == nullptr)
        return nullptr;
    return static_cast<CAIDarkTribe *>(block)->Construct(key[0]);
}

} /* namespace game::ai::darktribe */

/* 0x501460: thunk to CAIDarkTribe::Create (stdcall, one stack argument, ret 4; returns the object) */
game::ai::darktribe::CAIDarkTribe *CC_STDCALL S4R_CAIDarkTribe_Create_501460(const uint32_t *key)
{
    game::ai::darktribe::CAIDarkTribe *const result = game::ai::darktribe::CAIDarkTribe::Create(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4FE9A0: thunk to CAIDarkTribe::Construct (thiscall, one stack argument: the player; ret 4; returns this) */
CAIDarkTribe *CC_THISCALL S4R_CAIDarkTribe_Construct_4FE9A0(CAIDarkTribe *self, uint32_t player)
{
    CAIDarkTribe *const result = self->Construct(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5011E0: thunk to CAIDarkTribe::NoObjectNear (stdcall: the object (not read), x, y; ret 0xC; returns bool) */
bool CC_STDCALL S4R_CAIDarkTribe_NoObjectNear_5011E0(void *self, int32_t x, int32_t y)
{
    const bool result = Tribe(self)->NoObjectNear(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x500C20: thunk to CAIDarkTribe::FindBuildCell (stdcall with the object, ret 4) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_FindBuildCell(void *self)
{
    const uint32_t result = static_cast<CAIDarkTribe *>(self)->FindBuildCell();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4FF6E0: thunk to CAIDarkTribe::Start (stdcall with the object, ret 4) */
void CC_STDCALL S4R_CAIDarkTribe_Start_4FF6E0(void *self)
{
    Tribe(self)->Start();
    S4R_NO_TAIL_JUMP();
}
