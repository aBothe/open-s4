/* ViewCellNeighbours.hpp - counts the neighbours of a map cell whose kind matches (0x424300, cdecl, three stack arguments).
 * The cells are 4 bytes each, in the array that 0x48DB18 points to; the kind of a cell is the byte at +1 of it. The grid
 * width is the global at 0x4571A0. The six neighbours are the ones of a hex-like grid: above left, above, right, below
 * right, below and left (no above right and no below left). The name is a guess from the kind test. */
#ifndef S4E_VIEWS_VIEWCELLNEIGHBOURS_HPP
#define S4E_VIEWS_VIEWCELLNEIGHBOURS_HPP

#include <stdint.h>

namespace editor {
namespace views {

/* 0x424300 (cdecl, arguments x, y and index = the cell index of (x, y); the caller removes them; the count is returned in eax).
 * A neighbour counts when it is inside the grid and its kind is 0 or in 0x60 to 0x63. */
int32_t CountMatchingNeighbours(int32_t x, int32_t y, int32_t index);

/* 0x424300 hook entry of CountMatchingNeighbours */
int32_t S4R_CountMatchingNeighbours(int32_t x, int32_t y, int32_t index);

} // namespace views
} // namespace editor

#endif
