/**
 * @file CAIDarkTribe.cpp
 * @brief CAIDarkTribe (namespace game::ai, vtable 0x5F5790): the stand-alone checks of the owner object.
 * @details
 *   Slot 4 (0x4FF3B0, stdcall with the object and a kind; ret 8): for kind 0x31 the object's two dwords at +0x2078 (start)
 *   and +0x207C (end) give a difference; the result is true when that difference, with its two low bits cleared, is above 0.
 *   For any other kind, or when the start is 0, the result is false.
 *   Slot 3 (0x4FF320, stdcall with the object; ret 4): the first id of the object's list (0x5005D0 with index 0) is taken; when
 *   the count at +0x2070 is not 0, every list node with that id is unlinked and deleted (the count goes down by one for each),
 *   and the flag byte +0x24 is set when the count is below 10. The result is the first id (0 when the list is empty).
 *   0x5005D0 (stdcall, object and index; ret 8): the id of the node at the index (the head's next, then the next pointer for each
 *   step); 0 when the index is negative or not below the count.
 */

/* game/ai/CAIDarkTribe.cpp - CAIDarkTribe: slot 4 */
#include "s4.h"
#include "game/ai/CAIDarkTribe.hpp"
#include "util/DwordVector.hpp"
#include "util/HexDistance.hpp"

/* the 32-bit field at an offset of the CAIDarkTribe object */
static inline uint32_t &CAIDarkTribeField32(void *self, int offset)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + offset);
}

/* 0x4FF3B0 */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind)
{
    if (kind != 0x31)
        return false;
    int32_t start = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x2078);
    if (start == 0)
        return false;
    int32_t diff = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x207C) - start;
    return (diff & ~3) > 0;
}

namespace {

/* the list of the object: the head pointer at +0x206C (the sentinel; a node's next at +0, prev at +4, id at +8) */
uint8_t *DarkTribeListHead(void *self)
{
    return *reinterpret_cast<uint8_t **>(static_cast<uint8_t *>(self) + 0x206C);
}

} /* namespace */

/* 0x5005D0 */
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index)
{
    int32_t count = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x2070);
    if (index < 0 || index >= count)
        return 0;
    uint8_t *node = *reinterpret_cast<uint8_t **>(DarkTribeListHead(self));
    for (int32_t i = 0; i < index; ++i)
        node = *reinterpret_cast<uint8_t **>(node);
    return *reinterpret_cast<uint32_t *>(node + 8);
}

/* 0x4FF320 */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    uint32_t first = 0;
    if (*reinterpret_cast<int32_t *>(o + 0x2070) == 0)
        return first;

    first = S4R_CAIDarkTribe_ListIdAt(self, 0);
    uint8_t *head = DarkTribeListHead(self);
    uint8_t *node = *reinterpret_cast<uint8_t **>(head);
    while (node != head) {
        uint8_t *next = *reinterpret_cast<uint8_t **>(node);
        if (*reinterpret_cast<uint32_t *>(node + 8) == first) {
            uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
            *reinterpret_cast<uint8_t **>(prev) = next;        /* prev->next = next */
            *reinterpret_cast<uint8_t **>(next + 4) = prev;    /* next->prev = prev */
            game_delete(node);
            *reinterpret_cast<int32_t *>(o + 0x2070) -= 1;
        }
        node = next;
    }

    if (*reinterpret_cast<int32_t *>(o + 0x2070) < 10)
        o[0x24] = 1;
    return first;
}

/* 0x500460 */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfValue(void *self, uint32_t value)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    uint32_t *begin = *reinterpret_cast<uint32_t **>(o + 0x203C);
    uint32_t *end = *reinterpret_cast<uint32_t **>(o + 0x2040);
    int32_t count = begin ? static_cast<int32_t>(end - begin) : 0;
    for (int32_t i = 0; i < count; ++i) {
        if (begin[i] == value)
            return i;
    }
    return -1;
}

