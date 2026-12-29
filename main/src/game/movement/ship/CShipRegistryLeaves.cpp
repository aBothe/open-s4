/*
 * game/movement/ship/CShipRegistryLeaves.cpp - the leaf routines of the ship registry (CShipRegistryLeaves): 0x5265A0 (FindFreeSlot),
 * 0x526660 (RemoveCell), 0x526580 (RegisterCell), 0x5264B0 (ListAppend, thiscall: the list's count at +0, its items at +4),
 * and 0x5264D0 (CollectNear, thiscall: list, row, column, target; returns the number of leading occupied slots).
 *
 * Bucket layout (the names are by use): a bucket is 16 bytes, 4 dwords (cell ids; 0 = free). The bucket of a position p is
 * ((p >> 20) << 6) + ((p >> 4) & 0xFFF), times 16, from the base 0x9F90B4 (table A). Table B starts at 0x9F8CB4, table C at
 * 0x9F94B4 (the same buckets). The fourth dword of a bucket is an overflow slot: its neighbours in the x direction are read
 * at -16 (0x9F90B0 and 0x9F8CB0) and +16 (0x9F90D0 and 0x9F94D0), and its own bucket's overflow at 0x9F8CC0 and 0x9F94C0.
 */
#include "s4.h"
#include "game/movement/ship/CShipRegistryLeaves.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/MapPosition.hpp"

