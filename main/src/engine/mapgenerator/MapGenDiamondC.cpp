/*
 * MapGenDiamondC.cpp - the constructor of MapGenDiamondC (0x1A8065D0).
 */
#include "engine/mapgenerator/MapGenDiamondC.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A8065D0 (thiscall, ret 0x1C): call 0x1A802B40 with the seven arguments, then mov [esi],0x1A8080DC; returns this */
MapGenDiamondC *MapGenDiamondC::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, WordGrid *grid)
{
    MapGenDiamondB::Construct(left, top, right, bottom, margin, side, grid);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080DCu));
    return this;
}

/* 0x1A806680 (thiscall, ret 8). Listing: ebx = x, ecx = y; the six neighbour steps use the tables at +0x2C (dx) and +0x44 (dy)
 * and read the cell at Side * (y + dy) + (x + dx); the Grid->Get test (x + dx - OriginX, y + dy - OriginY) follows only when
 * best > value (the jle), as in RelaxCell. After the loop: best < 0xFA takes one LCG step (count++, seed = seed * 0x6C078965 + 1)
 * and stores best + ((seed >> 16) & 1) + 3 as a byte; otherwise stores best. Then kind = (value < threshold) ? 0x20 : 0x80. */
void MapGenDiamondC::Settle(int32_t x, int32_t y)
{
    MapGenCellMap::Cell *cells = MapGenCellMap::Cells();

    uint8_t best = 0xFF;
    for (int32_t k = 0; k < 6; ++k) {
        const int32_t nx = x + NeighbourDx[k];
        const int32_t ny = y + NeighbourDy[k];
        const uint8_t value = cells[ny * Side + nx].Value;
        if (best > value && Grid->Get(nx - OriginX, ny - OriginY) != 0)
            best = value;
    }

    const int32_t centre = Side * y + x;
    if (best < 0xFA) {
        const uint32_t seed = MapGenLcg::Current()->Next();
        cells[centre].Value = static_cast<uint8_t>(best + static_cast<int32_t>((seed >> 16) & 1) + 3);
    } else {
        cells[centre].Value = best;
    }

    cells[centre].Kind = cells[centre].Value < TerrainPasses::HeightThreshold() ? engine::CellKind::Rock : engine::CellKind::Snow;
}

} /* namespace mapgenerator */
} /* namespace engine */

void CC_THISCALL MapGenHook_MapGenDiamondC_Settle(engine::mapgenerator::MapGenDiamondC *self, int32_t x, int32_t y)
{
    self->Settle(x, y);
}

engine::mapgenerator::MapGenDiamondC *CC_THISCALL MapGenHook_MapGenDiamondC_Construct(engine::mapgenerator::MapGenDiamondC *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, margin, side, grid);
}
