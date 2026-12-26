/*
 * TextureBatch.cpp - drawing the batch and switching its texture slot. The original has these steps inline, in
 * 0x18C278C0, 0x18C27AE0 and in the body of the landscape draw (0x18C24210..0x18C2456E, 0x18C24C47..0x18C24F71,
 * 0x18C25300..0x18C25387 and 0x18C254D6..0x18C25552).
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/Triangles.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* a vertex of DrawPrimitive with FVF 0x1C4 */
struct Vertex {
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float u, v;
};
static_assert(sizeof(Vertex) == 0x20, "Vertex");

/* slot 0x44 of a texture wrapper (thiscall, the surface) */
typedef void *(CC_THISCALL *GetTextureFn)(void *texture);

/* the renderer of the hardware path (device +0x14), as the draw's 32-bit value */
inline uint32_t Renderer(GfxDevice *device) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(device->landscapeRenderer)); }

void Bind(GfxDevice *device, int32_t slot)
{
    if (LandscapeHardwareActive()) {
        /* the texture wrappers are the pointers from device +0x48 */
        void *texture = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(device) + 0x48 + slot * 4);
        device->landscapeRenderer->SetTexture(reinterpret_cast<GetTextureFn>(VTableOf(texture)[0x44 / 4])(texture));
    } else {
        TexturePixels() = TexturePixelTable(static_cast<uint32_t>(slot));
        TemplateWord() = (static_cast<uint32_t>(slot) << 11) + GfxDrawBuffers::LuminanceTables();
    }
}

} // namespace

void TextureBatch::Flush(GfxDevice *device, bool addOrigin)
{
    const uint32_t start = device->vertices;
    if (!LandscapeHardwareActive()) {
        for (uint32_t triangle = start; triangle < VertexEnd(); triangle += 3 * sizeof(Vertex))
            SoftwareTriangle::Draw(triangle, triangle + 0x20u, triangle + 0x40u, TexturePixels(), 8u);
        return;
    }

    /* nothing to draw unless the batch holds at least one vertex */
    if (static_cast<int32_t>((VertexEnd() - start) & ~0x1Fu) <= 0)
        return;
    if (addOrigin && VerticesNeedOrigin() != 0 && start < VertexEnd()) {
        uint32_t triangle = start;
        do {
            Vertex *v = reinterpret_cast<Vertex *>(static_cast<uintptr_t>(triangle));
            for (unsigned i = 0; i < 3; i++) {
                v[i].x = v[i].x + static_cast<float>(GfxViewState::OriginX());
                v[i].y = v[i].y + static_cast<float>(GfxViewState::OriginY());
            }
            triangle += 3 * sizeof(Vertex);
        } while (triangle < VertexEnd());
    }

    const int32_t count = static_cast<int32_t>(VertexEnd() - start) >> 5;
    const uint32_t hr = DrawTriangles(Renderer(device), start, static_cast<uint32_t>(count));
    if (hr != 0) {
        ReportError(hr, "DrawPrimitive");
        DrawOk() = 0;
    }
}

void TextureBatch::Switch(GfxDevice *device, int32_t slot)
{
    if (slot == TextureSlot())
        return;
    Flush(device, true);
    VertexEnd() = device->vertices;
    TextureSlot() = slot;
    Bind(device, slot);
}

} // namespace engine::gfxengine::landscape
