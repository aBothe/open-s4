/* LayerGrid.cpp - see LayerGrid.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/LayerGrid.hpp"
#include "engine/gfxengine/TerrainCells.hpp"

namespace engine::gfxengine {

/* 0x18C02050 */
void LayerGrid::Set(int32_t mapSize, void *cells)
{
    TerrainCells::MapSize() = mapSize;
    Cells() = cells;
    CellCount() = static_cast<uint32_t>(mapSize) * static_cast<uint32_t>(mapSize); /* imul: wraps */
}

} /* namespace engine::gfxengine */
