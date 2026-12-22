/*
 * CameraDraw.cpp - the camera window landscape draw of GfxEngine.dll (original entry 0x18C2C240, cdecl, two stack arguments,
 * returns bool in al). Its parts:
 *   CameraDraw::Prologue    0x18C2C240..0x18C2C2FA   globals copy, float constant, device gate
 *   CameraDraw::SetupView   0x18C2C2FA..0x18C2C6A6   view math, dirty rectangles, the self-blit, the view state saved
 *   CameraDraw::Run         the whole function: the two above, the surface call (0x18C2C660..0x18C2C6A5, non-Direct3D
 *                           path only) and the body (CameraBody.hpp): entry 0x18C2C6A6 (non-Direct3D) or 0x18C2C77C
 *                           (Direct3D, BeginScene)
 *
 * The stack model is the landscape draw's: P is the stack pointer after the prologue's four pushes and sub esp,0xF0,
 * so arg1 is [P+0x104] and arg2 is [P+0x108]. The slots are in CameraBodyState (Load).
 *
 * The camera window uses its own globals: the viewport width and x offset (0x18C39000, 0x18C39004), the view values
 * (0x18C39030..0x18C3903C), the camera size (CameraWidth, CameraHeight) and the full-redraw flag 0x18C3906A (the landscape
 * draw's flag is 0x18C3906B).
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/ViewFrame.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/camera/CameraDraw.hpp"
#include "engine/gfxengine/camera/CameraGlobals.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;

namespace {

/* thiscall, no stack arguments, HRESULT in eax: the surface wrapper's slot 2 (0x18C04EC0, calls IsLost) */
typedef uint32_t(CC_THISCALL *SurfaceRetFn)(GfxSurface *self);

/* thiscall with five stack arguments, callee cleans (ret 0x14): the surface wrapper's Blt, slot 5 (0x18C04B60) */
typedef uint32_t(CC_THISCALL *SurfaceBltFn)(GfxSurface *self, void *dst, GfxSurface *src, void *srcRect, uint32_t flags, void *fx);

/* thiscall, three stack arguments, callee cleans; the landscape surface wrapper's slot 7 (+0x1C), called at 0x18C2C67D */
typedef uint32_t(CC_THISCALL *SurfaceCall3Fn)(GfxSurface *self, void *a1, void *a2, uint32_t a3);

/* the error the D3D path treats as "skip the landscape" (the value of the original's cmp at 0x18C2C2EA) */
constexpr uint32_t kLandscapeSkipHr = 0x887601C2u;

/* arithmetic right shift by 16 of the low 32 bits of an imul, as the original's sar ecx,16 */
inline int32_t Sar16(int32_t v) { return v >> 16; }
inline int32_t Abs32(int32_t v) { return v < 0 ? (int32_t)(0u - (uint32_t)v) : v; }

inline int32_t &Global32(uintptr_t addr) { return GAME_VAR(int32_t, addr); }

/* the viewport width (the divisor of the view scale, 0x18C2C2FE) and the viewport x offset (0x18C2C305) */
inline int32_t &ViewportWidth() { return Global32(0x18C39000); }
inline int32_t &ViewportOffsetX() { return Global32(0x18C39004); }

/* the full-redraw flag of the camera draw (0x18C2C3CF, set by the view moves at 0x18C2C4D0 and 0x18C2C4E2) */
inline uint8_t &CameraFullRedraw() { return GAME_VAR(uint8_t, 0x18C3906A); }

} // namespace

/*
 * The prologue of 0x18C2C240. Returns false when the function returns false at once; returns true when it returns
 * true at once (enterBody false), or when the body must run (enterBody true).
 */
