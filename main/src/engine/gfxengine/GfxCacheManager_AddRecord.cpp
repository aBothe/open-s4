/*
 * GfxCacheManager_AddRecord.cpp - 0x18C03DF0, GfxCacheManager::AddRecord (thiscall, ret 0x1C, seven arguments).
 *
 * Builds the quad of one record in the vertex buffer at 0x18C3B798 (six vertices: two triangles) and, when `fraction`
 * is not 0, a strip of triangles below it (3 * (W / 12) vertices), then draws them with DrawPrimitive(TRIANGLELIST,
 * FVF 0x1C4). Only the fields the original writes are stored (x, y, diffuse, tu, tv); z, rhw and specular keep their
 * old contents, as in the original.
 */
#include "s4.h"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/directx/IDirect3DDevice7.hpp"

namespace engine::gfxengine {

namespace {

/* a vertex of DrawPrimitive with FVF 0x1C4 (the layout of landscape's Vertex) */
struct TLVertex {
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float tu, tv;
};
static_assert(sizeof(TLVertex) == 0x20, "TLVertex");

constexpr uint32_t kPrimitiveTriangleList = 4;  /* D3DPT_TRIANGLELIST */
constexpr uint32_t kFvfTlVertex = 0x1C4;        /* XYZRHW | DIFFUSE | SPECULAR | TEX1 */
constexpr uint32_t kFractionNone = 0xFF;        /* the fraction that returns 0 (checked after the device calls) */
constexpr uint32_t kPreludeVertices = 6;        /* the quad: two triangles before the strip */
constexpr int32_t kStripCap = 6;                /* the strip offset m is at most 6 */
constexpr uint8_t kFlagScaleMask = 0x07;        /* flagD bits 0-2: the sizes are halved */

union FloatBits {
    float f;
    uint32_t u;
};

inline float FloatFromBits(uint32_t bits)
{
    FloatBits c;
    c.u = bits;
    return c.f;
}

/* the vertex buffer of DrawPrimitive (0x18C3B798) */
inline TLVertex *VertexBuffer() { return &GAME_VAR(TLVertex, 0x18C3B798); }

/* the triangle scale as a float (its bits are at 0x18C407A0) */
inline float TriangleScaleCopy() { return FloatFromBits(CameraViewState::TriangleScaleCopy()); }

inline void SetVertex(TLVertex &v, float x, float y, uint32_t color, float tu, float tv)
{
    v.x = x;
    v.y = y;
    v.diffuse = color;
    v.tu = tu;
    v.tv = tv;
}

} /* namespace */

uint32_t GfxCacheManager::AddRecord(int32_t index, float x, float y, uint32_t color, uint8_t flagD, uint32_t fraction,
                                    uint8_t inset)
{
    if (static_cast<int32_t>(keyCount) <= 0)
        return 0;

    /* device slot 0x8C: IDirect3DDevice7::SetTexture(stage 0, surface4); the result is not used */
    reinterpret_cast<engine::directx::IDirect3DDevice7 *>(device)->SetTexture(0, surface4);
    if (surface4Locked != 0)
        UnlockSurface4();

    if (fraction == kFractionNone)
        return 0;

    /* the inner texels of the entry: its first texel is x0 + 1 and its last is x1 - 2 (the rectangle has 1 texel border) */
    const Rect16 &rect = rects[index];
    const int32_t left = static_cast<int32_t>(rect.x0) + 1;   /* ixL, edi */
    int32_t top = static_cast<int32_t>(rect.y0) + 1;          /* iyT, ecx: moved down by f below */
    int32_t width = static_cast<int32_t>(rect.x1) - left - 1; /* W = x1 - x0 - 2, ebx */
    int32_t height = static_cast<int32_t>(rect.y1) - top - 1; /* H = y1 - y0 - 2, esi */

    const float scale = TriangleScaleCopy();
    float wv;   /* the width on the screen */
    float hv;   /* the height on the screen */
    if (inset == 0) {
        wv = static_cast<float>(width) * scale;
        hv = static_cast<float>(height) * scale;
    } else {
        /* the inset form: no scale, and both sizes and the texel counts shrink by one */
        const float limit = GfxRecordTable::PictureSizeLimit();
        wv = static_cast<float>(width) - limit;
        hv = static_cast<float>(height) - limit;
        width -= 1;
        height -= 1;
    }
    if ((flagD & kFlagScaleMask) != 0) {
        wv *= HalfConstant();
        hv *= HalfConstant();
    }

    /* the fraction splits the height: f rows (8.8 fixed point, truncated) move the top down */
    float p = y;        /* the top offset before the origin (arg3) */
    float q = hv;       /* the height */
    int32_t rest = height;
    int32_t f = 0;      /* ebp */
    if (fraction != 0) {
        f = static_cast<int32_t>(static_cast<uint32_t>(height) * fraction) / 256;
        const float shift = static_cast<float>(f) * scale;
        p = shift + y;
        q = hv - shift;
        top += f;
        rest = height - f;
    }

    /* the origin of the screen: the two ints of GfxViewState (0x18C408F4 and 0x18C408F8) */
    const float xs = static_cast<float>(GfxViewState::Pair408F4X()) + x;
    const float ps = static_cast<float>(GfxViewState::Pair408F8Y()) + p;
    const float x1 = xs + wv;
    const float yb = q + ps;

    const float *coords = Coordinates();
    const int32_t texR = left + width;   /* the last texel of the entry, x1 - 1 (or x1 - 2 inset) */
    const int32_t texB = rest + top;     /* the bottom texel row */
    const float uL = coords[left];
    const float uR = coords[texR];
    const float vT = coords[top];
    const float vB = coords[texB];

    /* the quad: vertices 0-5 */
    TLVertex *vb = VertexBuffer();
    SetVertex(vb[0], xs, ps, color, uL, vT);
    SetVertex(vb[1], x1, yb, color, uR, vB);
    SetVertex(vb[2], xs, yb, color, uL, vB);
    SetVertex(vb[3], xs, ps, color, uL, vT);
    SetVertex(vb[4], x1, ps, color, uR, vT);
    SetVertex(vb[5], x1, yb, color, uR, vB);

    uint32_t vertexCount = kPreludeVertices;
    if (fraction != 0) {
        /* signed W / 12 (the magic 0x2AAAAAAB with a shift of 1): the strip has t triangles; the count is 3t (the sum with 6 is taken as uint32) */
        const int32_t t = width / 12;
        vertexCount = static_cast<uint32_t>(3 * t) + kPreludeVertices;
        if (t >= 1) {
            const int32_t m = (f < kStripCap) ? f : kStripCap;
            const float mc = static_cast<float>(m) * scale;   /* m * scale */
            const float kc = scale * ScreenRowFactor();       /* the x step of the strip */
            const float gap = kc * HalfConstant();            /* the x of the middle vertex after the step */
            const float pm = ps - mc;                         /* the y of the middle vertex */
            const float vM = coords[top - m];

            float xcur = xs;
            for (int32_t k = 0; k < t; ++k) {
                TLVertex *b = vb + kPreludeVertices + 3 * k;   /* vertices 6 + 3k, 7 + 3k, 8 + 3k */
                const float *u = coords + left + 12 * k;       /* each triangle spans the next 12 texels */
                SetVertex(b[0], xcur, ps, color, u[0], vT);
                SetVertex(b[1], xcur + gap, pm, color, u[6], vM);
                SetVertex(b[2], xcur + kc, ps, color, u[12], vT);
                xcur = xcur + kc;
            }
        }
    }

    /* device slot 0x64: IDirect3DDevice7::DrawPrimitive(TRIANGLELIST, 0x1C4, vertices, count, 0) */
    return static_cast<uint32_t>(reinterpret_cast<engine::directx::IDirect3DDevice7 *>(device)->DrawPrimitive(
        kPrimitiveTriangleList, kFvfTlVertex, vb, vertexCount, 0u));
}

uint32_t CC_THISCALL S4R_GfxCacheManager_AddRecord(GfxCacheManager *self, int32_t index, float x, float y, uint32_t color,
                                                   uint8_t flagD, uint32_t fraction, uint8_t inset)
{
    return self->AddRecord(index, x, y, color, flagD, fraction, inset);
}

} // namespace engine::gfxengine
