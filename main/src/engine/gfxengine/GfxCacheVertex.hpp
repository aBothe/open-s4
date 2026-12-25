/* GfxCacheVertex.hpp - a vertex of the cache manager's DrawPrimitive, FVF 0x1C4 (XYZRHW | DIFFUSE | SPECULAR | TEX1) */
#ifndef S4R_ENGINE_GFXENGINE_GFXCACHEVERTEX_HPP
#define S4R_ENGINE_GFXENGINE_GFXCACHEVERTEX_HPP

#include <stdint.h>

namespace engine::gfxengine {

struct GfxCacheVertex {
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float tu, tv;
};
static_assert(sizeof(GfxCacheVertex) == 0x20, "GfxCacheVertex");

} // namespace engine::gfxengine

#endif