bool CameraDraw::Prologue(bool &enterBody)
{
    enterBody = false;

    /* 0x18C2C240..0x18C2C25B: the map stride copy, the DrawOk flag */
    MapStride() = LayerMapSize();
    DrawOk() = 1;
    if (LayerCells() == 0)
        return true; /* 0x18C2C26E: mov al,1; ret */

    /* 0x18C2C278..0x18C2C29E: the float constant is 1/512 (bit 2 set) or 1/256; the software path clears it */
    uint8_t mode = GAME_VAR(uint8_t, 0x18C38FCC);
    GAME_VAR(uint32_t, 0x18C3A514) = (mode & 4) ? 0x3B000000u : 0x3B800000u;

    GfxDevice *device = GfxDevice::Current();

    if (mode & 1) {
        /* 0x18C2C2C7..0x18C2C2EA: Direct3D path */
        if (device == NULL || device->initFlag6F5 == 0)
            return false; /* 0x18C2C699 */
        GfxSurface *landscapeSurface = device->landscapeSurface;
        uint32_t hr = ((SurfaceRetFn)VTableOf(landscapeSurface)[8 / 4])(landscapeSurface);
        if (hr == kLandscapeSkipHr)
            return false; /* 0x18C2C699 */
    } else {
        /* 0x18C2C299..0x18C2C2B8: software path */
        GAME_VAR(uint32_t, 0x18C3A514) = 0;
        if (device == NULL || device->initFlag6F4 == 0)
            return false; /* 0x18C2C2BD: xor al,al */
    }

    /* 0x18C2C2FA: the body's view setup follows */
    enterBody = true;
    return true;
}

/*
 * The view setup, 0x18C2C2FA..0x18C2C6A6. arg2 is the original's [P+0x108]. Returns kViewReturnTrue when the original
 * returns 1 at 0x18C2C5C5; kViewDispatch when it falls through to the dispatch at 0x18C2C660 (non-Direct3D surface call)
 * or 0x18C2C777 (Direct3D).
 */
