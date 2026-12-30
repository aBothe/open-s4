/* game/map/TileWalkQueue.hpp - the fixed object at 0x903E10 that the tile walk (0x51FB90) uses as its queue. The owner class is
   not named in the original; the class name is a guess after its job. Layout as read from 0x51FAC0: a count byte at +0xC, and
   0x90 dwords from +0xD on, which Reset fills with -1. */
#ifndef S4R_GAME_MAP_TILEWALKQUEUE_HPP
#define S4R_GAME_MAP_TILEWALKQUEUE_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "game/map/TileIdSet.hpp"

namespace game::map {

class TileWalkQueue {
public:
    /* the queue object at 0x903E10 */
    static TileWalkQueue *Instance() { return reinterpret_cast<TileWalkQueue *>(::game::map::CTilingState::Instance().walkQueue); }

    /* 0x51FAC0 (thiscall, no stack arguments; returns this in eax): the count byte at +0xC becomes zero and the 0x90 dwords
       from +0xD on become -1. */
    TileWalkQueue *Reset();

    /* 0x51FB80 (cdecl, no arguments; returns the object in eax): Reset on Instance(). */
    static TileWalkQueue *ResetInstance();

    /* 0x51FAE0 (thiscall, two stack arguments, ret 8): a is the x of the walk (the low word of its position), b the y (the
       high word). It stores the entry of the 16x16 block that holds the position: with bx = (b & ~0xF) - 1 and ax = (a & ~0xF) - 1,
       key = (bx << 16) + ax at +0, the cell index W * bx + ax at +4 (W = the dword at 0x9A4134, the same W * y + x as the walk),
       and the local index 32 * (b - bx) - ax + a at +8. Then it sets the dword at +0xD + 4 * count to -1 and advances the count
       byte; the count goes back to zero after 0x90 entries (count 0x8F -> 0). The meaning of the local index and of the -1 slots
       is not settled; see the open points. */
    void Push(uint32_t a, uint32_t b);

    /* 0x51FB90 (cdecl, three stack arguments: the id set (TileIdSet), the table id (the grid at 0x9A4124 + 4 * id), the packed
       position (x low word, y high word); plain ret; name is a guess). A flood fill over the grid from the position: the seed
       value is the grid word there; the set is reset to it. The walk keeps a ring of 256 local indexes (starting with the
       local index of the seed, from Push). Its mark is the count byte (+0xC, read after Push): each mark byte at
       +0xD + index is compared with it and set to it when the walk visits the index. A neighbour with the seed value is
       counted and queued; another value in the range from 10 to 0x7FFE (the check is (value - 10) <= 0x7FF4) that is not yet in the set goes into the set.
       Returns the count (1 for the seed itself). */
    static uint32_t FloodFill(TileIdSet *set, uint32_t tid, uint32_t pos);

    /* 0x520400 (cdecl, two stack arguments: the tile record index, the value; plain ret; returns al, bool): flood from the record
       (table id = bit 27 of its flags, seed = its packed position) into a 0x100-byte set, then whether the set holds value. */
    static bool FloodContainsValue(uint32_t recordIndex, uint32_t value);

    /* 0x520460 (cdecl, two stack arguments: the tile record index, the value; plain ret; returns eax: the counter). The flood of
       the record into a 0x100-byte set; the counter goes up for the set's ids that are (or are not) links of the record, and for
       the record's links by their flags and masks (see the .cpp). The name is a guess from the counts. */
    static int32_t CountFloodMismatches(uint32_t recordIndex, uint32_t value);

    /* The mark bytes of the walk start at +0xD (the slots of Push start there too; the two share memory, see the open points). */
    uint8_t *Marks() { return marks_; }

    /* the layout fields are public so the offset checks below can name them */
    uint32_t key_;
    uint32_t cell_;
    uint32_t local_;
    uint8_t count_;
#pragma pack(push, 1)
    union {
        uint8_t  marks_[0x240]; /* +0x0D */
        uint32_t slots_[0x90];  /* +0x0D, unaligned as in the original */
    };
#pragma pack(pop)
};

static_assert(offsetof(TileWalkQueue, key_) == 0, "TileWalkQueue::key_ must sit at +0");
static_assert(offsetof(TileWalkQueue, cell_) == 4, "TileWalkQueue::cell_ must sit at +4");
static_assert(offsetof(TileWalkQueue, local_) == 8, "TileWalkQueue::local_ must sit at +8");
static_assert(offsetof(TileWalkQueue, count_) == 0xC, "TileWalkQueue::count_ must sit at +0xC");
static_assert(offsetof(TileWalkQueue, marks_) == 0xD, "TileWalkQueue::marks_ must sit at +0xD");
static_assert(offsetof(TileWalkQueue, slots_) == 0xD, "TileWalkQueue::slots_ must sit at +0xD");

} // namespace game::map

CC_THISCALL game::map::TileWalkQueue *S4R_TileWalkQueue_Reset(void *self);
CC_CDECL game::map::TileWalkQueue *S4R_TileWalkQueue_ResetInstance();
CC_THISCALL void S4R_TileWalkQueue_Push(void *self, uint32_t a, uint32_t b);
CC_CDECL uint32_t S4R_TileWalkQueue_FloodFill(void *set, uint32_t tid, uint32_t pos);
CC_CDECL bool S4R_TileWalkQueue_FloodContainsValue(uint32_t recordIndex, uint32_t value); /* 0x520400 (cdecl, ret 0) */
CC_CDECL int32_t S4R_TileWalkQueue_CountFloodMismatches(uint32_t recordIndex, uint32_t value); /* 0x520460 (cdecl, ret 0) */

#endif
