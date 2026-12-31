/*
 * MapGenCellMap.cpp - the accessor of the DLL's cell array (the primary grid).
 */
#include "engine/mapgenerator/MapGenCellMap.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

namespace engine {
namespace mapgenerator {

MapGenCellMap::Cell *MapGenCellMap::Cells()
{
    return reinterpret_cast<Cell *>(TerrainPasses::PrimaryGrid());
}

} /* namespace mapgenerator */
} /* namespace engine */
