/* HexSpiral.hpp - two iterators over the cells around a centre in the hexagon grid: 0x4286C0 goes outward ring by ring,
 * 0x428960 walks the rings up to growing radius the same way, but starts at another step. Both keep their state in
 * globals of S4Editor.exe and are free functions, as no object is passed. */
#ifndef S4E_VIEWS_HEXSPIRAL_HPP
#define S4E_VIEWS_HEXSPIRAL_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

/* 0x4286C0 (cdecl, three arguments; ret). A non-zero start radius restarts and gives (0, 0); 0 gives the next offset.
 * Returns eax: 1 on the step that enlarges the radius, else 0 (no caller reads it). */
int32_t CC_CDECL S4R_NextSpiralOffset(int32_t *x, int32_t *y, int32_t startRadius);
/* 0x428960 (cdecl, three arguments; ret), the second iterator with its own state */
void CC_CDECL S4R_NextRingOffset(int32_t *x, int32_t *y, int32_t startRadius);

} // namespace views
} // namespace editor

#endif