int CameraDraw::SetupView(uint32_t arg2, ViewFrame &f)
{
    /* 0x18C2C2FA..0x18C2C30F: the first dword of the device object is the vertex end; the viewport width, the x offset
     * and the camera width (camW) are read */
    uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
    VertexEnd() = *(uint32_t *)device;
    const int32_t W = ViewportWidth();                 /* ebp: the viewport width */
    const int32_t offX = ViewportOffsetX();            /* ebx: the x offset */
    const int32_t camW = CameraWidth();                   /* edi: the camera width, kept for the dirty tests */
    const int32_t camH = CameraHeight();                 /* the camera height */
    const int32_t viewYB = Global32(0x18C3903C);       /* esi: the view's y term */

    /* 0x18C2C30D..0x18C2C32F: the view scale ((((camW << 14) + W) << 2) / W, idiv by ebp) */
    f.scaleX = Shl32(Add32(Shl32(camW, 14), W), 2) / W;

    /* 0x18C2C336..0x18C2C36B: the y offset is -((viewYB << 16) + offX), the row count of the column argument */
    f.offsetX = offX;                                  /* [esp+0x98] */
    f.width = W;                                       /* [esp+0xC0] */
    const int32_t quot = Add32(Shl32(camH, 16), offX) / offX;         /* eax: (camH << 16) + offX, idiv ecx */
    int32_t rowsEnd = Add32(Add32(quot, (int32_t)arg2), 2);        /* ecx: [esp+0xC8] */
    f.offsetY = Sub32(0, Add32(Shl32(viewYB, 16), offX));           /* [esp+0x38] */

    /* 0x18C2C379..0x18C2C390: the column extent is half the viewport width (cdq, then sub and sar: the same as W / 2) */
    const int32_t rowStart = W / 2;                    /* ebx: [esp+0x74] */
    f.colStart = Sub32(0, W / 2);                      /* [esp+0xD4] */
    f.rowStart = rowStart;
    const int32_t stride = MapStride();

    /* 0x18C2C396..0x18C2C3B0: the row end is pulled back by one fifth of a table byte when it is inside the stride */
    if (Add32(rowsEnd, 3) < stride && rowsEnd > 0) {
        int64_t p = (int64_t)0x66666667 * (int64_t)GAME_VAR(uint8_t, 0x18C76793 + rowsEnd);
        int32_t hi = (int32_t)(p >> 32);
        hi >>= 1;
        hi += (int32_t)((uint32_t)hi >> 31);
        rowsEnd = Add32(rowsEnd, hi);
    }
    f.rowsEnd = rowsEnd;

    /* 0x18C2C3B7..0x18C2C3CF: the rectangles start at -1; flag2f is 0 */
    f.dst[0] = f.dst[1] = f.dst[2] = f.dst[3] = -1;
    f.src[0] = f.src[1] = f.src[2] = f.src[3] = 0;
    f.flag2f = 0;

    /* the view values of this frame (0x18C39030, 0x18C39034, 0x18C39038) and the saved ones of the last frame */
    const int32_t vx = Global32(0x18C39030);
    const int32_t vy = Global32(0x18C39034);
    const int32_t vz = Global32(0x18C39038);

    if (CameraFullRedraw() != 0) {
        /* 0x18C2C3D8..0x18C2C40C: full redraw, the saved origins are set to this frame's, and the self-blit is skipped */
        GAME_VAR(int32_t, 0x18CA11D0) = vy;
        GAME_VAR(int32_t, 0x18CA0800) = vx;
        GAME_VAR(int32_t, 0x18C983DC) = vz;
        GAME_VAR(int32_t, 0x18CA07F0) = viewYB;
        GAME_VAR(int32_t, 0x18CA08B8) = 0;
        GAME_VAR(int32_t, 0x18CA08B4) = 0;
    } else {
        /* 0x18C2C411..0x18C2C5C5: the scrolled origin and the dirty extent in x and y (each with the rounded delta) */
        const int32_t oldVx = Global32(0x18C76778);
        const int32_t oldVz = Global32(0x18CA07E8);
        int32_t ecxX = Sub32(Sar16(Imul(Sub32(vx, oldVx), W)), oldVz);   /* ecx */
        ecxX = Add32(ecxX, vz);
        int32_t eaxX = Sub32(vx, Global32(0x18CA0800));                  /* eax */
        const int32_t oldVy = Global32(0x18CA11D0);
        const int32_t oldVyB = Global32(0x18CA08BC);
        int32_t edxY = Sub32(vy, oldVy);                                 /* edx */
        int32_t esiY = Sub32(vy, oldVyB);                                /* esi */
        eaxX = Sar16(Imul(eaxX, W));
        eaxX = Sub32(eaxX, Global32(0x18C983DC));
        eaxX = Add32(eaxX, vz);
        edxY = Sar16(Imul(edxY, rowStart));
        edxY = Sub32(edxY, Global32(0x18CA07F0));
        edxY = Add32(edxY, viewYB);
        esiY = Sar16(Imul(esiY, rowStart));
        esiY = Sub32(esiY, Global32(0x18CA07E4));
        esiY = Add32(esiY, viewYB);

        /* 0x18C2C48A..0x18C2C4AE: the x delta is corrected when the saved x sum differs from the new one */
        int32_t oldB8 = Global32(0x18CA08B8);
        if (Add32(oldB8, ecxX) != eaxX)
            ecxX = Sub32(eaxX, oldB8);

        /* 0x18C2C4AE..0x18C2C4C0: the y delta is corrected the same way, then the saved sums advance */
        int32_t oldB4 = Global32(0x18CA08B4);
        if (Add32(oldB4, esiY) != edxY)
            esiY = Sub32(edxY, oldB4);
        Global32(0x18CA08B4) = Add32(oldB4, esiY);
        Global32(0x18CA08B8) = Add32(oldB8, ecxX);

        /* 0x18C2C4C0..0x18C2C4E2: a move of a full camera size sets the full-redraw flag */
        const int32_t absX = Abs32(ecxX);
        if (absX >= camW)
            CameraFullRedraw() = 1;
        const int32_t absY = Abs32(esiY);
        if (absY >= camW)
            CameraFullRedraw() = 1;

        /* 0x18C2C4E9..0x18C2C531: the x extent of the source and the destination */
        if (ecxX < 0) {
            f.dst[0] = absX;
            f.src[0] = 0;
            f.src[2] = Add32(ecxX, camW);
            f.dst[2] = camW;
        } else if (ecxX > 0) {
            f.dst[0] = 0;
            f.src[0] = absX;
            f.src[2] = camW;
            f.dst[2] = Sub32(camW, ecxX);
        } else {
            f.dst[0] = 0;
            f.src[0] = 0;
            f.src[2] = camW;
            f.dst[2] = camW;
        }

        /* 0x18C2C533..0x18C2C58F: the y extent of the source and the destination (the camera height) */
        if (esiY < 0) {
            f.src[1] = 0;
            f.src[3] = Add32(esiY, camH);
            f.dst[1] = absY;
            f.dst[3] = camH;
        } else if (esiY > 0) {
            f.src[1] = absY;
            f.src[3] = camH;
            f.dst[1] = 0;
            f.dst[3] = Sub32(camH, esiY);
        } else {
            f.src[1] = 0;
            f.src[3] = camH;
            f.dst[1] = 0;
            f.dst[3] = camH;
        }

        /* 0x18C2C591..0x18C2C5B7: flag2f is set when the left edge and the right edge are full; al when the top and the
         * bottom are full. Both together return true at once (0x18C2C5C5) */
        const bool flag2f = (f.dst[0] == 0 && f.dst[2] == camW);
        const bool al = (f.dst[1] == 0 && f.dst[3] == camH);
        f.flag2f = flag2f ? 1 : 0;
        if (flag2f && al)
            return kViewReturnTrue;

        /* 0x18C2C5D2..0x18C2C61C: the self-blit moves the valid part of the previous frame (skipped on a full redraw) */
        if (CameraFullRedraw() == 0) {
            GfxSurface *surface = GfxDevice::Current()->landscapeSurface;
            uint32_t hr = ((SurfaceBltFn)VTableOf(surface)[0x14 / 4])(surface, f.dst, surface, f.src, 0, NULL);
            if (hr != 0) {
                ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A6E8)));  /* CamDeltaScrollBlitError */
                f.dst[0] = f.dst[1] = f.dst[2] = f.dst[3] = -1;
            }
        }
    }

    /* 0x18C2C620..0x18C2C64D: the view state of this frame, saved for the next one (re-read after the blit, as the
     * original does) */
    GAME_VAR(int32_t, 0x18C76778) = Global32(0x18C39030);
    GAME_VAR(int32_t, 0x18CA07E8) = Global32(0x18C39038);
    GAME_VAR(int32_t, 0x18CA07E4) = Global32(0x18C3903C);
    GAME_VAR(int32_t, 0x18CA08BC) = Global32(0x18C39034);
    VerticesNeedOrigin() = 1;                          /* 0x18C2C653 */

    /* the dispatch at 0x18C2C65A (0x18C38FCC bit 0 picks the Direct3D draw) */
    return kViewDispatch;
}

