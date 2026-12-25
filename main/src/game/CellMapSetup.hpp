/* game/CellMapSetup.hpp - 0x4015E0 (cdecl, one stack argument: the map size in cells; plain ret 0): sets up the per-cell arrays
 * of the loaded map. The name is a guess. The body is in CellMapSetup.cpp. */
#ifndef S4R_GAME_CELLMAPSETUP_HPP
#define S4R_GAME_CELLMAPSETUP_HPP

#include "msvc6.h"

namespace game {

/* 0x4015E0 (the port): the cell arrays for size x size cells */
void SetupCellMaps(int32_t size);

}

/* hook entry point for 0x4015E0 (cdecl, one stack argument; ret 0) */
void CC_CDECL S4R_SetupCellMaps_4015E0(int32_t size);

#endif
