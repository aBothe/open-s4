/*
 * GfxSurfaceFactory.cpp - 0x18C04390 (rebuilt). The original has a C++ EH frame that frees the block when the
 * constructor throws; it is not reproduced.
 */
#include "s4.h"
#include "engine/gfxengine/GfxSurfaceFactory.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"

namespace engine::gfxengine {

GfxSurface *GfxSurfaceFactory::Create(bool isNT4)
{
    void *block = GfxRuntime::New(0x10);
    if (block == NULL)
        return NULL;
    const uint32_t ctor = isNT4 ? 0x18C049A0 : 0x18C04420;
    return ((GfxSurface *(CC_THISCALL *)(void *))ctor)(block);
}

GfxSurface *CC_CDECL S4R_GfxSurfaceFactory_Create(uint8_t isNT4)
{
    return GfxSurfaceFactory::Create(isNT4 != 0);
}

} // namespace engine::gfxengine
