/*
 * Triangles.hpp - the landscape draw's triangle call (0x1C4 vertices of 32 bytes, as a list).
 *
 * Every landscape site (EmitFirstTriangle, EmitSecondTriangle, TextureBatch) takes the renderer from [GfxDevice + 0x14]
 * and passes the vertex pointer and the vertex count. The count is (end - start) >> 5 at the call site, so it is the
 * number of vertices, not triangles.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_TRIANGLES_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_TRIANGLES_HPP

#include <stdint.h>

#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"

namespace engine::gfxengine::landscape {

/* renderer and vertices are 32-bit addresses of the original; 0 on success, else an error code for ReportError */
inline uint32_t DrawTriangles(uint32_t renderer, uint32_t vertices, uint32_t count)
{
    constexpr uint32_t kFailed = 0x80004005u; /* E_FAIL */
    auto *target = reinterpret_cast<opengl::TriangleRenderer *>(static_cast<uintptr_t>(renderer));
    return target->Draw(reinterpret_cast<const GfxCacheVertex *>(static_cast<uintptr_t>(vertices)), count) ? 0 : kFailed;
}

} // namespace engine::gfxengine::landscape

#endif
