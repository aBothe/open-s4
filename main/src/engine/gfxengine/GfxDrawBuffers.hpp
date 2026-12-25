/*
 * GfxDrawBuffers.hpp - GfxDrawBuffers: the globals of the draw buffers that the device destructor releases.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDRAWBUFFERS_HPP
#define S4R_ENGINE_GFXENGINE_GFXDRAWBUFFERS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxDrawBuffers {
    static constexpr int kTextureCount = 44;

    /* kTextureCount dwords that belong to the landscape textures of the device (cleared with them) */
    static uint32_t *TextureTable() { return &GAME_VAR(uint32_t, GFX_ADDR(S4R_texturePages)); }
    /* 0x18CA11D8, the end of the vertex batch, is landscape::VertexEnd() */
    static uint32_t &VertexCursorLimit() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_landscapeState) + 0x14)); }
    static void *&Unknown11E4() { return GAME_VAR(void *, (GFX_ADDR(S4R_landscapeState) + 0x1C)); }           /* a heap block */
    /* the same dword as a word: the texel table of the software page copy */
    static uint32_t &Unknown11E4Word() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_landscapeState) + 0x1C)); }
    static void *&LuminanceAllocation() { return GAME_VAR(void *, (GFX_ADDR(S4R_landscapeState) + 0x20)); }
    static uint32_t &LuminanceTables() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_landscapeState) + 0x24)); }
};

} // namespace engine::gfxengine

#endif
