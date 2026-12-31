/*
 * GfxSurfaceDescPair.cpp - 0x18C03490 (rebuilt).
 */
#include <string.h>
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"

namespace engine::gfxengine {

GfxSurfaceDescPair *GfxSurfaceDescPair::Construct()
{
    memset(&desc7, 0, sizeof(desc7));
    memset(desc1, 0, sizeof(desc1));
    desc1[0] = 0x6C;
    desc7.formatSize = 0x20;
    desc1[0x48 / 4] = 0x20;
    desc7.size = 0x7C;
    return this;
}

GfxSurfaceDescPair *CC_THISCALL S4R_GfxSurfaceDescPair_Construct(GfxSurfaceDescPair *self)
{
    return self->Construct();
}

GfxSurfaceDescPair *CC_CDECL S4R_GfxSurfaceDescPair_ConstructStatic()
{
    return GfxSurfaceDescPair::StaticPair().Construct();
}

} // namespace engine::gfxengine
