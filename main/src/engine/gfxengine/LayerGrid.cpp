/* LayerGrid.cpp - see LayerGrid.hpp */
#include "s4.h"
#include "engine/gfxengine/LayerGrid.hpp"

namespace engine::gfxengine {

/* 0x18C02050 */
void LayerGrid::Set(int32_t mapSize, void *cells)
{
    MapSize() = mapSize;
    Cells() = cells;
    CellCount() = static_cast<uint32_t>(mapSize) * static_cast<uint32_t>(mapSize); /* imul: wraps */
}

} /* namespace engine::gfxengine */
