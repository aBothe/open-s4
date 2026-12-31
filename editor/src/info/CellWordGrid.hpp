/* CellWordGrid.hpp - a square grid of the editor (guess from 0x425020 and 0x425080): width at +0, count at +4, a word
 * per cell at +8 (0x0F0F = not yet filled), a byte per cell at +0x0C. Only the release of the word array is ported here;
 * the fill (0x425020, 0x425080) is not. */
#ifndef EDITOR_INFO_CELLWORDGRID_HPP
#define EDITOR_INFO_CELLWORDGRID_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace info {

class CellWordGrid {
public:
    /* 0x425000 (thiscall, no arguments; ret): frees the word array at +8 (cdecl 0x44452E) and clears the pointer. */
    void ReleaseCellWords();
};

/* 0x425000 (thiscall, no arguments; ret): hook entry of CellWordGrid::ReleaseCellWords. */
void CC_THISCALL S4R_CellWordGrid_ReleaseCellWords(CellWordGrid *self);

} // namespace info
} // namespace editor

#endif
