/* game/map/TileWalkQueue.cpp - game::map::TileWalkQueue (see TileWalkQueue.hpp): the queue of the flood fill (the class name is a guess).
   FloodFill (0x51FB90, cdecl, three arguments: set, table id, position; returns the count): the flood fill over the word grid at
   0x9A4124 + 4 * table id, from the position, with the queue at 0x903E10 and the id set. The set is reset to the seed value and filled with
   the other values; the mark bytes at 0x903E1D share memory with the Push slots (open point). TileIdSet::Add is the append that the flood
   fill does inline.
   Reset (0x51FAC0), ResetInstance (0x51FB80), and Push (0x51FAE0, thiscall, two stack arguments, ret 8): Push stores the key, the cell
   index W*y + x and the local index of a 16 x 16 block, and writes a -1 slot of the 144-entry ring. The callers 0x51FBE9, 0x520F16 and
   0x52144C are still original.
   Checked: checkrets 0 mismatches; random map hits 1982 for Push and 1 for Reset and ResetInstance. Not yet tested in the game. */
#include "s4.h"
#include "game/map/TileWalkQueue.hpp"

namespace game::map {

/* 0x51FAC0 (thiscall, no stack arguments; returns this) */
TileWalkQueue *TileWalkQueue::Reset()
{
    count_ = 0;
    uint32_t *slots = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xD);
    for (uint32_t i = 0; i < 0x90; ++i)
        slots[i] = 0xFFFFFFFFu;
    return this;
}

/* 0x51FB80 (cdecl, no arguments) */
TileWalkQueue *TileWalkQueue::ResetInstance()
{
    return Instance()->Reset();
}

/* 0x51FAE0 (thiscall, two stack arguments; ret 8) */
void TileWalkQueue::Push(uint32_t a, uint32_t b)
{
    const uint32_t blockA = (a & 0xFFFFFFF0u) - 1;   /* eax: (a & ~0xF) - 1, the and on al keeps the other bytes of a */
    const uint32_t blockB = (b & 0xFFFFFFF0u) - 1;   /* edx */
    key_ = (blockB << 16) + blockA;
    const uint32_t width = GAME_VAR(uint32_t, 0x009A4134u);
    cell_ = width * blockB + blockA;
    local_ = (b - blockB) * 32u - blockA + a;
    /* the slot at +0xD + 4 * count gets -1; the count moves on, and goes back to zero after 0x90 entries */
    const uint32_t count = count_;
    uint32_t *slots = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xD);
    slots[count] = 0xFFFFFFFFu;
    count_ = count >= 0x8Fu ? 0 : static_cast<uint8_t>(count + 1);
}

/* 0x51FB90 (cdecl, three stack arguments: set, tid, pos; plain ret). The argument order was read from the prologue: the set
   is in ecx for Reset, the table id is at [E+8] (0x9A4124 + 4 * tid), the position at [E+0xC]. The dword at 0x9A4134 is the grid
   width W; the word grid is indexed by W * y + x with x the low word and y the high word of pos (sar 16). The six mark offsets
   come from 0x5F91B4, the six cell offsets from 0x86AD48 (set from W at run time). */
uint32_t TileWalkQueue::FloodFill(TileIdSet *set, uint32_t tid, uint32_t pos)
{
    constexpr uint32_t kGridWidthAddr = 0x009A4134u;
    constexpr uint32_t kGridTableAddr = 0x009A4124u;
    constexpr uint32_t kMarkOffsetsAddr = 0x005F91B4u;
    constexpr uint32_t kCellOffsetsAddr = 0x0086AD48u;
    constexpr uint32_t kRingSize = 0x100u;
    constexpr uint32_t kSetMinId = 10u;
    constexpr uint32_t kSetIdSpan = 0x7FF4u;

    const game::map::MapPosition walkAt(static_cast<int>(pos));
    const uint32_t x = static_cast<uint32_t>(walkAt.X());
    const int32_t y = walkAt.Y();
    const int32_t width = *reinterpret_cast<const int32_t *>(kGridWidthAddr);
    const uint16_t *grid = reinterpret_cast<uint16_t *const *>(kGridTableAddr)[tid];
    const uint32_t seed = grid[width * y + static_cast<int32_t>(x)];

    set->Reset(seed);

    TileWalkQueue *queue = Instance();
    queue->Push(x, static_cast<uint32_t>(y));

    uint8_t *marks = queue->Marks();
    const uint8_t mark = queue->count_;
    const uint32_t cellBase = queue->cell_;
    const uint32_t start = queue->local_;

    uint32_t ring[kRingSize];
    uint32_t head = 0;
    uint32_t tail = 1;
    uint32_t count = 1;
    ring[0] = start;
    marks[start] = mark;

    const int32_t *markOffsets = reinterpret_cast<const int32_t *>(kMarkOffsetsAddr);
    const int32_t *cellOffsets = reinterpret_cast<const int32_t *>(kCellOffsetsAddr);

    while (head != tail)
    {
        const uint32_t v = ring[head];
        head = (head + 1) & (kRingSize - 1);

        const int32_t vi = static_cast<int32_t>(v);
        const int32_t row = ((vi + (vi < 0 ? 31 : 0)) >> 5) * width;
        const int32_t col = vi % 32;
        const int32_t cell = static_cast<int32_t>(cellBase) + row + col;

        for (int k = 0; k < 6; ++k)
        {
            const uint32_t mk = v + static_cast<uint32_t>(markOffsets[k]);
            if (marks[mk] == mark)
                continue;
            marks[mk] = mark;

            const uint32_t nv = grid[cell + cellOffsets[k]];
            if (nv == seed)
            {
                ring[tail] = mk;
                tail = (tail + 1) & (kRingSize - 1);
                ++count;
            }
            else if (nv - kSetMinId <= kSetIdSpan && !set->Contains(nv))
            {
                set->Add(nv);
            }
        }
    }
    return count;
}

} // namespace game::map

CC_THISCALL game::map::TileWalkQueue *S4R_TileWalkQueue_Reset(void *self)
{
    return static_cast<game::map::TileWalkQueue *>(self)->Reset();
}

CC_CDECL game::map::TileWalkQueue *S4R_TileWalkQueue_ResetInstance()
{
    return game::map::TileWalkQueue::ResetInstance();
}

CC_THISCALL void S4R_TileWalkQueue_Push(void *self, uint32_t a, uint32_t b)
{
    static_cast<game::map::TileWalkQueue *>(self)->Push(a, b);
}

CC_CDECL uint32_t S4R_TileWalkQueue_FloodFill(void *set, uint32_t tid, uint32_t pos)
{
    const uint32_t count = game::map::TileWalkQueue::FloodFill(static_cast<game::map::TileIdSet *>(set), tid, pos);
    S4R_NO_TAIL_JUMP();
    return count;
}
