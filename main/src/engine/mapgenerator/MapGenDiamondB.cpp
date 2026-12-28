/*
 * MapGenDiamondB.cpp - the constructor (0x1A802B40) and the slot-2 routine (0x1A802E70) of MapGenDiamondB.
 */
#include "engine/mapgenerator/MapGenDiamondB.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A802B40 (thiscall, ret 0x1C): the base constructor gets 0 as its fifth argument, then the tables and the vtable */
MapGenDiamondB *MapGenDiamondB::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, WordGrid *grid)
{
    MapGenDiamond::Construct(left, top, right, bottom, 0, margin, side, grid);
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
typedef void (CC_THISCALL *PairSlotFn)(void *self, int32_t first, int32_t second);

/* the function in slot `index` of the object's own vtable (the first dword of the object) */
void *SlotOf(const void *self, unsigned index)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(self);
    return vt[index];
}
} /* namespace */

/* 0x1A802BB0 (thiscall, ret 8; frame 0x20 bytes, no buffers passed by address). The listing's stack slots map to these
 * locals: [esp+0x10] = stepValue (1 at entry, raised by each move and each Set), [esp+0x14] = scanCount (0..7),
 * [esp+0x18] = rescanCount (neighbour counter of the rescan), [esp+0x1C] = savedK, [esp+0x20] = savedX (copy of x),
 * [esp+0x24]/[esp+0x28] = bestX/bestY, [esp+0x2C] = neighbourValue, byte [esp+0x34] = hasSetNeighbour (the first
 * argument slot), byte [esp+0x38] = finished (the second argument slot). ebx = cellX, ebp = cellY, edi = k.
 * Labels follow the listing blocks: A/A2 (first probe), C28 (scan start), D33/C64 (scan), E1A (move), CC3/CCC (final
 * block), CFE/D0A/D15 (rescan of the six neighbours), E05, DB9, DE6, DEF, EXIT.
 * The Grid->Get of a neighbour is (dx[k] + cellX - OriginX, dy[k] + cellY - OriginY); the Set and the slot 2 call take (cellX, cellY). */
