/* ObjectInfoCallback.hpp - 0x41B470, the callback that MapGrids::Allocate gives to IGfxEngine::SetObjectLayerAccess: what
 * to draw for an id of the object layer. */
#ifndef S4E_WORLD_OBJECTINFOCALLBACK_HPP
#define S4E_WORLD_OBJECTINFOCALLBACK_HPP

#include <stdint.h>

#include "msvc6.h"
#include "world/GfxObjectInfo.hpp"

namespace editor {
namespace world {

/* 0x41B470 (fastcall: the id in ecx, a second argument in edx that is not read; ret; returns the info or null). The id's
 * bits 12 and up are the layer, bits 8 to 11 a player or phase, the low byte the kind (guess). */
GfxObjectInfo *CC_FASTCALL S4R_ObjectInfoOfId(uint32_t id, int32_t unused);

} // namespace world
} // namespace editor

#endif