/* 0x501350: the entry (its second argument) is flagged when bit 0 of byte +0x27 is set and one of bytes +0x21 to +0x23 is set */
bool CC_STDCALL S4R_CAIDarkTribe_EntryFlagged(void *self, const void *entry)
{
    (void)self;
    const uint8_t *e = static_cast<const uint8_t *>(entry);
    if ((e[0x27] & 1) == 0)
        return false;
    return e[0x21] != 0 || e[0x22] != 0 || e[0x23] != 0;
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

/*
 * 0x5012D0 (stdcall with three arguments, ret 0xC): the area is read for its bounds, the maximum x at +8 and the maximum y at
 * +0xC (signed). For each of the six hex neighbours (x + dx, y + dy), in the order of the offset pairs at 0x5F7F68, the cell is
 * taken when it lies inside the area (0 to the maximum on both axes). Its 42-byte cell record (table at 0x7DB3A8, index
 * (y << 6) + x) is checked with EntryFlagged (given the area as its first argument, as the original does): when the entry is not
 * flagged and its byte +0x20 is set, the result is true. Otherwise the search goes on; false when none qualifies.
 */
bool CC_STDCALL S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(void *area, int32_t x, int32_t y)
{
    const uint8_t *bounds = static_cast<const uint8_t *>(area);
    const int32_t maxX = *reinterpret_cast<const int32_t *>(bounds + 8);
    const int32_t maxY = *reinterpret_cast<const int32_t *>(bounds + 0xC);
    for (int i = 0; i < 6; ++i) {
        const int32_t cx = x + *reinterpret_cast<const int32_t *>(0x005F7F68 + 8 * i);
        const int32_t cy = y + *reinterpret_cast<const int32_t *>(0x005F7F6C + 8 * i);
        if (cy < 0 || cy > maxY || cx < 0 || cx > maxX)
            continue;
        const uint8_t *entry = reinterpret_cast<const uint8_t *>(0x007DB3A8) + 42 * ((cy << 6) + cx);
        if (!S4R_CAIDarkTribe_EntryFlagged(area, entry) && entry[0x20] != 0)
            return true;
    }
    return false;
}

/*
 * 0x5013A0 (stdcall with three arguments, ret 0xC; the first argument is not read): counts the six hex neighbours of
 * (x, y) whose cell is on the map (both coordinates below the width at 0x6829A8, unsigned) and has bit 4 set in its cell
 * flag byte (the flag table at 0x681CF0, index = y * width + x). The offsets are the pairs at 0x5F7F68 (x, y), 8 bytes each.
 */
uint32_t CC_STDCALL S4R_CAIDarkTribe_NeighbourFlagCount(uint32_t unused, int32_t x, int32_t y)
{
    (void)unused;
    const uint32_t width = static_cast<uint32_t>(*reinterpret_cast<const int32_t *>(0x006829A8));
    const uint8_t *flags = *reinterpret_cast<uint8_t *const *>(0x00681CF0);
    uint32_t count = 0;
    for (int i = 0; i < 6; ++i) {
        int32_t dx = *reinterpret_cast<const int32_t *>(0x005F7F68 + 8 * i);
        int32_t dy = *reinterpret_cast<const int32_t *>(0x005F7F6C + 8 * i);
        uint32_t cx = static_cast<uint32_t>(x + dx);
        uint32_t cy = static_cast<uint32_t>(y + dy);
        if (cx < width && cy < width && (flags[cy * width + cx] & 4) != 0)
            ++count;
    }
    return count;
}

/*
 * 0x500AA0 (stdcall with five stack arguments: a1, the block x (blockX), the block y (blockY), an unused fourth argument and
 * the vector; ret 0x14). The 16 x 16 cells of the block at (blockX * 16, blockY * 16) are scanned twice, in the order of the
 * original (rows y, columns x). A cell is only taken when it is not flagged (flags & 5 == 0). The cell is packed as
 * (y << 16) | x and appended with InsertN when the number of flagged neighbours is more than 4 (first pass) or at least 1
 * (second pass). The vector is emptied first (the copy over an empty range, then last = first). Returns true when the vector
 * is not empty.
 */
bool CC_STDCALL S4R_CAIDarkTribe_ScanBlockCells_500AA0(uint32_t a1, uint32_t blockX, uint32_t blockY, uint32_t unusedArg4, util::DwordVector *vec)
{
    (void)unusedArg4;
    vec->last = vec->first;

    const uint32_t x0 = blockX * 16;
    const uint32_t y0 = blockY * 16;
    const uint32_t width = static_cast<uint32_t>(*reinterpret_cast<const int32_t *>(0x006829A8));
    const uint8_t *flags = *reinterpret_cast<const uint8_t *const *>(0x00681CF0);

    for (int pass = 0; pass < 2; ++pass) {
        for (uint32_t j = 0; j < 16; ++j) {
            uint32_t y = y0 + j;
            for (uint32_t i = 0; i < 16; ++i) {
                uint32_t x = x0 + i;
                if ((flags[y * width + x] & 5) != 0)
                    continue;
                uint32_t flagged = S4R_CAIDarkTribe_NeighbourFlagCount(a1, x, y);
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

/* 0x501380 (stdcall, ret 8; the first argument is not read): the sum of the bytes at +0x21, +0x22 and +0x23 of the entry */
uint32_t CC_STDCALL S4R_CAIDarkTribe_EntryByteSum(void *unused, const uint8_t *entry)
{
    (void)unused;
    return entry[0x23] + entry[0x22] + entry[0x21];
}

/* 0x500600 (stdcall, ret 8): the index of value among the list ids (0x5005D0), in order; -1 when it is not there */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfId(void *self, uint32_t value)
{
    int32_t count = static_cast<int32_t>(CAIDarkTribeField32(self, 0x2070));
    for (int32_t i = 0; i < count; ++i) {
        if (S4R_CAIDarkTribe_ListIdAt(self, i) == value)
            return i;
    }
    return -1;
}

/*
 * 0x500910 (stdcall, ret 4): the nearest search over the vector at +0x2058 (begin +0x205C, last +0x2060) from the packed
 * position at +0x10 ((y << 16) | x, both signed in the high and low word) and the cursor at +0x1C.
 * Round: the cursor steps forward (wrapping to 0 at the size); the element there is measured with HexDistance; the first
 * element within the threshold at +0x20 is returned with its index. When a round passes the start again, the threshold
 * counter at +0x20 goes up by one; after 100 rounds the nearest element of the whole vector is returned (its index, or
 * -1 for an empty vector). An empty vector (or one below four bytes) returns -1.
 */
int32_t CC_STDCALL S4R_CAIDarkTribe_NearestEntry(void *self)
{
    util::DwordVector &vec = *reinterpret_cast<util::DwordVector *>(static_cast<uint8_t *>(self) + 0x2058);
    if (vec.first == nullptr || ((reinterpret_cast<uintptr_t>(vec.last) - reinterpret_cast<uintptr_t>(vec.first)) & ~static_cast<uintptr_t>(3)) == 0)
        return -1;

    const uint32_t packed = CAIDarkTribeField32(self, 0x10);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFF);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t start = static_cast<int32_t>(CAIDarkTribeField32(self, 0x1C));
    CAIDarkTribeField32(self, 0x1C) = static_cast<uint32_t>(start + 1);
    int32_t count = static_cast<int32_t>(vec.Size());
    if (static_cast<int32_t>(CAIDarkTribeField32(self, 0x1C)) >= count)
        CAIDarkTribeField32(self, 0x1C) = 0;

    /* the element at index i (0 outside the vector), measured from (x, y) */
    auto distanceAt = [&](int32_t i) -> int32_t {
        uint32_t elem = (i >= 0 && i < count) ? vec.first[i] : 0;
        int32_t ex = static_cast<int32_t>(elem & 0xFFFF);
        int32_t ey = static_cast<int32_t>(elem) >> 16;
        return S4R_HexDistance(x - ex, y - ey);
    };

    for (;;) {
        /* one round: from the cursor, until the cursor is back at its start */
        for (;;) {
            int32_t cur = static_cast<int32_t>(CAIDarkTribeField32(self, 0x1C));
            if (distanceAt(cur) <= static_cast<int32_t>(CAIDarkTribeField32(self, 0x20)))
                return cur;
            cur = static_cast<int32_t>(CAIDarkTribeField32(self, 0x1C)) + 1;
            CAIDarkTribeField32(self, 0x1C) = static_cast<uint32_t>(cur);
            count = static_cast<int32_t>(vec.Size());
            if (cur >= count)
                CAIDarkTribeField32(self, 0x1C) = 0;
            if (static_cast<int32_t>(CAIDarkTribeField32(self, 0x1C)) == start)
                break;
        }
        uint32_t rounds = CAIDarkTribeField32(self, 0x20) + 1;
        CAIDarkTribeField32(self, 0x20) = rounds;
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

/* 0x501A00 (cdecl): if dst is not null, *dst = *src */
void CC_CDECL S4R_CopyDwordIfSet_501A00(uint32_t *dst, const uint32_t *src)
{
    if (dst != nullptr)
        *dst = *src;
}

/*
 * 0x5004D0 (stdcall, ret 8): removes the entry at index from the vector at +0x2058 by moving the last entry into its place
 * and shrinking last by one. A negative index or one not below the size does nothing. (The original also runs a move loop
 * over an empty range; it is left out.)
 */
void CC_STDCALL S4R_CAIDarkTribe_VectorRemoveAt_5004D0(void *self, int32_t index)
{
    util::DwordVector &vec = *reinterpret_cast<util::DwordVector *>(static_cast<uint8_t *>(self) + 0x2058);
    if (index < 0)
        return;
    int32_t size = static_cast<int32_t>(vec.Size());
    if (index >= size)
        return;
    vec.first[index] = vec.first[size - 1];
    vec.last -= 1;
}

/* 0x501720 (stdcall-style, ret 8): empty stub; the teardown calls it and it does nothing */
void CC_THISCALL S4R_CAIDarkTribe_ListStub_501720(void *self, uint32_t unusedA, uint32_t unusedB)
{
    (void)self;
    (void)unusedA;
    (void)unusedB;
}

/* 0x501730 (ret 8): unlinks node from a list object (next at +0, prev at +4, count at +8 of self), frees the node and
 * stores the old next in *outNext. Argument order as the caller pushes it: outNext first, then node. */
void CC_THISCALL S4R_CAIDarkTribe_ListErase_501730(void *self, uint32_t *outNext, uint32_t *node)
{
    uint32_t next = node[0];
    uint32_t prev = node[1];
    *reinterpret_cast<uint32_t *>(prev) = next;
    *reinterpret_cast<uint32_t *>(next + 4) = prev;
    game_delete(node);
    uint32_t *count = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(self) + 8);
    *count -= 1;
    *outNext = next;
}

/* 0x501770 (ret 8): pops the front of the list whose head slot is self; the popped node goes to *outNode. The second
 * stack argument is not read. */
void CC_THISCALL S4R_CAIDarkTribe_ListPopFront_501770(uint32_t *headSlot, uint32_t *outNode, uint32_t unused)
{
    (void)unused;
    uint32_t node = *headSlot;
    *headSlot = *reinterpret_cast<uint32_t *>(node);
    *outNode = node;
}

/* 0x4FF920 (stdcall, ret 4): the base-class reset used by the teardown 0x4FECF0. Zeroes 0x800 dwords at +0x28 and again at
 * +0x2084, and clears four vectors by setting last = first (the copy loops in the binary start at their own end pointer,
 * so they never run; the port keeps only the stores that happen). Vectors: first/last at +0x202C/+0x2030, +0x204C/+0x2050,
 * +0x203C/+0x2040 and +0x2078/+0x207C. */
static void CAIDarkTribeClearVectorKeepStorage(uint8_t *o, uint32_t firstOff, uint32_t lastOff)
{
    *reinterpret_cast<uint32_t *>(o + lastOff) = *reinterpret_cast<uint32_t *>(o + firstOff);
}

void CC_STDCALL S4R_CAIDarkTribe_BaseReset_4FF920(void *self)
{
    uint8_t *o = reinterpret_cast<uint8_t *>(self);
    for (uint32_t i = 0; i < 0x800; ++i)
        reinterpret_cast<uint32_t *>(o + 0x28)[i] = 0;
    CAIDarkTribeClearVectorKeepStorage(o, 0x202C, 0x2030);
    CAIDarkTribeClearVectorKeepStorage(o, 0x204C, 0x2050);
    CAIDarkTribeClearVectorKeepStorage(o, 0x203C, 0x2040);
    CAIDarkTribeClearVectorKeepStorage(o, 0x2078, 0x207C);
    for (uint32_t i = 0; i < 0x800; ++i)
        reinterpret_cast<uint32_t *>(o + 0x2084)[i] = 0;
}

/* 0x4FECF0 (thiscall, ret 0): CAIDarkTribe teardown. Sets the vtable, runs the base reset, then frees each owned block
 * and clears its slot. The original installs an SEH frame (fs:[0]) around this body and restores it at the end; that frame
 * is not modelled here (nothing in this path throws), so the port has no exception frame. */
void CC_THISCALL S4R_CAIDarkTribe_Teardown_4FECF0(void *self)
{
    uint8_t *o = reinterpret_cast<uint8_t *>(self);
    auto u32 = [](uint8_t *p, uint32_t off) -> uint32_t & { return *reinterpret_cast<uint32_t *>(p + off); };

    u32(o, 0) = 0x005F5790;
    S4R_CAIDarkTribe_BaseReset_4FF920(o);
    *reinterpret_cast<uint32_t *>(0x007D2814) = 0;

    game_delete(reinterpret_cast<void *>(u32(o, 0x2078)));
    u32(o, 0x2078) = 0;
    u32(o, 0x207C) = 0;
    u32(o, 0x2080) = 0;

    /* list at +0x2068: sentinel at +0x206C, count at +0x2070; free every node, then the sentinel */
    uint8_t *list = o + 0x2068;
    uint32_t sentinel = u32(o, 0x206C);
    uint32_t head = *reinterpret_cast<uint32_t *>(sentinel);
    while (head != sentinel) {
        uint32_t node = 0;
        uint32_t nextScratch = 0;
        S4R_CAIDarkTribe_ListPopFront_501770(&head, &node, 0);
        S4R_CAIDarkTribe_ListErase_501730(list, &nextScratch, reinterpret_cast<uint32_t *>(node));
    }
    game_delete(reinterpret_cast<void *>(sentinel));
    u32(o, 0x206C) = 0;
    u32(o, 0x2070) = 0;

    game_delete(reinterpret_cast<void *>(u32(o, 0x205C)));
    u32(o, 0x205C) = 0;
    u32(o, 0x2060) = 0;
    u32(o, 0x2064) = 0;

    game_delete(reinterpret_cast<void *>(u32(o, 0x204C)));
    u32(o, 0x204C) = 0;
    u32(o, 0x2050) = 0;
    u32(o, 0x2054) = 0;

    game_delete(reinterpret_cast<void *>(u32(o, 0x203C)));
    u32(o, 0x203C) = 0;
    u32(o, 0x2040) = 0;
    u32(o, 0x2044) = 0;

    S4R_CAIDarkTribe_ListStub_501720(o + 0x2028, u32(o, 0x2004), u32(o, 0x2008));

    game_delete(reinterpret_cast<void *>(u32(o, 0x202C)));
    u32(o, 0x202C) = 0;
    u32(o, 0x2030) = 0;
    u32(o, 0x2034) = 0;
}

/* 0x4FEED0 (slot 0, stdcall, ret 4): deleting destructor. Runs the teardown, then frees the object (unconditionally, as the
 * binary does; the flag argument is not read). */
void CC_STDCALL S4R_CAIDarkTribe_Slot0_4FEED0(void *self)
{
    if (self == nullptr)
        return;
    S4R_CAIDarkTribe_Teardown_4FECF0(self);
    game_delete(self);
}

/* 0x5016E0 (thiscall, ret 8): copies the dwords from begin up to the end pointer (+8 of self) into dest, then sets the
 * end pointer to the end of the copy. The binary also writes the old end into its second stack argument, which the
 * caller never reads after the return, so the port omits that store. */
void CC_THISCALL S4R_CAIDarkTribe_CopyTail_5016E0(void *self, uint32_t *dest, uint32_t *begin)
{
    uint32_t **endSlot = reinterpret_cast<uint32_t **>(reinterpret_cast<uint8_t *>(self) + 8);
    uint32_t *end = *endSlot;
    uint32_t *d = dest;
    for (uint32_t *p = begin; p != end; ++p)
        *d++ = *p;
    *endSlot = d;
}

/* 0x501410 (stdcall, ret 0x14): true when (tx, ty) is one of the six neighbour offsets of (x, y). The offsets are the
 * pairs of dwords at 0x5F7F68 (the first argument is unused). */
bool CC_STDCALL S4R_CAIDarkTribe_IsNeighbourOffset_501410(uint32_t unusedA, int32_t x, int32_t y, int32_t tx, int32_t ty)
{
    (void)unusedA;
    for (uint32_t *pair = reinterpret_cast<uint32_t *>(0x005F7F68); pair != reinterpret_cast<uint32_t *>(0x005F7F98); pair += 2) {
        if (x + static_cast<int32_t>(pair[0]) == tx && y + static_cast<int32_t>(pair[1]) == ty)
            return true;
    }
    return false;
}

/* 0x500330 (stdcall, ret 8): the cell word at pos minus 1. pos packs x in its low word and y in its high word, the cell is
 * (y << 6) + x, and the word is read from the table at self+0x28 (a stored 0 gives -1). */
int32_t CC_STDCALL S4R_CAIDarkTribe_CellWordMinus1_500330(void *self, uint32_t pos)
{
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const uint32_t cell = (static_cast<uint32_t>(y) << 6) + x;
    const uint16_t *table = reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(self) + 0x28);
    return static_cast<int32_t>(static_cast<uint32_t>(table[cell]) - 1u);
}

/* 0x500310 (stdcall, ret 8): true when the cell word at pos (0x500330) is not -1, i.e. the cell has a stored value */
bool CC_STDCALL S4R_CAIDarkTribe_CellHasWord_500310(void *self, uint32_t pos)
{
    return S4R_CAIDarkTribe_CellWordMinus1_500330(self, pos) != -1;
}

/* 0x501640 (thiscall, no arguments, plain ret): the element count of the 8-byte record vector at +0x2028 (0 when its first is null) */
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordCount_501640(CellRecordVector *self)
{
    return static_cast<uint32_t>(self->Size());
}

/* 0x500640 (stdcall, ret 8): walks the entries by index (0x5005D0 gives the id). An entry whose key ((id >> 4) & 0xFFFF0000
 * plus (id >> 4) & 0xFFF) equals key has its list nodes removed (and freed with game_delete) and the count is decreased for
 * each; the index then stays, since the next id moves into it. The flag at +0x24 is set when fewer than 10 are left. */
void CC_STDCALL S4R_CAIDarkTribe_RemoveKeyed_500640(void *self, uint32_t key)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    int32_t bound = *reinterpret_cast<int32_t *>(o + 0x2070);
    if (bound <= 0)
        return;
    int32_t index = 0;
    do {
        const uint32_t id = S4R_CAIDarkTribe_ListIdAt(self, index);
        const int32_t shifted = static_cast<int32_t>(id) >> 4;
        const uint32_t entryKey = (static_cast<uint32_t>(shifted) & 0xFFFF0000u) + (static_cast<uint32_t>(shifted) & 0xFFFu);
        if (entryKey == key) {
            if (*reinterpret_cast<int32_t *>(o + 0x2070) != 0) {
                uint8_t *head = DarkTribeListHead(self);
                uint8_t *node = *reinterpret_cast<uint8_t **>(head);
                while (node != head) {
                    uint8_t *next = *reinterpret_cast<uint8_t **>(node);
                    if (*reinterpret_cast<uint32_t *>(node + 8) == id) {
                        uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
                        *reinterpret_cast<uint8_t **>(prev) = next;      /* prev->next = next */
                        *reinterpret_cast<uint8_t **>(next + 4) = prev;  /* next->prev = prev */
                        game_delete(node);
                        *reinterpret_cast<int32_t *>(o + 0x2070) -= 1;
                    }
                    node = next;
                }
            }
            bound = *reinterpret_cast<int32_t *>(o + 0x2070);
            if (bound < 10)
                o[0x24] = 1;
        } else {
            ++index;
        }
    } while (index < bound);
}

/* 0x5001D0 (stdcall, ret 0xC): the 8-byte record at index of the record vector at +0x2028 (first +0x202C) is replaced by the
 * 6 bytes at record (a dword key, then a word). The cell word of the old key (table at +0x28, cell (y << 6) + x, the key being
 * (y << 16) + x) is cleared; the cell word of the new key is set to index + 1 (its low 16 bits). Returns false when index is
 * negative or past the end (nothing changes). */
bool CC_STDCALL S4R_CAIDarkTribe_SetRecord_5001D0(void *self, int32_t index, const uint8_t *record)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    if (index < 0)
        return false;
    CellRecordVector *records = reinterpret_cast<CellRecordVector *>(o + 0x2028);
    if (index >= static_cast<int32_t>(records->Size()))
        return false;
    uint8_t *rec = reinterpret_cast<uint8_t *>(records->first + index);
    const uint32_t oldKey = *reinterpret_cast<uint32_t *>(rec);
    const uint32_t oldCell = (static_cast<uint32_t>(static_cast<int32_t>(oldKey) >> 16) << 6) + (oldKey & 0xFFFFu);
    *reinterpret_cast<uint16_t *>(o + 0x28 + oldCell * 2) = 0;
    *reinterpret_cast<uint32_t *>(rec) = *reinterpret_cast<const uint32_t *>(record);
    *reinterpret_cast<uint16_t *>(rec + 4) = *reinterpret_cast<const uint16_t *>(record + 4);
    const uint32_t newKey = *reinterpret_cast<const uint32_t *>(record);
    const uint32_t newCell = (static_cast<uint32_t>(static_cast<int32_t>(newKey) >> 16) << 6) + (newKey & 0xFFFFu);
    *reinterpret_cast<uint16_t *>(o + 0x28 + newCell * 2) = static_cast<uint16_t>(index + 1);
    return true;
}

/* 0x500180 (thiscall, one stack argument, ret 4): appends the 8-byte record at the pointer to the record vector at +0x2028 (the
 * generic InsertN at its end, the instance 0x501780), then sets the cell word of its key (table at +0x28, cell (y << 6) + x) to the
 * new count, which is the new index + 1. */
void CC_THISCALL S4R_CAIDarkTribe_AppendRecord_500180(void *self, const uint64_t *record)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    CellRecordVector *records = reinterpret_cast<CellRecordVector *>(o + 0x2028);
    const uint32_t oldCount = records->Size();
    records->InsertN(records->last, 1, record);
    const uint32_t key = static_cast<uint32_t>(*record);
    const uint32_t cell = (static_cast<uint32_t>(static_cast<int32_t>(key) >> 16) << 6) + (key & 0xFFFFu);
    *reinterpret_cast<uint16_t *>(o + 0x28 + cell * 2) = static_cast<uint16_t>(oldCount + 1);
}

/* 0x500260 (stdcall, ret 8): removes the record at index of the record vector at +0x2028 (first at +0x202C, last at +0x2030).
 * The cell word of the last record's key (table at +0x28, cell (y << 6) + x) is cleared and the last record is dropped; when index
 * is not the last one, the record at index is replaced by it through 0x5001D0. Negative or past-the-end indices change nothing.
 * The original's copy loop before the drop starts at the end of the vector and never runs, so it is not ported. */
void CC_STDCALL S4R_CAIDarkTribe_RemoveRecord_500260(void *self, int32_t index)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    CellRecordVector *records = reinterpret_cast<CellRecordVector *>(o + 0x2028);
    const int32_t count = static_cast<int32_t>(records->Size());
    if (index < 0 || index >= count)
        return;
    const uint64_t last = records->first[count - 1];
    const uint32_t lastKey = static_cast<uint32_t>(last);
    const uint32_t lastCell = (static_cast<uint32_t>(static_cast<int32_t>(lastKey) >> 16) << 6) + (lastKey & 0xFFFFu);
    *reinterpret_cast<uint16_t *>(o + 0x28 + lastCell * 2) = 0;
    records->last -= 1;
    if (index < count - 1)
        S4R_CAIDarkTribe_SetRecord_5001D0(self, index, reinterpret_cast<const uint8_t *>(&last));
}

