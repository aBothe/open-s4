/* ViewStepPath.hpp - the step path between two map points (guess: the walk of a line on the map, recorded as (dx, dy) byte
 * pairs). It has no object: the pairs go to the editor's buffer at 0x48DB78 (StepPathBuffer). */
#ifndef S4E_VIEWS_VIEWSTEPPATH_HPP
#define S4E_VIEWS_VIEWSTEPPATH_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

/* 0x4265F0 (cdecl, four stack arguments: start x, start y, end x, end y; ret; returns eax). Writes the path as (dx, dy) byte
 * pairs from the buffer start and a (0, 0) terminator, and returns the address of the terminator. When the start and the end
 * are 300 or more apart in x (or in y), it writes only the terminator at the buffer start and returns that distance instead. */
uintptr_t CC_CDECL TraceStepPath(int32_t startX, int32_t startY, int32_t endX, int32_t endY);

} // namespace views
} // namespace editor

#endif
