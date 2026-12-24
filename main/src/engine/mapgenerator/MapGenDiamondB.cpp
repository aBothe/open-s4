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
    if (cells[centre].Kind != 0x10)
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
