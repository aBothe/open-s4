/*
 * LandscapeTriangles.hpp - the landscape draw's call of IDirect3DDevice7::DrawPrimitive (vtable slot 0x64).
 *
 * Every landscape site (GfxLandscapeRangeC1, GfxLandscapeRangeC3, GfxLandscapeTile278C0, GfxLandscapeTile27AE0) takes
 * the device from [GfxDevice + 0x14] and calls DrawPrimitive with TRIANGLELIST (4), FVF 0x1C4 (32-byte vertices), the
 * vertex pointer, the vertex count and flags 0. The original pushes the six arguments and does not pop them (stdcall).
 * The count is (end - start) >> 5 at the call site, so it is the number of vertices, not triangles.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPETRIANGLES_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPETRIANGLES_HPP

#include <stdint.h>

#include "engine/directx/IDirect3DDevice7.hpp"

namespace engine::gfxengine {

/* device, vertices and count are 32-bit addresses and counts of the original; the result is the HRESULT */
inline uint32_t DrawLandscapeTriangles(uint32_t device, uint32_t vertices, uint32_t count)
{
    return (uint32_t)reinterpret_cast<engine::directx::IDirect3DDevice7 *>(static_cast<uintptr_t>(device))
        ->DrawPrimitive(4u, 0x1c4u, reinterpret_cast<const void *>(static_cast<uintptr_t>(vertices)), count, 0u);
}

} // namespace engine::gfxengine

#endif
