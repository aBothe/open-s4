/* ViewGlobals.hpp - the globals of S4Editor.exe that the view code of this folder uses. Each one is still the original's
 * variable, read through OriginalGlobal, until the code that owns it is ported. */
#ifndef S4E_VIEWS_VIEWGLOBALS_HPP
#define S4E_VIEWS_VIEWGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace views {

/* 0x48DB78: the buffer of the (dx, dy) byte pairs that TraceStepPath writes; the path starts at its first byte, and the
 * original keeps it between calls (ViewStepPath.cpp). */
inline uint8_t *StepPathBuffer() { return &OriginalGlobal<uint8_t>(0x48DB78); }

} // namespace views
} // namespace editor

#endif