/* 0x500360 (stdcall, ret 8): the entry at index (the id vector at +0x2038, the second dword vector at +0x2048). Its key (the id
 * vector's element at index) removes the list nodes with 0x500640; then in each vector the element at index is replaced by
 * the last one and the vector shrinks by one (the original's copy loop runs over an empty range, so nothing else moves). An
 * index outside the id vector does nothing. */
void CC_STDCALL S4R_CAIDarkTribe_RemoveIndex_500360(void *self, int32_t index)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    if (index < 0)
        return;
    util::DwordVector *ids = reinterpret_cast<util::DwordVector *>(o + 0x2038);
    if (index >= static_cast<int32_t>(ids->Size()))
        return;
    S4R_CAIDarkTribe_RemoveKeyed_500640(self, ids->first[index]);
    /* the id vector, then the second vector: the last element takes the place of the removed one (the second vector is
     * assumed to be the same size, as the original assumes) */
    ids->first[index] = ids->first[ids->Size() - 1];
    ids->last -= 1;
    util::DwordVector *second = reinterpret_cast<util::DwordVector *>(o + 0x2048);
    second->first[index] = second->first[second->Size() - 1];
    second->last -= 1;
}

/* 0x500560 (stdcall, ret 8): the index of value in the dword vector at self+0x2058 (the vector's first is at +0x205C and its
 * last at +0x2060), -1 when absent or when the vector is empty. The search is the generic msvc6::Vector::IndexOf. */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfVectorValue_500560(void *self, uint32_t value)
{
    return reinterpret_cast<util::DwordVector *>(static_cast<uint8_t *>(self) + 0x2058)->IndexOf(value);
}


