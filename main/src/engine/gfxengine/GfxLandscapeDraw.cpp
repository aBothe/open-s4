/*
 * GfxLandscapeDraw.cpp - the landscape draw function of GfxEngine.dll (original entry 0x18C230F0, cdecl, returns bool in al).
 *
 * Batch 1: S4R_GfxLandscapePrologue, 0x18C230F0..0x18C231A5 (globals copy, float constant, device gate).
 * Batch 2: S4R_GfxLandscapeView, 0x18C231A5..0x18C234EE (view math, dirty rectangles, the self-blit of the landscape
 *          surface, and the state saved for the next frame). It stops at the dispatch at 0x18C234EE (the Direct3D or
 *          the software draw), which is batch 3.
 * Neither batch is hooked: the function is not complete, so it is not a rebuilt function yet.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeDrawFrame.hpp"

namespace engine::gfxengine {

namespace {

/* thiscall, no stack arguments, HRESULT in eax: the surface wrapper's slot 2 (0x18C04EC0, calls IsLost) */
typedef uint32_t(CC_THISCALL *SurfaceRetFn)(void *self);

/* thiscall with five stack arguments, callee cleans (ret 0x14): the surface wrapper's Blt, slot 5 (0x18C04B60) */
typedef uint32_t(CC_THISCALL *SurfaceBltFn)(void *self, void *dst, void *src, void *srcRect, uint32_t flags, void *fx);

inline void **VTableOf(void *obj) { return *(void ***)obj; }

/* the error the D3D path treats as "skip the landscape" (the value of the original's cmp at 0x18C2319A) */
constexpr uint32_t kLandscapeSkipHr = 0x887601C2u;

/* arithmetic right shift by 16 of the low 32 bits of an imul, as the original's imul/sar pairs */
inline int32_t Sar16(int32_t v) { return v >> 16; }
inline int32_t Imul(int32_t a, int32_t b) { return (int32_t)((uint32_t)a * (uint32_t)b); }
inline int32_t Abs32(int32_t v) { return v < 0 ? (int32_t)(0u - (uint32_t)v) : v; }

inline int32_t &Global32(uintptr_t addr) { return GAME_VAR(int32_t, addr); }

} // namespace

/*
 * The prologue of 0x18C230F0. Returns false when the function returns false at once; returns true when it returns
 * true at once (enterBody false), or when the body must run (enterBody true).
 */
bool S4R_GfxLandscapePrologue(bool &enterBody)
{
    enterBody = false;

    /* 0x18C230F6..0x18C23101 */
    GAME_VAR(int32_t, 0x18CA07F8) = LayerMapSize();
    GAME_VAR(uint8_t, 0x18C3A504) = 1;
    if (LayerCells() == 0)
        return true; /* 0x18C2311B: mov al,1; ret */

    /* 0x18C23128..0x18C2313B: the float constant is 1/512 (bit 2 set) or 1/256 */
    uint8_t mode = GAME_VAR(uint8_t, 0x18C38FCC);
    GAME_VAR(uint32_t, 0x18C3A514) = (mode & 4) ? 0x3B000000u : 0x3B800000u;

    uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());

    if (mode & 1) {
        /* 0x18C23177..0x18C2319F: Direct3D path */
        if (device == NULL || device[0x6F5] == 0)
            return false; /* 0x18C2355B */
        void *landscapeSurface = *(void **)(device + 0x38);
        uint32_t hr = ((SurfaceRetFn)VTableOf(landscapeSurface)[8 / 4])(landscapeSurface);
        if (hr == kLandscapeSkipHr)
            return false; /* 0x18C2355B */
    } else {
        /* 0x18C2314E..0x18C2316A: software path */
        GAME_VAR(uint32_t, 0x18C3A514) = 0;
        if (device == NULL || device[0x6F4] == 0)
            return false; /* 0x18C2316A: pops, xor al,al */
    }

    /* 0x18C231A5: the body starts here */
    enterBody = true;
    return true;
}

/*
 * Batch 2: the view setup, 0x18C231A5..0x18C234EE. arg2 is the original's [esp+0x108].
 * Returns kLandscapeViewReturnTrue when the original returns 1 at 0x18C23490; kLandscapeViewDispatch when it falls
 * through to the dispatch at 0x18C234EE (the Direct3D path at 0x18C23620 or the software draw at 0x18C23529).
 */
constexpr int kLandscapeViewDispatch = 0;
constexpr int kLandscapeViewReturnTrue = 1;

int S4R_GfxLandscapeView(uint32_t arg2, LandscapeDrawFrame &f)
{
    /* 0x18C231A5..0x18C231F6: the view scale and the y/x offsets */
    uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
    int32_t H = RenderConfig().width - Global32(0x18C39028);   /* ebp: clip height minus view y */
    int32_t W = Global32(0x18C38FF8);                          /* ebx: the viewport width */
    GAME_VAR(uint32_t, 0x18CA11D8) = *(uint32_t *)device;      /* the first dword of the device object */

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
    f.colStart = -((W - arg) >> 1);
    f.rowStart = (W - arg) >> 1;
    int32_t stride = GAME_VAR(int32_t, 0x18CA07F8);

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
            return kLandscapeViewReturnTrue;

        /* 0x18C2349D..0x18C234EA: the self-blit moves the valid part of the previous frame */
        if (LayerFullRedraw() == 0) {
            void *device2 = *(void **)(reinterpret_cast<uint8_t *>(GfxDevice::Current()) + 0x38);
            f.dst[0] = dstLeft;
            f.dst[1] = dstTop;
            f.dst[2] = dstRight;
            f.dst[3] = dstBottom;
            uint32_t hr = ((SurfaceBltFn)VTableOf(device2)[0x14 / 4])(device2, f.dst, device2, f.src, 0, NULL);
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

    /* the dispatch at 0x18C2351B (0x18C38FCC bit 0 picks the Direct3D draw, batch 3) */
    f.flag2f = flag2f;
    return kLandscapeViewDispatch;
}

} // namespace engine::gfxengine
