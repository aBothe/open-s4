/*
 * Draw.cpp - the landscape draw function of GfxEngine.dll (original entry 0x18C230F0, cdecl, two stack arguments, returns
 * bool in al), hooked in GfxEngineHooks.cpp. Its parts:
 *   Draw::Prologue    0x18C230F0..0x18C231A5   globals copy, float constant, device gate
 *   Draw::SetupView   0x18C231A5..0x18C234EE   view math, dirty rectangles, the self-blit of the landscape surface
 *   Draw::Run         the whole function: the two above, the surface call (0x18C23529..0x18C2354B, non-Direct3D path
 *                     only) and the body (Body.hpp)
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/ViewFrame.hpp"
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/Draw.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* thiscall, no stack arguments, HRESULT in eax: the surface wrapper's slot 2 (0x18C04EC0, calls IsLost) */
typedef uint32_t(CC_THISCALL *SurfaceRetFn)(GfxSurface *self);

/* thiscall with five stack arguments, callee cleans (ret 0x14): the surface wrapper's Blt, slot 5 (0x18C04B60) */
typedef uint32_t(CC_THISCALL *SurfaceBltFn)(GfxSurface *self, void *dst, GfxSurface *src, void *srcRect, uint32_t flags, void *fx);

/* the error the D3D path treats as "skip the landscape" (the value of the original's cmp at 0x18C2319A) */
constexpr uint32_t kLandscapeSkipHr = 0x887601C2u;

/* arithmetic right shift by 16 of the low 32 bits of an imul, as the original's imul/sar pairs */
inline int32_t Sar16(int32_t v) { return v >> 16; }
inline int32_t Abs32(int32_t v) { return v < 0 ? (int32_t)(0u - (uint32_t)v) : v; }

inline int32_t &Global32(uintptr_t addr) { return GAME_VAR(int32_t, addr); }

/* thiscall, three stack arguments, callee cleans; the landscape surface wrapper's slot 7 (+0x1C), called at 0x18C23546 */
typedef uint32_t(CC_THISCALL *SurfaceCall3Fn)(GfxSurface *self, void *a1, void *a2, uint32_t a3);

} // namespace

/*
 * The prologue of 0x18C230F0. Returns false when the function returns false at once; returns true when it returns
 * true at once (enterBody false), or when the body must run (enterBody true).
 */
bool Draw::Prologue(bool &enterBody)
{
    enterBody = false;

    /* 0x18C230F6..0x18C23101 */
    MapStride() = LayerMapSize();
    DrawOk() = 1;
    if (LayerCells() == 0)
        return true; /* 0x18C2311B: mov al,1; ret */

    /* 0x18C23128..0x18C2313B: the float constant is 1/512 (bit 2 set) or 1/256 */
    uint8_t mode = GAME_VAR(uint8_t, 0x18C38FCC);
    GAME_VAR(uint32_t, 0x18C3A514) = (mode & 4) ? 0x3B000000u : 0x3B800000u;

    GfxDevice *device = GfxDevice::Current();

    if (mode & 1) {
        /* 0x18C23177..0x18C2319F: Direct3D path */
        if (device == NULL || device->initFlag6F5 == 0)
            return false; /* 0x18C2355B */
        GfxSurface *landscapeSurface = device->landscapeSurface;
        uint32_t hr = ((SurfaceRetFn)VTableOf(landscapeSurface)[8 / 4])(landscapeSurface);
        if (hr == kLandscapeSkipHr)
            return false; /* 0x18C2355B */
    } else {
        /* 0x18C2314E..0x18C2316A: software path */
        GAME_VAR(uint32_t, 0x18C3A514) = 0;
        if (device == NULL || device->initFlag6F4 == 0)
            return false; /* 0x18C2316A: pops, xor al,al */
    }

    /* 0x18C231A5: the body starts here */
    enterBody = true;
    return true;
}

/*
 * Batch 2: the view setup, 0x18C231A5..0x18C234EE. arg2 is the original's [esp+0x108].
 * Returns kViewReturnTrue when the original returns 1 at 0x18C23490; kViewDispatch when it falls
 * through to the dispatch at 0x18C234EE (the Direct3D path at 0x18C23620 or the software draw at 0x18C23529).
 */