/* 0x18C2C240 (rebuilt as a whole). arg1 is [P+0x104], arg2 is [P+0x108] */
bool CameraDraw::Run(uint32_t arg1, uint32_t arg2)
{
    /* 0x18C2C240..0x18C2C2FA: the prologue; a false or early true returns the value of the original */
    bool enterBody = false;
    bool early = Prologue(enterBody);
    if (!enterBody)
        return early;

    /* 0x18C2C2FA..0x18C2C6A6: the view setup, which ends at the dispatch */
    ViewFrame f = {};
    if (SetupView(arg2, f) == kViewReturnTrue)
        return true;                                       /* 0x18C2C5C5: mov al,1 */

    CameraBody draw;
    draw.State().Load(f, arg1, arg2, LayerCells());
    /* the registers the body enters with: ebp is the viewport width (the value of the setup, kept by the grid setter and the
     * surface call), edi is the y offset that the loop of the body starts from (0x18C2C727 loads it from [esp+0x38]) */
    draw.State().ebp = ViewportWidth();
    draw.State().edi = f.offsetY;

    /* 0x18C2C65A..0x18C2C777: bit 0 of the mode byte picks the Direct3D entry of the body (0x18C2C777 -> 0x18C2C77C, which
     * runs BeginScene and then the body's block at 0x18C2C6EF) */
    if ((GAME_VAR(uint8_t, 0x18C38FCC) & 1) != 0)
        return draw.Run(0x18C2C77Cu);

    /* 0x18C2C660..0x18C2C69C: the non-Direct3D path calls the landscape surface (slot 7, +0x1C) with the out-pointers
     * [P+0xFC] and [P+0xF0] and the flag 1. Pushes: 1, &[P+0xF0], &[P+0xFC] (the last one is the first argument). */
    GfxSurface *surface = GfxDevice::Current()->landscapeSurface;
    uint32_t *S = draw.State().S;
    uint32_t hr = ((SurfaceCall3Fn)VTableOf(surface)[0x1C / 4])(surface, &S[0xFC / 4], &S[0xF0 / 4], 1u);
    if (hr != 0) {
        ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A6BC)));   /* CamLockLandscapeSurfaceForSoftwareRendering */
        VerticesNeedOrigin() = 0;                                                /* 0x18C2C692 */
        return false;                                                            /* 0x18C2C699 */
    }

    /* 0x18C2C6A6: the body, the non-Direct3D entry (the grid setter first) */
    return draw.Run(0x18C2C6A6u);
}

} // namespace engine::gfxengine::camera