/* 0x4FFC90 helpers. A cell record is the 8-byte entry of the vector at +0x2028: its key in the low dword and its value in the
 * high dword (only the low word of the value is tested by the original). */
static void Visit_SetRecord(void *self, int32_t index, uint32_t key, uint16_t value)
{
    uint8_t rec[6];
    *reinterpret_cast<uint32_t *>(rec) = key;
    *reinterpret_cast<uint16_t *>(rec + 4) = value;
    S4R_CAIDarkTribe_SetRecord_5001D0(self, index, rec);
}

/* true when the record at the cell word of pos has value word 1 or 2 (0x4FFC90's neighbour probes; -1 and out of range give false) */
static bool Visit_NeighbourMarked(void *self, uint32_t pos)
{
    const int32_t index = S4R_CAIDarkTribe_CellWordMinus1_500330(self, pos);
    if (index < 0)
        return false;
    CellRecordVector *records = reinterpret_cast<CellRecordVector *>(static_cast<uint8_t *>(self) + 0x2028);
    if (static_cast<uint32_t>(index) >= S4R_CAIDarkTribe_RecordCount_501640(records))
        return false;
    const uint16_t value = static_cast<uint16_t>(records->first[index] >> 32);
    return value == 1 || value == 2;
}

/* the flagged branch of 0x4FFC90: the packed position joins the id vector (with a 0 in the second vector) when it is not an id
 * yet, and the search vector when it is not there */
