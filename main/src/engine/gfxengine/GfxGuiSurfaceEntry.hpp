/*
 * GfxGuiSurfaceEntry.hpp - one slot of the GUI surface rectangle table (0x18C40A68, 20 bytes per slot): the rectangle
 * from the surface's description and the description's fifth dword (its flags). Nonzero low byte of the flags: the
 * surface is blitted with a colour key (0x18C08560).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGUISURFACEENTRY_HPP
#define S4R_ENGINE_GFXENGINE_GFXGUISURFACEENTRY_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxGuiSurfaceEntry {
    RECT rect;
    uint32_t flags;
};
static_assert(sizeof(GfxGuiSurfaceEntry) == 0x14, "GfxGuiSurfaceEntry");

} /* namespace engine::gfxengine */

#endif
