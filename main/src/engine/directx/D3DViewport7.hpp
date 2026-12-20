/*
 * D3DViewport7.hpp - the D3DVIEWPORT7 structure passed to IDirect3DDevice7::SetViewport (Direct3D 7).
 *
 * Written for this repository from the documented field order; not copied from the DirectX SDK.
 * Size 24 bytes: four DWORDs (the viewport rectangle) and two floats (the depth range).
 */
#ifndef S4R_ENGINE_DIRECTX_D3DVIEWPORT7_HPP
#define S4R_ENGINE_DIRECTX_D3DVIEWPORT7_HPP

#include "msvc6.h"

namespace engine::directx {

struct D3DViewport7 {
    uint32_t x;       /* +0x00 */
    uint32_t y;       /* +0x04 */
    uint32_t width;   /* +0x08 */
    uint32_t height;  /* +0x0C */
    float minZ;       /* +0x10 */
    float maxZ;       /* +0x14 */
};

static_assert(sizeof(D3DViewport7) == 0x18, "D3DVIEWPORT7 is 24 bytes");

} // namespace engine::directx

#endif