static void Visit_FlaggedInsert(void *self, uint32_t packed)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    if (S4R_CAIDarkTribe_IndexOfValue(self, packed) == -1) {
        util::DwordVector *ids = reinterpret_cast<util::DwordVector *>(o + 0x2038);
        const uint32_t key = packed;
        S4R_DwordVector_InsertN_42F6E0(ids, ids->last, 1, &key);
        util::DwordVector *second = reinterpret_cast<util::DwordVector *>(o + 0x2048);
        const uint32_t zero = 0;
        S4R_DwordVector_InsertN_42F6E0(second, second->last, 1, &zero);
    }
    if (S4R_CAIDarkTribe_IndexOfVectorValue_500560(self, packed) == -1) {
        util::DwordVector *search = reinterpret_cast<util::DwordVector *>(o + 0x2058);
        const uint32_t value = packed;
        S4R_DwordVector_InsertN_42F6E0(search, search->last, 1, &value);
    }
}

/* the unflagged branch of 0x4FFC90 (after the flagged test failed): the record of the cell word is set to 4 when the cell above
 * is a marked record, nothing when the cell below is, and otherwise to 1; a new cell is then recorded in the vector at +0x2074
 * with its count plus one in the table at +0x2084 */
static void Visit_Neighbours(void *self, uint32_t packed, uint32_t x, int32_t y)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    const int32_t index = S4R_CAIDarkTribe_CellWordMinus1_500330(self, packed);
    if (index == -1)
        return;
    uint32_t key = 0;
    uint32_t value = 0;
    CellRecordVector *records = reinterpret_cast<CellRecordVector *>(o + 0x2028);
    if (index >= 0 && static_cast<uint32_t>(index) < S4R_CAIDarkTribe_RecordCount_501640(records)) {
        key = static_cast<uint32_t>(records->first[index]);
        value = static_cast<uint32_t>(records->first[index] >> 32);
    }
    if (static_cast<uint16_t>(value) != 0)
        return;
    const int32_t height = *reinterpret_cast<int32_t *>(o + 0xC);
    const bool upFlag = y > 0 && Visit_NeighbourMarked(self, (static_cast<uint32_t>(y - 1) << 16) + x);
    const bool downFlag = y < height && Visit_NeighbourMarked(self, (static_cast<uint32_t>(y + 1) << 16) + x);
    if (upFlag) {
        Visit_SetRecord(self, index, key, 4);
        return;
    }
    if (downFlag)
        return;
    Visit_SetRecord(self, index, key, 1);
    const int32_t keyY = static_cast<int32_t>(key) >> 16;
    const uint32_t keyX = key & 0xFFFFu;
    uint16_t *slot = reinterpret_cast<uint16_t *>(o + 0x2084) + ((static_cast<uint32_t>(keyY) << 6) + keyX);
    if (*slot != 0)
        return;
    util::DwordVector *cells = reinterpret_cast<util::DwordVector *>(o + 0x2074);
    const uint32_t oldSize = cells->Size();
    const uint32_t newKey = key;
    S4R_DwordVector_InsertN_42F6E0(cells, cells->last, 1, &newKey);
    *slot = static_cast<uint16_t>(oldSize + 1);
}

