/*
 * GfxSurfaceFactory.hpp - GfxSurfaceFactory: 0x18C04390 (rebuilt), which makes a surface wrapper.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACEFACTORY_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACEFACTORY_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

class GfxSurfaceFactory {
public:
    /* operator new(0x10), then the constructor 0x18C049A0 (isNT4) or 0x18C04420; NULL without memory */
    static GfxSurface *Create(bool isNT4);
};

/* hook entry of 0x18C04390 (cdecl; only the low byte of the argument is read) */
GfxSurface *CC_CDECL S4R_GfxSurfaceFactory_Create(uint8_t isNT4);

} // namespace engine::gfxengine

#endif
