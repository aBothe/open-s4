/*
 * MapGenDiamondB.hpp - a MapGenDiamond with the vtable 0x1A808094 and 0x2C more bytes (0x5C in all). Constructor 0x1A802B40.
 * The six neighbour steps of the walker are stored at +0x2C (dx) and +0x44 (dy): (-1,0) (0,1) (1,1) (1,0) (0,-1) (-1,-1).
 * Slots: 0 = 0x1A802BB0 (not ported), 1 = MarkCell (0x1A801C60), 2 = RelaxCell (0x1A802E70).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDB_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMONDB_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenDiamond.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamondB : public MapGenDiamond {
public:
    /* 0x1A802B40 (thiscall, ret 0x1C): MapGenDiamond::Construct(left, top, right, bottom, 0, margin, side, grid), then the vtable 0x1A808094
     * and the neighbour tables. Returns this. */
    MapGenDiamondB *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A802E70 (thiscall, ret 8; vtable slot 2): if the cell (x, y) has kind 0x10, its value becomes the smallest value
     * among the six neighbours whose Grid cell is not zero (starting at 0xFF), plus one when that is below 0xFA.
     * Neighbours are read without a bounds check on the cell array (the caller keeps them inside). */
    void RelaxCell(int32_t x, int32_t y);

    /* 0x1A802BB0 (thiscall, ret 8; vtable slot 0 of 0x1A808094): a boundary walk from (x, y) over the six neighbour steps.
     * It probes the grid (Grid->Get) around the current cell, moves to the neighbour that is set in the grid (calling
     * slot 2 and Grid->Set with the step counter on the way), and stops when the step counter reaches 7 with no move left.
     * Ported from the listing with a goto structure (see the .cpp); the labels are the listing's blocks. */
    void Trace(int32_t x, int32_t y);

    int32_t NeighbourDx[6]; /* +0x2C */
    int32_t NeighbourDy[6]; /* +0x44 */
};

static_assert(offsetof(MapGenDiamondB, NeighbourDx) == 0x2C, "MapGenDiamondB::NeighbourDx");
static_assert(offsetof(MapGenDiamondB, NeighbourDy) == 0x44, "MapGenDiamondB::NeighbourDy");
static_assert(sizeof(MapGenDiamondB) == 0x5C, "MapGenDiamondB size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunks (the replacements installed at 0x1A802B40 and 0x1A802E70) */
engine::mapgenerator::MapGenDiamondB *CC_THISCALL MapGenHook_MapGenDiamondB_Construct(engine::mapgenerator::MapGenDiamondB *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid);
void CC_THISCALL MapGenHook_MapGenDiamondB_RelaxCell(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenDiamondB_Trace(engine::mapgenerator::MapGenDiamondB *self, int32_t x, int32_t y);

#endif