namespace game {
namespace movement {
namespace ship {


/* the bucket of a position: the cell number (y * 0x40 + x, the cell of game/MapPosition.hpp), 16 bytes each. The cell words are
   unsigned here, as the original's logical shifts read them. */
static uint32_t BucketOffset(game::map::MapPosition p)
{
    uint32_t b = ((uint32_t)(p.y >> 4) << 6) + (uint32_t)(p.x >> 4);
    return b << 4;
}

/* the start of the bucket table, for the byte offsets from it that the original uses (0x9F8CB4) */
static uint32_t ShipTableAddress()
{
    return (uint32_t)reinterpret_cast<uintptr_t>(&ShipBucketTable::Instance());
}

static uint32_t &Dword(uint32_t addr)
{
    return *(uint32_t *)(uintptr_t)addr;
}

/* 0x5265A0 (cdecl, the position; returns the free slot's address or 0): the first free of the four slots of the bucket; when
   the bucket's overflow slot is taken, or the overflow of a neighbour in x is taken, there is no slot */
uint32_t *CShipRegistryLeaves::FindFreeSlot(game::map::MapPosition pos)
{
    uint32_t off = BucketOffset(pos);
    const uint32_t index = off >> 4;
    ShipCellBucket &bucket = TableA()[index];
    for (int slot = 0; slot < 3; slot++) {
        if (bucket.slots[slot] == 0)
            return &bucket.slots[slot];
    }
    if (bucket.slots[3] != 0)                         /* the bucket's overflow slot is taken */
        return nullptr;
    if (Dword(ShipTableAddress() + 0xCu + off) != 0)                 /* table B: the overflow of this bucket */
        return nullptr;
    if (Dword(ShipTableAddress() + 0x80Cu + off) != 0)                 /* table C: the overflow of this bucket */
        return nullptr;
    uint32_t col = pos.x >> 4;
    if ((int32_t)col > 0) {
        if (Dword(ShipTableAddress() - 0x4u + off) != 0)             /* table B: the overflow of the bucket before */
            return nullptr;
        if (TableA()[index - 1].slots[3] != 0)        /* table A: the overflow of the bucket before */
            return nullptr;
    }
    if ((int32_t)col < 0x3F) {
        if (TableA()[index + 1].slots[3] != 0)        /* table A: the overflow of the bucket after */
            return nullptr;
        if (Dword(ShipTableAddress() + 0x81Cu + off) != 0)             /* table C: the overflow of the bucket after */
            return nullptr;
    }
    return &bucket.slots[3];
}

/* 0x526660 (cdecl, the cell id; returns 1 when removed, else 0): finds the id in its bucket; the slots after it move up */
int CShipRegistryLeaves::RemoveCell(game::map::MapPosition cell)
{
    ShipCellBucket &bucket = TableA()[BucketOffset(cell) >> 4];
    for (int slot = 0; slot < 4; slot++) {
        uint32_t v = bucket.slots[slot];
        if (static_cast<int>(v) == static_cast<int>(cell)) {
            int s = slot;
            while (s < 3) {                           /* the next occupied slots move one slot down */
                uint32_t next = bucket.slots[s + 1];
                if (next == 0)
                    break;
                bucket.slots[s] = next;
                s++;
            }
            bucket.slots[s] = 0;
            return 1;
        }
        if (v == 0)
            return 0;
    }
    return 0;
}

/* 0x526580 (cdecl, the cell id; returns 1 when registered, else 0): stores the id in the free slot the search gives */
int CShipRegistryLeaves::RegisterCell(game::map::MapPosition cell)
{
    uint32_t *slot = FindFreeSlot(cell);
    if (slot == nullptr)
        return 0;
    *slot = cell;
    return 1;
}

/* 0x5264B0 (thiscall, one argument; ret 4): appends the value to the list: the count at +0, the items from +4 */
void CShipRegistryLeaves::ListAppend(uint32_t *list, uint32_t value)
{
    uint32_t n = list[0];
    list[n + 1] = value;
    list[0] = n + 1;
}

/* 0x5264D0 (thiscall, three arguments x, y, target; ret 0xC): the bucket (y << 6) + x of table A: the slots with an id, in order,
   up to the first free one; each occupied slot whose cell is within the distance 18 of the target is appended to the list.
   Returns the number of slots passed (the first free slot's index, or 4). */
int CShipRegistryLeaves::CollectNear(uint32_t *list, uint32_t x, uint32_t y, uint32_t target)
{
    const ShipCellBucket &bucket = TableA()[(y << 6) + x];   /* 0x5264D0: (arg2 << 6) + arg1, arg1 = x (the low part), arg2 = y */
    int i = 0;
    for (; i < 4; i++) {
        uint32_t cell = bucket.slots[i];
        if (cell == 0)
            break;
        int dy = (int)((target >> 16) - (cell >> 16));
        int dx = (int)((target & 0xFFFF) - (cell & 0xFFFF));
        if (game::map::HexDistance(dx, dy) <= 0x12)
            ListAppend(list, cell);
    }
    return i;
}

/* 0x526480 (cdecl, two arguments a, b; ret 0): the hex distance of the two packed cells (x in the low word, y in the high word).
   The original reads the high words with sar (signed) and the low words with and 0xFFFF (unsigned), then tail-jumps to
   HexDistance (0x51BCA0) with dx in ecx and dy in edx. */
int CShipRegistryLeaves::PackedDistance(uint32_t a, uint32_t b)
{
    const int dx = (int)(b & 0xFFFF) - (int)(a & 0xFFFF);
    const int dy = ((int32_t)b >> 16) - ((int32_t)a >> 16);
    return game::map::HexDistance(dx, dy);
}

/* 0x5261B0 (thiscall, one argument (the target); ret 4): over the list (count at +0, items from +4), the distances d of the
   items below 10 give two minima. When d is below the first (which starts at 0, so it never is) the first moves to the
   second and d becomes the first; else the second is lowered to d. The result is 10 - second, with 10 as the start of the
   second minimum (the empty list gives 0): the listing reads an uninitialized local there; the rebuild uses 10 (decided). */
int CShipRegistryLeaves::MinDistanceCode(uint32_t *list, uint32_t target)
{
    int first = 0;                                        /* [esp+0x14] */
    int second = 10;                                      /* [esp+0x10] */
    uint32_t n = list[0];
    for (uint32_t i = 0; i < n; i++) {
        uint32_t cell = list[i + 1];
        int dx = (int)((cell & 0xFFFF) - (target & 0xFFFF));
        int dy = (int)((cell >> 16) - (target >> 16));
        int d = game::map::HexDistance(dx, dy);
        if (d >= 10)
            continue;
        if (d >= first) {
            if (d < second)
                second = d;
        } else {
            second = first;
            first = d;
        }
    }
    return 10 - second;
}

/* 0x526260 (thiscall, one argument (the position); ret 4): collects the cells within 18 of the position from the bucket
   of the position (tables A, B and C, the four slots of each, up to the first free one), then from the previous bucket
   (only when the column is above 0), then the three buckets of the next column (CollectNear at column + 1 for the rows
   row, row - 1 and row + 1, only when the column is below 63). */
static int CollectFromBucket(uint32_t *list, const uint32_t *slots, uint32_t p)
{
    for (int i = 0; i < 4; i++) {
        uint32_t cell = slots[i];
        if (cell == 0)
            break;
        int dy = (int)((p >> 16) - (cell >> 16));
        int dx = (int)((p & 0xFFFF) - (cell & 0xFFFF));
        if (game::map::HexDistance(dx, dy) <= 0x12)
            CShipRegistryLeaves::ListAppend(list, cell);
    }
    return 0;
}

int CShipRegistryLeaves::CollectAround(uint32_t *list, uint32_t p)
{
    uint32_t row = p >> 20;
    uint32_t col = (p >> 4) & 0xFFF;
    const uint32_t index = (row << 6) + col;
    const uint32_t off = index << 4;
    CollectFromBucket(list, TableA()[index].slots, p);    /* table A, the bucket */
    CollectFromBucket(list, reinterpret_cast<const uint32_t *>(ShipTableAddress() + 0x0u + off), p);        /* table B, the bucket */
    CollectFromBucket(list, reinterpret_cast<const uint32_t *>(ShipTableAddress() + 0x800u + off), p);        /* table C, the bucket */
    if ((int32_t)col > 0) {
        CollectFromBucket(list, TableA()[index - 1].slots, p);    /* table A, the previous bucket */
        CollectFromBucket(list, reinterpret_cast<const uint32_t *>(ShipTableAddress() - 0x10u + off), p);    /* table B, the previous bucket */
        CollectFromBucket(list, reinterpret_cast<const uint32_t *>(ShipTableAddress() + 0x7F0u + off), p);    /* table C, the previous bucket */
    }
    if (col < 0x3F) {
        CollectNear(list, col + 1, row, p);
        CollectNear(list, col + 1, row - 1, p);
        CollectNear(list, col + 1, row + 1, p);
    }
    return 0;
}

}
}
}