int Draw::SetupView(uint32_t arg2, ViewFrame &f)
{
    /* 0x18C231A5..0x18C231F6: the view scale and the y/x offsets */
    uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
    int32_t H = RenderConfig().width - Global32(0x18C39028);   /* ebp: clip height minus view y */
    int32_t W = Global32(0x18C38FF8);                          /* ebx: the viewport width */
    VertexEnd() = *(uint32_t *)device;      /* the first dword of the device object */

    f.scaleX = (int32_t)((((uint32_t)H << 14) + (uint32_t)W) << 2) / W;   /* idiv: cdq, idiv ebx */
    int32_t offX = Global32(0x18C38FFC);                       /* esi = ecx */
    int32_t offY = (int32_t)((uint32_t)Global32(0x18C39020) << 16) + offX;   /* edi */
    f.offsetY = (int32_t)(0u - (uint32_t)offY);
    f.offsetX = offX;
    f.width = W;

    /* 0x18C23201..0x18C2322E: the column argument and the row range */
    int32_t quot = ((int32_t)((uint32_t)RenderConfig().height << 16) + offX) / offX;   /* eax */
    int32_t arg = (int32_t)arg2;
    int32_t rowsEnd = quot + arg + 2;                          /* ecx */
    f.colStart = -(W / 2);
    f.rowStart = W / 2;
    int32_t stride = MapStride();

    /* 0x18C23241..0x18C23266: the row end is pulled back by one fifth of a table byte when it is inside the stride */
    if (rowsEnd + 3 < stride && rowsEnd > 0) {
        int64_t p = (int64_t)0x66666667 * (int64_t)GAME_VAR(uint8_t, 0x18C76793 + rowsEnd);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        rowsEnd += hi;
    }
    f.rowsEnd = rowsEnd;

    /* 0x18C2326D..0x18C23285: the rectangles start at -1; the flag 0x18C3906B selects the full redraw */
    int32_t dstLeft = -1, dstTop = -1, dstRight = -1, dstBottom = -1;
    bool full = LayerFullRedraw() != 0;
    uint8_t flag2f = 0;

    if (full) {
        /* 0x18C2328E..0x18C232C8: full redraw, the saved origins are reset */
        GAME_VAR(int32_t, 0x18CA07EC) = Global32(0x18C39014);
        GAME_VAR(int32_t, 0x18CA08C4) = Global32(0x18C39018);
        GAME_VAR(int32_t, 0x18C76B90) = Global32(0x18C3901C);
        GAME_VAR(int32_t, 0x18C7678C) = Global32(0x18C39020);
        GAME_VAR(int32_t, 0x18CA08C0) = 0;
        GAME_VAR(int32_t, 0x18CA07FC) = 0;
    } else {
        /* 0x18C232CD..0x18C23392: the scrolled origin and the dirty extent in x and y */
        int32_t v14 = Global32(0x18C39014);
        int32_t v3901C = Global32(0x18C3901C);
        int32_t ecxX = Sar16(Imul(v14 - Global32(0x18C76780), W)) - Global32(0x18CA11C8) + v3901C;
        int32_t eaxY = Sar16(Imul(v14 - Global32(0x18CA07EC), W)) - Global32(0x18C76B90) + v3901C;
        int32_t v18 = Global32(0x18C39018);
        int32_t rowsMul = f.rowStart;
        int32_t edx = Sar16(Imul(v18 - Global32(0x18CA08C4), rowsMul)) - Global32(0x18C7678C) + Global32(0x18C39020);
        int32_t esi = Sar16(Imul(v18 - Global32(0x18C7677C), rowsMul)) - Global32(0x18C983E0) + Global32(0x18C39020);

        int32_t c08c0 = Global32(0x18CA08C0);
        if (c08c0 + ecxX != eaxY)
            ecxX = eaxY - c08c0;
        int32_t f07fc = Global32(0x18CA07FC);
        if (f07fc + esi != edx)
            esi = edx - f07fc;
        GAME_VAR(int32_t, 0x18CA07FC) = f07fc + esi;
        GAME_VAR(int32_t, 0x18CA08C0) = c08c0 + ecxX;

        /* 0x18C23388..0x18C233AA: a step of a full view size sets the full-redraw flag */
        int32_t absX = Abs32(ecxX);
        if (absX >= H)
            LayerFullRedraw() = 1;
        int32_t fullW = RenderConfig().width;
        int32_t absY = Abs32(esi);
        if (absY >= fullW)
            LayerFullRedraw() = 1;

        /* 0x18C233B1..0x18C233FC: the x extent of the source and the destination */
        int32_t srcLeft, srcRight, dstRightX;
        if (ecxX < 0) {
            srcLeft = 0;
            srcRight = ecxX + fullW;
            dstLeft = absX;
            dstRightX = fullW;
        } else if (ecxX > 0) {
            dstLeft = 0;
            srcLeft = absX;
            srcRight = fullW;
            dstRightX = fullW - ecxX;
        } else {
            srcLeft = 0;
            srcRight = fullW;
            dstLeft = 0;
            dstRightX = fullW;
        }
        f.src[0] = srcLeft;
        f.src[2] = srcRight;
        dstRight = dstRightX;

        /* 0x18C233FC..0x18C2345A: the y extent of the source and the destination */
        int32_t screenH = RenderConfig().height;
        int32_t dstY;
        if (esi < 0) {
            f.src[1] = 0;
            f.src[3] = esi + screenH;
            dstTop = absY;
            dstY = screenH;
        } else if (esi > 0) {
            f.src[1] = absY;
            dstTop = 0;
            f.src[3] = screenH;
            dstY = screenH - esi;
        } else {
            f.src[1] = 0;
            f.src[3] = screenH;
            dstTop = 0;
            dstY = screenH;
        }
        dstBottom = dstY;

        /* 0x18C2345C..0x18C23483: the rectangles are empty (nothing to blit) when the view did not move */
        flag2f = (dstLeft == 0 && dstRight == fullW) ? 1 : 0;
        bool al = (dstTop == 0 && dstBottom == screenH);
        if (flag2f && al)
            return kViewReturnTrue;

        /* 0x18C2349D..0x18C234EA: the self-blit moves the valid part of the previous frame */
        if (LayerFullRedraw() == 0) {
            GfxSurface *surface = GfxDevice::Current()->landscapeSurface;
            f.dst[0] = dstLeft;
            f.dst[1] = dstTop;
            f.dst[2] = dstRight;
            f.dst[3] = dstBottom;
            uint32_t hr = ((SurfaceBltFn)VTableOf(surface)[0x14 / 4])(surface, f.dst, surface, f.src, 0, NULL);
            if (hr != 0) {
                ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A5EC)));
                dstLeft = dstTop = dstRight = dstBottom = -1;
            }
        }
    }

    /* the rectangles, as the original leaves them for the body and the error path (0x18C234D7..0x18C234E6) */
    f.dst[0] = dstLeft;
    f.dst[1] = dstTop;
    f.dst[2] = dstRight;
    f.dst[3] = dstBottom;

    /* 0x18C234EE..0x18C23515: the state of this frame, saved for the next one */
    GAME_VAR(int32_t, 0x18C7677C) = Global32(0x18C39018);
    GAME_VAR(int32_t, 0x18C76780) = Global32(0x18C39014);
    GAME_VAR(int32_t, 0x18CA11C8) = Global32(0x18C3901C);
    GAME_VAR(int32_t, 0x18C983E0) = Global32(0x18C39020);

    /* the dispatch at 0x18C2351B (0x18C38FCC bit 0 picks the Direct3D draw) */
    f.flag2f = flag2f;
    return kViewDispatch;
}

