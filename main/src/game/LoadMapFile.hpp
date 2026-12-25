/* game/LoadMapFile.hpp - 0x4022D0 (LoadMapFile.cpp): cdecl, two stack arguments (the chunk file and the map size), returns
 * true (al = 1). The name is a guess. */
#pragma once

#include "msvc6.h"

namespace io {
class CMapFile;
}

/* 0x4022D0 (cdecl, two stack arguments: the chunk file and the map size; ret; returns true): loads the per-cell arrays of
 * the map from the chunks, then the icon layer (slot 0 with chunk 0xCC) and the tiling object's Init (slot 0). */
bool CC_CDECL S4R_LoadMapFile_4022D0(io::CMapFile *f, int32_t size);
