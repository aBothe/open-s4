/*
 * MapGenCellMap.cpp - the accessor of the DLL's cell array (global 0x1A80905C).
 */
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

MapGenCellMap::Cell *MapGenCellMap::Cells()
{
    return *reinterpret_cast<Cell **>(static_cast<uintptr_t>(0x1A80905Cu));
}

} /* namespace mapgenerator */
} /* namespace engine */