/* 0x18C230F0 (rebuilt as a whole). arg1 is [P+0x104], arg2 is [P+0x108] */
bool Draw::Run(uint32_t arg1, uint32_t arg2)
{
    /* 0x18C230F0..0x18C231A5: the prologue; a false or early true returns the value of the original */
    bool enterBody = false;
    bool early = Prologue(enterBody);
    if (!enterBody)
        return early;

    /* 0x18C231A5..0x18C234EE: the view setup, which ends at the dispatch */
    ViewFrame f = {};
    if (SetupView(arg2, f) == kViewReturnTrue)
        return true;                                       /* 0x18C23490: mov al,1 */

    Body draw;
    draw.State().Load(f, arg1, arg2, LayerCells());

    /* 0x18C2351B: bit 0 of the mode byte picks the Direct3D entry of the body (0x18C23620) */
    if ((LandscapeHwBit()) != 0)
        return draw.Run(0x18C23620u);

    /* 0x18C23529..0x18C2354B: the non-Direct3D path calls the landscape surface (slot 7, +0x1C) with the out-pointers
     * [P+0xFC] and [P+0xF0] and the flag 1. Pushes: 1, &[P+0xF0], &[P+0xFC] (the last one is the first argument). */
    GfxSurface *surface = GfxDevice::Current()->landscapeSurface;
    uint32_t *S = draw.State().S;
    uint32_t hr = ((SurfaceCall3Fn)VTableOf(surface)[0x1C / 4])(surface, &S[0xFC / 4], &S[0xF0 / 4], 1u);
    if (hr != 0) {
        ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A5C0)));   /* 0x18C2354D */
        return false;                                       /* 0x18C2355B */
    }

    /* 0x18C23568: the body, the non-Direct3D entry (the grid setter first) */
    return draw.Run(0x18C23568u);
}

} // namespace engine::gfxengine::landscape
