/* MapViewRedraw.hpp - 0x417BA0, the redraw of the map view at new scroll offsets. */
#ifndef EDITOR_TOOLS_MAPVIEWREDRAW_HPP
#define EDITOR_TOOLS_MAPVIEWREDRAW_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

class MapViewRedraw {
public:
    /* 0x417BA0 (cdecl: the two scroll offsets; ret; returns al; the callers push a third value that is not read): sets
     * the offsets and the mini map of the engine and renders one frame. True without doing anything when the engine is
     * switched off (0x46CE5E), false when there is no map or engine. */
    static bool CC_CDECL Redraw(int32_t offsetX, int32_t offsetY);
};

} // namespace tools
} // namespace editor

#endif