void MapGenDiamondB::Trace(int32_t x, int32_t y)
{
    int32_t cellX = x;   /* ebx */
    int32_t cellY = y;   /* ebp */
    int32_t k = 0;    /* edi */
    int32_t stepValue = 0;
    int32_t scanCount = 0;
    int32_t rescanCount = 0;
    int32_t savedK = 0;
    int32_t savedX = x;
    int32_t bestX = 0;
    int32_t bestY = 0;
    int32_t neighbourValue = 0;
    uint8_t hasSetNeighbour = 0;
    uint8_t finished = 0;
    uint16_t gridValue = 0;
    int32_t j = 0;
    int32_t previousStepValue = 0;
    int32_t candidateValue = 0;

    /* 1A802BB0 .. 1A802BE8: stepValue = 1, probe neighbour 0 of the start */
    stepValue = 1;
    if (Grid->Get(NeighbourDx[0] + cellX - OriginX, NeighbourDy[0] + cellY - OriginY) != 0)
        goto C28;

    /* 1A802BF2 (A2): walk the other neighbours while cellY > 0; k wraps to 0 and cellY goes down */
A2:
    if (cellY <= 0)
        goto C28;
    ++k;
    if (k == 6) {
        k = 0;
        --cellY;
    }
    if (Grid->Get(NeighbourDx[k] + x - OriginX, NeighbourDy[k] + cellY - OriginY) == 0)
        goto A2;

    /* 1A802C28 (C28): scan start */
C28:
    k = 0;
    hasSetNeighbour = 0;
    scanCount = 0;

    /* 1A802C33 (D33): with hasSetNeighbour set, neighbour k must be set in the grid, else move (E1A) */
D33:
    if (hasSetNeighbour != 0 && Grid->Get(NeighbourDx[k] + cellX - OriginX, NeighbourDy[k] + cellY - OriginY) == 0)
        goto E1A;

    /* 1A802C64 (C64) */
    if (scanCount >= 7)
        goto EXIT;
    if (Grid->Get(NeighbourDx[k] + cellX - OriginX, NeighbourDy[k] + cellY - OriginY) != 0)
        hasSetNeighbour = 1;
    /* 1A802C99: k advances over 0..5, savedK keeps the new k */
    if (k == 5) {
        savedK = 0;
        k = 0;
    } else {
        ++k;
        savedK = k;
    }
    /* 1A802CB1 */
    ++scanCount;
    if (scanCount != 7)
        goto D33;

    /* 1A802CC3 (CC3): slot 2 on the current cell, then Set with the step value, the step value goes up */
    reinterpret_cast<PairSlotFn>(SlotOf(this, 2))(this, cellX, cellY);
    previousStepValue = stepValue;
    stepValue = previousStepValue + 1;
    Grid->Set(cellX - OriginX, cellY - OriginY, static_cast<uint16_t>(previousStepValue));
    bestX = 0;
    bestY = 0;
    finished = 0;

    /* 1A802CFE (CFE) */
CFE:
    if (finished != 0)
        goto D33;

    /* 1A802D0A (D0A): rescan the six neighbours for the best one */
    rescanCount = 0;

    /* 1A802D15 (D15) */
D15:
    j = rescanCount;
    if (Grid->Get(NeighbourDx[j] + cellX - OriginX, NeighbourDy[j] + cellY - OriginY) == 0)
        goto E05;
    gridValue = Grid->Get(NeighbourDx[j] + cellX - OriginX, NeighbourDy[j] + cellY - OriginY);
    neighbourValue = gridValue;
    gridValue = Grid->Get(cellX - OriginX, cellY - OriginY);
    if (neighbourValue == static_cast<int32_t>(gridValue) - 1) {
        cellX = savedX;
        bestX = NeighbourDx[j] + savedX;
        bestY = NeighbourDy[j] + cellY;
    } else {
        cellX = savedX;
    }
    /* 1A802DA4 */
    ++rescanCount;
    if (rescanCount < 6)
        goto D15;
    goto DB9;

    /* 1A802E05 (E05): neighbour j is zero, the rescan goes on; scanCount = 0 */
E05:
    if (rescanCount >= 6)
        goto DB9;
    scanCount = 0;
    candidateValue = stepValue;
    goto DE6;

    /* 1A802DB9 (DB9): the best candidate is the current cell now; its grid value becomes the step value */
DB9:
    cellY = bestY;
    cellX = bestX;
    savedX = cellX;
    candidateValue = Grid->Get(cellX - OriginX, cellY - OriginY);

    /* 1A802DE6 (DE6): step value = value & 0xFFFF; a value of 1 sets the done flag */
DE6:
    stepValue = candidateValue & 0xFFFF;
    if (stepValue == 1)
        finished = 1;

    /* 1A802DEF (DEF): restore k; the rescan repeats (D33) unless all six were visited (CFE) */
    k = savedK;
    if (rescanCount == 6)
        goto CFE;
    goto D33;

    /* 1A802E1A (E1A): move. Slot 2 on the current cell, Set with the step value, then the step follows neighbour k */
E1A:
    if (scanCount >= 7)
        goto EXIT;
    reinterpret_cast<PairSlotFn>(SlotOf(this, 2))(this, cellX, cellY);
    previousStepValue = stepValue;
    stepValue = previousStepValue + 1;
    Grid->Set(cellX - OriginX, cellY - OriginY, static_cast<uint16_t>(previousStepValue));
    cellX += NeighbourDx[k];
    cellY += NeighbourDy[k];
    savedX = cellX;
    goto C28;

EXIT:
    return;
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenDiamondB *CC_THISCALL MapGenHook_MapGenDiamondB_Construct(engine::mapgenerator::MapGenDiamondB *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, margin, side, grid);
}

void CC_THISCALL MapGenHook_MapGenDiamondB_RelaxCell(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y)
{
    self->RelaxCell(x, y);
}

void CC_THISCALL MapGenHook_MapGenDiamondB_Trace(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y)
{
    self->Trace(x, y);
}
