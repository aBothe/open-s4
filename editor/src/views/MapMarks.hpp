/* MapMarks.hpp - the marks shown on the map cells and the straight fill (0x423E20, 0x423F70, 0x424640). Free functions:
 * they work on the global map arrays. Names are guesses. */
#ifndef S4E_VIEWS_MAPMARKS_HPP
#define S4E_VIEWS_MAPMARKS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

/* 0x423E20 (cdecl, one argument: the cell index; ret): sets the two mark graphics of one cell */
void CC_CDECL S4R_UpdateCellMark(int32_t cell);
/* 0x423F70 (cdecl, two arguments: x, y; ret): finds the nearest cell of value 0x63 with one matching neighbour and the
 * free cell nearest to the point, and clears the cells of the line between them */
void CC_CDECL S4R_ClearLineToNearestMarkedCell(int32_t x, int32_t y);
/* 0x424640 (cdecl, two arguments: the map size, a byte that forces the work; ret): redraws all marks */
void CC_CDECL S4R_RefreshMapMarks(int32_t size, uint8_t force);

} // namespace views
} // namespace editor

#endif
