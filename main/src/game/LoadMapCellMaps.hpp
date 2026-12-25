/* game/LoadMapCellMaps.hpp - 0x402790 (LoadMapCellMaps.cpp): cdecl, three stack arguments (the map, the chunk id and the map
 * size in cells), plain ret 0. The name is a guess. */
#pragma once

#include "msvc6.h"

namespace io {
class CMapFile;
}

/* 0x402790 (cdecl, three stack arguments: map, chunk id, size; ret 0): fills the cell maps of the loaded map from chunk id and
 * chunk 6, then calls the tiling object's Init (slot 0) and the deco object removal. */
void CC_CDECL S4R_LoadMapCellMaps_402790(io::CMapFile *map, uint32_t chunkId, int32_t size);
