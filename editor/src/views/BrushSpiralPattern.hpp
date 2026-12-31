/* BrushSpiralPattern.hpp - the (dx, dy) pattern of a brush of a given radius, written into the step path buffer (0x48DB78,
 * StepPathBuffer). It is the hex spiral of NextSpiralOffset: ring k has 6 * k cells, then the (0, 0) terminator. The
 * radius of the pattern in the buffer is cached (0x4596FC), so a call with the same radius does nothing unless forced. */
#ifndef S4E_VIEWS_BRUSHSPIRALPATTERN_HPP
#define S4E_VIEWS_BRUSHSPIRALPATTERN_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

class BrushSpiralPattern {
public:
    /* 0x426560 (cdecl, two arguments: the radius and the force flag, of which only the low byte counts; ret; no result).
     * Rebuilds the pattern when the radius differs from the cached one or the flag is nonzero. */
    static void Fill(int32_t radius, int32_t forceRebuild);
};

/* the hook entry of BrushSpiralPattern::Fill: cdecl, the same arguments, ret 0 */
void CC_CDECL S4R_BrushSpiralPattern_Fill(int32_t radius, int32_t forceRebuild);

} // namespace views
} // namespace editor

#endif
