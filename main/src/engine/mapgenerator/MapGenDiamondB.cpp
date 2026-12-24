/*
 * MapGenDiamondB.cpp - the constructor (0x1A802B40) and the slot-2 routine (0x1A802E70) of MapGenDiamondB.
 */
#include "engine/mapgenerator/MapGenDiamondB.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A802B40 (thiscall, ret 0x1C): the base constructor gets 0 as its fifth argument, then the tables and the vtable */
MapGenDiamondB *MapGenDiamondB::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, WordGrid *a7)
{
    MapGenDiamond::Construct(a1, a2, a3, a4, 0, a5, a6, a7);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A808094u));
    const int32_t dx[6] = {-1, 0, 1, 1, 0, -1};
    const int32_t dy[6] = {0, 1, 1, 0, -1, -1};
    for (int k = 0; k < 6; ++k) {
        NeighbourDx[k] = dx[k];
        NeighbourDy[k] = dy[k];
    }
    return this;
}

/* 0x1A802E70 (thiscall, ret 8):
 *   idx = y * Side + x; if (cells[idx].Kind != 0x10) return;
 *   best = 0xFF; for k in 0..5 (k-th neighbour (nx, ny) = (x + dx[k], y + dy[k])):
 *     v = cells[ny * Side + nx].Value; if (best > v && Grid->Get(nx - OriginX, ny - OriginY) != 0) best = v;
 *   cells[idx].Value = best >= 0xFA ? best : best + 1 (byte)
 * The Get is only made when best > v, as in the listing (jle skips it). */
void MapGenDiamondB::RelaxCell(int32_t x, int32_t y)
{
    MapGenCellMap::Cell *cells = MapGenCellMap::Cells();
    const int32_t centre = y * Side + x;
    if (cells[centre].Kind != engine::CellKind::Grass)
        return;

    uint8_t best = 0xFF;
    for (int k = 0; k < 6; ++k) {
        const int32_t nx = x + NeighbourDx[k];
        const int32_t ny = y + NeighbourDy[k];
        const uint8_t v = cells[ny * Side + nx].Value;
        if (best > v && Grid->Get(nx - OriginX, ny - OriginY) != 0)
            best = v;
    }

    cells[centre].Value = (best >= 0xFA) ? best : static_cast<uint8_t>(best + 1);
}

namespace {
typedef void (CC_THISCALL *PairSlotFn)(void *self, int32_t a, int32_t b);

/* the function in slot `index` of the object's own vtable (the first dword of the object) */
void *SlotOf(const void *self, unsigned index)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(self);
    return vt[index];
}
} /* namespace */

/* 0x1A802BB0 (thiscall, ret 8; frame 0x20 bytes, no buffers passed by address). The listing's stack slots map to these
 * locals: [esp+0x10] = L10 (the step value, 1 at entry, raised by each move and each Set), [esp+0x14] = L14 (scan counter,
 * 0..7), [esp+0x18] = L18 (neighbour counter of the rescan), [esp+0x1C] = L1C (saved k), [esp+0x20] = L20 (copy of x),
 * [esp+0x24]/[esp+0x28] = L24/L28 (best x/y), [esp+0x2C] = L2C (neighbour value), byte [esp+0x34] = B34 (seen flag; the
 * first argument slot), byte [esp+0x38] = B38 (done flag; the second argument slot). ebx = bx, ebp = by, edi = k.
 * Labels follow the listing blocks: A/A2 (first probe), C28 (scan start), D33/C64 (scan), E1A (move), CC3/CCC (final
 * block), CFE/D0A/D15 (rescan of the six neighbours), E05, DB9, DE6, DEF, EXIT.
 * The Grid->Get of a neighbour is (dx[k] + bx - OriginX, dy[k] + by - OriginY); the Set and the slot 2 call take (bx, by). */
