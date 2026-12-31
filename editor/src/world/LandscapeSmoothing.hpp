/* LandscapeSmoothing.hpp - after a change of landscape types, retypes the cells around it until neighbouring types fit
 * each other. Static: the grids are globals. The class and function names are guesses. */
#ifndef S4E_WORLD_LANDSCAPESMOOTHING_HPP
#define S4E_WORLD_LANDSCAPESMOOTHING_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class LandscapeSmoothing {
public:
    /* 0x41E2E0 (cdecl, three arguments: x, y, a flag to set or null; ret; returns eax = 1 or 0): walks rings around the
     * cell while something changed or a ring holds cells marked 8. A cell whose type does not fit its neighbours gets the
     * type of ChooseType. Smoothing marks: 4 done, 8 changed by the tool, 2 height changed. The flag is set when the
     * height of a cell went to 0. Returns 0, with the stroke taken back, when a cell that must change cannot. */
    static int32_t CC_CDECL Spread(int32_t x, int32_t y, int32_t *heightLowered);

    /* 0x41E840 (cdecl, x, y, cell; ret; returns eax): the type that fits the six neighbours best, or -1. Candidates are
     * the types whose word lists contain every neighbour that may not change (mark 4 or 8). */
    static int32_t CC_CDECL ChooseType(int32_t x, int32_t y, int32_t cell);

    /* 0x41EEA0 (cdecl, x, y, cell, type; ret; returns eax = 1 or 0): whether the word list of the type contains the
     * types of all six neighbours (a neighbour outside the map counts as contained). */
    static int32_t CC_CDECL NeighboursFit(int32_t x, int32_t y, int32_t cell, int32_t type);
};

} // namespace world
} // namespace editor

#endif