/* 0x4FFC90 (stdcall, ret 8): visits the cell at the packed position (x in the low word, y in the high word) inside the area
 * given by the bounds at +8 (width, exclusive) and +0xC (height, exclusive). An unflagged cell with a marked neighbour is
 * recorded (its record is appended when the cell has no word yet); a flagged one goes to the id and search vectors, and an
 * unflagged one to the neighbour branch above. The original's callers do not read a result. */
void CC_STDCALL S4R_CAIDarkTribe_Visit_4FFC90(void *self, uint32_t packed)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    if (static_cast<int32_t>(x) >= *reinterpret_cast<int32_t *>(o + 8) || y < 0 || y >= *reinterpret_cast<int32_t *>(o + 0xC))
        return;
    uint8_t *cell = reinterpret_cast<uint8_t *>(0x007DB3A8u) + 42u * ((static_cast<uint32_t>(y) << 6) + x);
    if (cell[0x20] != 0) {
        if (!S4R_CAIDarkTribe_CellHasWord_500310(self, packed)) {
            const uint64_t record = packed;
            S4R_CAIDarkTribe_AppendRecord_500180(self, &record);
        }
        if (!S4R_CAIDarkTribe_EntryFlagged(self, cell)) {
            Visit_Neighbours(self, packed, x, y);
            return;
        }
    } else {
        if (!S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(self, static_cast<int32_t>(x), y))
            return;
        if (!S4R_CAIDarkTribe_EntryFlagged(self, cell))
            return;
    }
    Visit_FlaggedInsert(self, packed);
}

/* 0x4FFA10 (stdcall, ret 0xC): the visit of one cell with a flag byte (the low byte of the third argument). The original's
 * branches, in order: the bounds (x below the width, y inside the height; x is the low word and never negative). Unflagged: a
 * cell with a word and a zero byte at +0x20 loses its record, index and vector entries, is visited again, and gets its flag
 * byte set; anything else returns. Flagged: a cell without a word is visited, the packed position goes to the search vector
 * (and, when absent from the id vector, to the id and second vectors with 0), and the cell's entry test 0x501350 ends the call
 * when it passes. Otherwise the flag byte is set and each of the six neighbours that lie inside (both bounds inclusive) and
 * that CTiling slot 8 accepts is visited. Last, the entries are removed from the search and id vectors, and the record of the
 * cell below (word minus 1 in the table) is returned.
 *
 * Result: the original returns that record in edx (first dword) and eax (second dword), and the port returns it as a 64-bit
 * value with the first dword in the high half. Every other exit leaves edx:eax undefined in the original, and the port
 * returns 0. The only caller, CAIDarkTribe slot 6 (0x4FEF10), passes edx:eax through, so only the success value is a contract.
 * Its return value is read only at that exit. The out-record writes of the original land in its own locals and are dead. */
typedef bool (CC_THISCALL *TilingNeighbourFn)(void *self, int32_t x, int32_t y, int32_t nx, int32_t ny);