void MapGenDiamondB::Trace(int32_t x, int32_t y)
{
    int32_t bx = x;   /* ebx */
    int32_t by = y;   /* ebp */
    int32_t k = 0;    /* edi */
    int32_t L10 = 0;
    int32_t L14 = 0;
    int32_t L18 = 0;
    int32_t L1C = 0;
    int32_t L20 = x;
    int32_t L24 = 0;
    int32_t L28 = 0;
    int32_t L2C = 0;
    uint8_t B34 = 0;
    uint8_t B38 = 0;
    uint16_t g = 0;
    int32_t j = 0;
    int32_t old = 0;
    int32_t v = 0;

    /* 1A802BB0 .. 1A802BE8: L10 = 1, probe neighbour 0 of the start */
    L10 = 1;
    if (Grid->Get(NeighbourDx[0] + bx - OriginX, NeighbourDy[0] + by - OriginY) != 0)
        goto C28;

    /* 1A802BF2 (A2): walk the other neighbours while by > 0; k wraps to 0 and by goes down */
A2:
    if (by <= 0)
        goto C28;
    ++k;
    if (k == 6) {
        k = 0;
        --by;
    }
    if (Grid->Get(NeighbourDx[k] + x - OriginX, NeighbourDy[k] + by - OriginY) == 0)
        goto A2;

    /* 1A802C28 (C28): scan start */
C28:
    k = 0;
    B34 = 0;
    L14 = 0;

    /* 1A802C33 (D33): with B34 set, neighbour k must be set in the grid, else move (E1A) */
D33:
    if (B34 != 0 && Grid->Get(NeighbourDx[k] + bx - OriginX, NeighbourDy[k] + by - OriginY) == 0)
        goto E1A;

    /* 1A802C64 (C64) */
    if (L14 >= 7)
        goto EXIT;
    if (Grid->Get(NeighbourDx[k] + bx - OriginX, NeighbourDy[k] + by - OriginY) != 0)
        B34 = 1;
    /* 1A802C99: k advances over 0..5, L1C keeps the new k */
    if (k == 5) {
        L1C = 0;
        k = 0;
    } else {
        ++k;
        L1C = k;
    }
    /* 1A802CB1 */
    ++L14;
    if (L14 != 7)
        goto D33;

    /* 1A802CC3 (CC3): slot 2 on the current cell, then Set with the step value, the step value goes up */
    reinterpret_cast<PairSlotFn>(SlotOf(this, 2))(this, bx, by);
    old = L10;
    L10 = old + 1;
    Grid->Set(bx - OriginX, by - OriginY, static_cast<uint16_t>(old));
    L24 = 0;
    L28 = 0;
    B38 = 0;

    /* 1A802CFE (CFE) */
CFE:
    if (B38 != 0)
        goto D33;

    /* 1A802D0A (D0A): rescan the six neighbours for the best one */
    L18 = 0;

    /* 1A802D15 (D15) */
D15:
    j = L18;
    if (Grid->Get(NeighbourDx[j] + bx - OriginX, NeighbourDy[j] + by - OriginY) == 0)
        goto E05;
    g = Grid->Get(NeighbourDx[j] + bx - OriginX, NeighbourDy[j] + by - OriginY);
    L2C = g;
    g = Grid->Get(bx - OriginX, by - OriginY);
    if (L2C == static_cast<int32_t>(g) - 1) {
        bx = L20;
        L24 = NeighbourDx[j] + L20;
        L28 = NeighbourDy[j] + by;
    } else {
        bx = L20;
    }
    /* 1A802DA4 */
    ++L18;
    if (L18 < 6)
        goto D15;
    goto DB9;

    /* 1A802E05 (E05): neighbour j is zero, the rescan goes on; L14 = 0 */
E05:
    if (L18 >= 6)
        goto DB9;
    L14 = 0;
    v = L10;
    goto DE6;

    /* 1A802DB9 (DB9): the best candidate is the current cell now; its grid value becomes the step value */
DB9:
    by = L28;
    bx = L24;
    L20 = bx;
    v = Grid->Get(bx - OriginX, by - OriginY);

    /* 1A802DE6 (DE6): step value = value & 0xFFFF; a value of 1 sets the done flag */
DE6:
    L10 = v & 0xFFFF;
    if (L10 == 1)
        B38 = 1;

    /* 1A802DEF (DEF): restore k; the rescan repeats (D33) unless all six were visited (CFE) */
    k = L1C;
    if (L18 == 6)
        goto CFE;
    goto D33;

    /* 1A802E1A (E1A): move. Slot 2 on the current cell, Set with the step value, then the step follows neighbour k */
E1A:
    if (L14 >= 7)
        goto EXIT;
    reinterpret_cast<PairSlotFn>(SlotOf(this, 2))(this, bx, by);
    old = L10;
    L10 = old + 1;
    Grid->Set(bx - OriginX, by - OriginY, static_cast<uint16_t>(old));
    bx += NeighbourDx[k];
    by += NeighbourDy[k];
    L20 = bx;
    goto C28;

EXIT:
    return;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondB *CC_THISCALL MapGenHook_MapGenDiamondB_Construct(engine::mapgenerator::MapGenDiamondB *self,
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, engine::mapgenerator::WordGrid *a7)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7);
}

void CC_THISCALL MapGenHook_MapGenDiamondB_RelaxCell(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y)
{
    self->RelaxCell(x, y);
}

void CC_THISCALL MapGenHook_MapGenDiamondB_Trace(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y)
{
    self->Trace(x, y);
}
