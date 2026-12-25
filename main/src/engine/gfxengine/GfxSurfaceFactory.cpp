/*
 * GfxSurfaceFactory.cpp - 0x18C04390 (rebuilt). The original has a C++ EH frame that frees the block when the
 * constructor throws; it is not reproduced.
 */
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxSurfaceFactory.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"

namespace engine::gfxengine {

GfxSurface *GfxSurfaceFactory::Create(bool isNT4)
{
    void *block = GfxRuntime::New(0x10);
    if (block == NULL)
        return NULL;
    GfxSurfaceNonNt4 *const surface = static_cast<GfxSurfaceNonNt4 *>(block);
    return reinterpret_cast<GfxSurface *>(isNT4 ? S4R_GfxSurfaceNonNt4_ConstructNt4(surface)
                                               : S4R_GfxSurfaceNonNt4_Construct(surface));
}

GfxSurface *CC_CDECL S4R_GfxSurfaceFactory_Create(uint8_t isNT4)
{
    return GfxSurfaceFactory::Create(isNT4 != 0);
}

} // namespace engine::gfxengine
