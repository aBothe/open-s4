/*
 * TextureBatch.cpp - drawing the batch and switching its texture slot. The original has these steps inline, in
 * 0x18C278C0, 0x18C27AE0 and in the body of the landscape draw (0x18C24210..0x18C2456E, 0x18C24C47..0x18C24F71,
 * 0x18C25300..0x18C25387 and 0x18C254D6..0x18C25552).
 */
#include "engine/directx/IDirect3DDevice7.hpp"
#include "engine/directx/IDirectDrawSurface7.hpp"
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

/* slot 0x44 of a texture wrapper (thiscall, the texture), slot 0x8C of the Direct3D device (SetTexture, stdcall) */
typedef uint32_t(CC_THISCALL *GetTextureFn)(void *texture);
typedef void(CC_STDCALL *SetTextureFn)(void *d3d, uint32_t stage, uint32_t texture);

/* the Direct3D device of the hardware path (device +0x14) */
inline uint32_t Direct3D(GfxDevice *device) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(device->surface14)); }

void Bind(GfxDevice *device, int32_t slot)
{
    if (LandscapeHwBit()) {
        /* the texture wrappers are the pointers from device +0x48 */
        void *texture = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(device) + 0x48 + slot * 4);
        void *d3d = reinterpret_cast<void *>(static_cast<uintptr_t>(Direct3D(device)));
        SetTextureFn setTexture = reinterpret_cast<SetTextureFn>(VTableOf(d3d)[0x8C / 4]);
        const uint32_t handle = reinterpret_cast<GetTextureFn>(VTableOf(texture)[0x44 / 4])(texture);
        setTexture(d3d, 0, handle);
    } else {
        TexturePixels() = GAME_VAR(uint32_t, 0x18CA0804u + static_cast<uint32_t>(slot) * 4u);
        TemplateWord() = (static_cast<uint32_t>(slot) << 11) + GfxDrawBuffers::LuminanceTables();
    }
}

/* Added by the rebuild, not in the original: with hardware landscape rendering, Windows' Direct3D 7 layer loses the
 * triangles of many early DrawPrimitive calls of a full draw (they return S_OK; the top of the view stays black). In
 * one capture the calls of up to 90 vertices before about call 235 were lost, those of 99 or more were drawn. Waiting
 * for the render target every kSyncInterval calls avoids the loss; 200 still worked, 240 did not. */
constexpr uint32_t kSyncInterval = 100;

/* returns when the device has drawn everything submitted so far: a lock of the render target waits for that */
void SyncRenderTarget(engine::directx::IDirect3DDevice7 *d3d)
{
    constexpr uint32_t kDescSize = 124;            /* sizeof(DDSURFACEDESC2) */
    constexpr uint32_t kLockWaitReadOnly = 0x11;   /* DDLOCK_WAIT | DDLOCK_READONLY */
    void *target = nullptr;
    if (d3d->GetRenderTarget(&target) != 0 || target == nullptr)
        return;
    auto *surface = static_cast<engine::directx::IDirectDrawSurface7 *>(target);
    uint32_t desc[kDescSize / 4] = {kDescSize};
    if (surface->vtable->Lock(surface, nullptr, desc, kLockWaitReadOnly, nullptr) == 0)
        surface->vtable->Unlock(surface, nullptr);
    surface->vtable->Release(surface);
}

void CountDrawCall(uint32_t d3d)
{
    static uint32_t calls = 0;
    if (++calls % kSyncInterval == 0)
        SyncRenderTarget(reinterpret_cast<engine::directx::IDirect3DDevice7 *>(static_cast<uintptr_t>(d3d)));
}

} // namespace

void TextureBatch::Flush(GfxDevice *device, bool addOrigin)
{
    const uint32_t start = device->vertices;
    if (!LandscapeHwBit()) {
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
    const uint32_t hr = DrawTriangles(Direct3D(device), start, static_cast<uint32_t>(count));
    if (hr != 0) {
        ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A558)));
        DrawOk() = 0;
    }
    CountDrawCall(Direct3D(device));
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
