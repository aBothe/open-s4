/* WorldPendingObjects.hpp - 0x4203E0: releases the two objects of globals 0x48DAF4 and 0x48DAFC when their flag at +0xC
 * is set (guess: deferred releases). The class of the objects is not known; the release is their virtual slot 0.
 * A free function: no class owns the two globals yet. The caller at 0x40C465 ignores the result, so this is void. */
#ifndef S4E_WORLD_WORLDPENDINGOBJECTS_HPP
#define S4E_WORLD_WORLDPENDINGOBJECTS_HPP

#include "msvc6.h"

namespace editor {
namespace world {

/* 0x4203E0 (cdecl, no arguments; ret). */
void CC_CDECL S4R_ReleasePendingObjects();

} // namespace world
} // namespace editor

#endif