uint64_t CC_STDCALL S4R_CAIDarkTribe_Visit_4FFA10(void *self, uint32_t packed, uint32_t flagArg)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t width = *reinterpret_cast<int32_t *>(o + 8);
    const int32_t height = *reinterpret_cast<int32_t *>(o + 0xC);
    if (x >= width || y < 0 || y >= height)
        return 0;
    uint8_t *cell = reinterpret_cast<uint8_t *>(0x007DB3A8u) + 42u * ((static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x));

    if (static_cast<uint8_t>(flagArg) == 0) {
        if (!S4R_CAIDarkTribe_CellHasWord_500310(self, packed) || cell[0x20] != 0)
            return 0;
        S4R_CAIDarkTribe_RemoveRecord_500260(self, S4R_CAIDarkTribe_CellWordMinus1_500330(self, packed));
        S4R_CAIDarkTribe_RemoveIndex_500360(self, S4R_CAIDarkTribe_IndexOfValue(self, packed));
        S4R_CAIDarkTribe_VectorRemoveAt_5004D0(self, S4R_CAIDarkTribe_IndexOfVectorValue_500560(self, packed));
        S4R_CAIDarkTribe_Visit_4FFC90(self, packed);
        o[0x25] = 1;
        return 0;
    }

    if (!S4R_CAIDarkTribe_CellHasWord_500310(self, packed))
        S4R_CAIDarkTribe_Visit_4FFC90(self, packed);
    if (S4R_CAIDarkTribe_IndexOfVectorValue_500560(self, packed) == -1) {
        util::DwordVector *search = reinterpret_cast<util::DwordVector *>(o + 0x2058);
        const uint32_t value = packed;
        S4R_DwordVector_InsertN_42F6E0(search, search->last, 1, &value);
    }
    if (S4R_CAIDarkTribe_IndexOfValue(self, packed) == -1) {
        util::DwordVector *ids = reinterpret_cast<util::DwordVector *>(o + 0x2038);
        const uint32_t key = packed;
        S4R_DwordVector_InsertN_42F6E0(ids, ids->last, 1, &key);
        util::DwordVector *second = reinterpret_cast<util::DwordVector *>(o + 0x2048);
        const uint32_t zero = 0;
        S4R_DwordVector_InsertN_42F6E0(second, second->last, 1, &zero);
    }
    if (S4R_CAIDarkTribe_EntryFlagged(self, cell))
        return 0;
    o[0x25] = 1;

    /* the six neighbours, in the table order of 0x5F7F68 (dx, dy pairs), both bounds inclusive */
    for (uint32_t k = 0; k < 6; ++k) {
        const int32_t nx = *reinterpret_cast<const int32_t *>(0x005F7F68 + 8 * k) + x;
        const int32_t ny = *reinterpret_cast<const int32_t *>(0x005F7F6C + 8 * k) + y;
        if (ny < 0 || ny > height || nx < 0 || nx > width)
            continue;
        void *tiling = *reinterpret_cast<void *const *>(0x005F916Cu);
        void *const *vtbl = *reinterpret_cast<void *const *const *>(tiling);
        if (reinterpret_cast<TilingNeighbourFn>(vtbl[8])(tiling, x, y, nx, ny))
            S4R_CAIDarkTribe_Visit_4FFC90(self, (static_cast<uint32_t>(ny) << 16) + static_cast<uint32_t>(nx));
    }

    const int32_t searchAt = S4R_CAIDarkTribe_IndexOfVectorValue_500560(self, packed);
    if (searchAt != -1)
        S4R_CAIDarkTribe_VectorRemoveAt_5004D0(self, searchAt);
    const int32_t idsAt = S4R_CAIDarkTribe_IndexOfValue(self, packed);
    if (idsAt != -1)
        S4R_CAIDarkTribe_RemoveIndex_500360(self, idsAt);

    /* the word of the cell below (x, y + 1) gives the index of the record to return */
    const uint32_t below = (static_cast<uint32_t>(y + 1) << 16) + static_cast<uint32_t>(x);
    const int32_t t = S4R_CAIDarkTribe_CellWordMinus1_500330(self, below);
    if (t < 0)
        return 0;
    const uint32_t begin = *reinterpret_cast<const uint32_t *>(o + 0x202C);
    const uint32_t end = *reinterpret_cast<const uint32_t *>(o + 0x2030);
    const int32_t count = begin ? static_cast<int32_t>(end - begin) >> 3 : 0;
    if (t >= count)
        return 0;
    const uint32_t *rec = reinterpret_cast<const uint32_t *>(begin + 8u * static_cast<uint32_t>(t));
    return (static_cast<uint64_t>(rec[0]) << 32) | rec[1];
}

/* The cell entry of (x, y) is 42 bytes at 0x7DB3A8, indexed (y << 6) + x (32-bit wrap as in the binary). */
static uint8_t *CAIDarkTribeCellEntry(uint32_t x, uint32_t y)
{
    const uint32_t index = (y << 6) + x;
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x007DB3A8u + index * 42u));
}

/* The search of slot 2 (0x4FF040). Every exit returns its result here; the caller frees the local vector. In order:
 *  1. the list (0x5005D0): when the block of a node is this block and the node is a neighbour of (x, y), return its id;
 *  2. the own cell, when its entry byte sum (0x501380) is nonzero and the block scan (0x500AA0) of the cell fills the
 *     vector: the first vector cell that is a neighbour of (x, y) is returned at once;
 *  3. the block vector at +0x203C, last hit wins: for each block that is a neighbour of (cx, cy), with a nonzero byte
 *     sum and a nonempty block scan, the first vector cell that neighbours (x, y) becomes the result and sets the found
 *     flag, and the loop continues. A block with no neighbouring cell returns vec[0] at once when no block has been
 *     found yet, and otherwise the loop continues. The result is 0 when nothing matched. */
