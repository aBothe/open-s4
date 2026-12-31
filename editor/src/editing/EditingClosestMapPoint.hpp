/* EditingClosestMapPoint.hpp - 0x428BF0: asks the graphics engine for the map point closest to (x, y). No class of the
 * rebuild owns this call (it only passes the engine pointer of the global 0x46CE60 to GfxEngine.dll), so it is a free
 * function. The engine's GetClosestMapPoint is read from its IAT slot 0x4450A0 (as gfx/GfxManager.cpp does). */
#ifndef S4E_EDITING_EDITINGCLOSESTMAPPOINT_HPP
#define S4E_EDITING_EDITINGCLOSESTMAPPOINT_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x428BF0 (cdecl, four arguments: x, y, the out pointers for x and y; ret; returns eax). Without an engine (global
 * 0x46CE60 is 0) it returns 0 and writes nothing. When the engine reports -1 (no point), both outputs are set to -1. */
int32_t CC_CDECL S4R_ClosestGfxMapPoint(int32_t x, int32_t y, int32_t *outputX, int32_t *outputY);

} // namespace editing
} // namespace editor

#endif
