/* HillTool.hpp - the hill tool of the landscape: raises hills over a rectangle of the map (0x41FD30). Static: the grids are
 * globals (WorldMapGlobals.hpp). The name of the class is a guess from what the function does. */
#ifndef S4E_WORLD_HILLTOOL_HPP
#define S4E_WORLD_HILLTOOL_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

class HillTool {
public:
    /* 0x41FD30 (cdecl, four arguments: first x, first y, second x, second y; ret). A first x of -1 or a clear mode
     * flag (0x46C8F0) covers the whole map; otherwise the rectangle spans the two corners, clipped to the map. Returns 0
     * in eax, as the original leaves it from the last call of ObjectEntryLog::Reset. */
    static int32_t CC_CDECL ApplyInRectangle(int32_t firstX, int32_t firstY, int32_t secondX, int32_t secondY);
};

} // namespace world
} // namespace editor

#endif
