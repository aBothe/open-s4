/*
 * VertexBuffer.cpp - the landscape vertex buffer of the device, 0x18C2BA60 (VertexBuffer::Allocate). The original frees
 * the previous buffers, takes count vertices of 32 bytes from GfxNew (z = 0.9, rhw = 0.5 on each), sets the cursor limit
 * to the buffer plus 0x1E00, and in software mode allocates the luminance tables (0x16800 bytes, the pointer aligned up
 * to 2 KiB: TextureBatch::Bind addresses them as base + slot << 11).
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/VertexBuffer.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* a vertex of the landscape batch (FVF 0x1C4, as in TextureBatch.cpp) */
struct Vertex {
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float u, v;
};
static_assert(sizeof(Vertex) == 0x20, "Vertex");

/* 0x18CA11DC: the cursor limit of the batch, the vertex buffer plus 0x1E00 (compared with the cursor in
 * Body_EmitSecondTriangle.cpp) */
inline uint32_t &VertexCursorLimit() { return GAME_VAR(uint32_t, 0x18CA11DC); }
/* 0x18CA11E8: the luminance tables as GfxNew returned them (the pointer that is freed) */
inline uint32_t &LuminanceAllocation() { return GAME_VAR(uint32_t, 0x18CA11E8); }
/* 0x18CA11EC: the luminance tables, 2 KiB aligned (TextureBatch.cpp Bind: base + (slot << 11)) */
inline uint32_t &LuminanceTables() { return GAME_VAR(uint32_t, 0x18CA11EC); }

inline void *Pointer(uint32_t address) { return reinterpret_cast<void *>(static_cast<uintptr_t>(address)); }

/* BBSupportTracePrintF(level 0, fmt): the original pushes 0 (GFX_TRACE uses level 1) */
void TraceLevel0(uint32_t fmtAddress)
{
    ((engine::gfxengine::GfxTraceFn)IAT_PTR(0x18C31000))(0, reinterpret_cast<const char *>(static_cast<uintptr_t>(fmtAddress)));
}

} // namespace

bool VertexBuffer::Allocate(uint32_t *bufferSlot, int32_t count)
{
    /* the previous allocation goes first; the luminance tables go with it, and only when there was a vertex buffer */
    if (*bufferSlot != 0) {
        GfxDelete(Pointer(*bufferSlot));
        *bufferSlot = 0;
        const uint32_t oldLuminance = LuminanceAllocation();
        VertexCursorLimit() = 0;
        VertexEnd() = 0;
        if (oldLuminance != 0) {
            GfxDelete(Pointer(oldLuminance));
            LuminanceAllocation() = 0;
            LuminanceTables() = 0;
        }
    }

    /* count vertices of 32 bytes (the original shifts the unsigned count left by 5 before the call) */
    void *buffer = GfxNew(static_cast<uint32_t>(count) << 5);
    *bufferSlot = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(buffer));
    if (buffer == nullptr) {
        TraceLevel0(0x18C3A604u);  /* "GFX ENGINE: Not enough memory to allocate vertices" */
        return false;
    }

    /* the new vertices: z = 0.9 (bits 0x3F666666) and rhw = 0.5 (bits 0x3F000000); nothing when count <= 0 (signed) */
    if (count > 0) {
        Vertex *vertex = static_cast<Vertex *>(Pointer(*bufferSlot));
        for (int32_t i = 0; i < count; i++) {
            vertex[i].z = 0.9f;
            vertex[i].rhw = 0.5f;
        }
    }

    /* the cursor limit (the buffer is never null here, the check above returned already) */
    VertexCursorLimit() = *bufferSlot + 0x1E00u;

    /* software mode only: bit 0 of the render configuration set (LandscapeHwBit) skips the luminance tables */
    if (LandscapeHwBit() == 0) {
        void *luminance = GfxNew(0x16800u);
        LuminanceAllocation() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(luminance));
        if (luminance == nullptr) {
            TraceLevel0(0x18C3A638u);  /* "GFX ENGINE: Not enough memory to allocate luminance tables!" */
            LuminanceTables() = 0;
            return false;
        }
        LuminanceTables() = (LuminanceAllocation() + 0x7FFu) & 0xFFFFF800u;
    }

    return true;
}

} // namespace engine::gfxengine::landscape