uint32_t CC_CDECL S4R_ShipRegistry_FindFreeSlot(uint32_t pos)
{
    return (uint32_t)(uintptr_t)game::movement::ship::CShipRegistryLeaves::FindFreeSlot(game::map::MapPosition(pos));
}
int CC_CDECL S4R_ShipRegistry_RemoveCell(uint32_t cell)
{
    return game::movement::ship::CShipRegistryLeaves::RemoveCell(game::map::MapPosition(cell));
}
int CC_CDECL S4R_ShipRegistry_RegisterCell(uint32_t cell)
{
    return game::movement::ship::CShipRegistryLeaves::RegisterCell(game::map::MapPosition(cell));
}

/* thunks: the hook entries (the thiscall ones take the list in ECX) */
void CC_THISCALL S4R_ShipRegistry_ListAppend(uint32_t *list, uint32_t value) { game::movement::ship::CShipRegistryLeaves::ListAppend(list, value); }
int CC_THISCALL S4R_ShipRegistry_CollectNear(uint32_t *list, uint32_t x, uint32_t y, uint32_t target) { return game::movement::ship::CShipRegistryLeaves::CollectNear(list, x, y, target); }
int CC_THISCALL S4R_ShipRegistry_MinDistanceCode(uint32_t *list, uint32_t target) { return game::movement::ship::CShipRegistryLeaves::MinDistanceCode(list, target); }
int CC_THISCALL S4R_ShipRegistry_CollectAround(uint32_t *list, uint32_t p) { return game::movement::ship::CShipRegistryLeaves::CollectAround(list, p); }
int CC_CDECL S4R_ShipRegistry_PackedDistance(uint32_t a, uint32_t b)
{
    const int distance = game::movement::ship::CShipRegistryLeaves::PackedDistance(a, b);
    S4R_NO_TAIL_JUMP();
    return distance;
}