static uint32_t CAIDarkTribeSlot2Search(void *self, uint32_t packed, util::DwordVector &vec)
{
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t cx = static_cast<int32_t>(x) >> 4;
    const int32_t cy = y >> 4;
    const uint32_t block = (static_cast<uint32_t>(cy) << 16) + static_cast<uint32_t>(cx);
    const uint32_t self32 = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self));
    const int32_t xi = static_cast<int32_t>(x);

    if (S4R_CAIDarkTribe_IndexOfValue(self, block) != -1) {
        const int32_t count = static_cast<int32_t>(CAIDarkTribeField32(self, 0x2070));
        for (int32_t i = 0; i < count; ++i) {
            const uint32_t id = S4R_CAIDarkTribe_ListIdAt(self, i);
            const uint32_t tx = id & 0xFFFFu;
            const int32_t ty = static_cast<int32_t>(id) >> 16;
            const uint32_t tblock = (static_cast<uint32_t>(ty >> 4) << 16) + (tx >> 4);
            if (tblock == block && S4R_CAIDarkTribe_IsNeighbourOffset_501410(self32, xi, y, static_cast<int32_t>(tx), ty))
                return id;
        }
    }

    uint8_t *cell = CAIDarkTribeCellEntry(static_cast<uint32_t>(cx), static_cast<uint32_t>(cy));
    const uint32_t cellAddr = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cell));
    if (S4R_CAIDarkTribe_EntryByteSum(nullptr, cell) != 0
        && S4R_CAIDarkTribe_ScanBlockCells_500AA0(self32, static_cast<uint32_t>(cx), static_cast<uint32_t>(cy), cellAddr, &vec)) {
        for (uint32_t *p = vec.first; p != nullptr && p != vec.last; ++p) {
            const uint32_t cand = *p;
            if (S4R_CAIDarkTribe_IsNeighbourOffset_501410(self32, xi, y, static_cast<int32_t>(cand & 0xFFFFu), static_cast<int32_t>(cand) >> 16))
                return cand;
        }
    }

    uint32_t ret = 0;
    bool found = false;
    uint32_t *begin = *reinterpret_cast<uint32_t **>(static_cast<uint8_t *>(self) + 0x203C);
    uint32_t *endp = *reinterpret_cast<uint32_t **>(static_cast<uint8_t *>(self) + 0x2040);
    const int32_t blockCount = begin ? static_cast<int32_t>(endp - begin) : 0;
    for (int32_t i = 0; i < blockCount; ++i) {
        const uint32_t b = begin[i];
        const uint32_t bx = b & 0xFFFFu;
        const int32_t by = static_cast<int32_t>(b) >> 16;
        if (!S4R_CAIDarkTribe_IsNeighbourOffset_501410(self32, cx, cy, static_cast<int32_t>(bx), by))
            continue;
        uint8_t *entry = CAIDarkTribeCellEntry(bx, static_cast<uint32_t>(by));
        const uint32_t entryAddr = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(entry));
        if (S4R_CAIDarkTribe_EntryByteSum(nullptr, entry) == 0)
            continue;
        if (!S4R_CAIDarkTribe_ScanBlockCells_500AA0(self32, bx, static_cast<uint32_t>(by), entryAddr, &vec))
            continue;
        bool hit = false;
        for (uint32_t *p = vec.first; p != nullptr && p != vec.last; ++p) {
            const uint32_t cand = *p;
            if (S4R_CAIDarkTribe_IsNeighbourOffset_501410(self32, xi, y, static_cast<int32_t>(cand & 0xFFFFu), static_cast<int32_t>(cand) >> 16)) {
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
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot2_4FF040(void *self, uint32_t packed)
{
    util::DwordVector vec{};
    const uint32_t result = CAIDarkTribeSlot2Search(self, packed, vec);
    game_delete(vec.first);
    return result;
}

/* 0x4FEF10 (slot 6, stdcall, ret 0x10: self, x, y, flagArg). The id (y << 16) + x is searched in the list; when it is found,
 * every node with that id is removed (the cursor is advanced by 0x501770 before 0x501730 frees the node), and the flag at
 * +0x24 is set when fewer than 10 nodes are left. Then the block position ((y >> 4) << 16) + (x >> 4) is looked up in the
 * vector at +0x203C: when absent it is visited through 0x4FFA10. When present, the count at +0x2048 is incremented in place;
 * a count above 0x10 visits, and otherwise the cell is visited unless it is flagged (0x501350). On that flagged exit the
 * original returns the entry pointer's low byte replaced by 1 in eax (the 0x501350 result); edx is not set there. */
uint64_t CC_STDCALL S4R_CAIDarkTribe_Slot6_4FEF10(void *self, int32_t x, int32_t y, uint32_t flagArg)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    const uint32_t id = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const int32_t cx = x >> 4;
    const int32_t cy = y >> 4;
    const uint32_t block = (static_cast<uint32_t>(cy) << 16) + static_cast<uint32_t>(cx);

    if (S4R_CAIDarkTribe_IndexOfId(self, id) != -1) {
        const uint32_t sentinel = *reinterpret_cast<uint32_t *>(o + 0x206C);
        if (*reinterpret_cast<int32_t *>(o + 0x2070) != 0) {
            uint32_t cur = *reinterpret_cast<uint32_t *>(sentinel);
            while (cur != sentinel) {
                uint32_t *node = reinterpret_cast<uint32_t *>(cur);
                if (node[2] == id) {
                    uint32_t popped = 0;
                    S4R_CAIDarkTribe_ListPopFront_501770(&cur, &popped, 0);
                    uint32_t scratch = 0;
                    S4R_CAIDarkTribe_ListErase_501730(o + 0x2068, &scratch, reinterpret_cast<uint32_t *>(popped));
                } else {
                    cur = node[0];
                }
            }
        }
        if (*reinterpret_cast<int32_t *>(o + 0x2070) < 10)
            o[0x24] = 1;
    }

    const int32_t index = S4R_CAIDarkTribe_IndexOfValue(self, block);
    if (index == -1)
        return S4R_CAIDarkTribe_Visit_4FFA10(self, block, flagArg);

    uint32_t *counts = reinterpret_cast<uint32_t *>(*reinterpret_cast<uint32_t *>(o + 0x204C));
    counts[index] += 1;
    if (static_cast<int32_t>(counts[index]) > 0x10)
        return S4R_CAIDarkTribe_Visit_4FFA10(self, block, flagArg);

    const uint32_t cell = 0x007DB3A8u + 42u * ((static_cast<uint32_t>(cy) << 6) + static_cast<uint32_t>(cx));
    if (S4R_CAIDarkTribe_EntryFlagged(self, reinterpret_cast<const void *>(cell)))
        return static_cast<uint64_t>((cell & 0xFFFFFF00u) | 1u);
    return S4R_CAIDarkTribe_Visit_4FFA10(self, block, flagArg);
}
