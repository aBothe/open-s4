/*
 * GfxLandscapeDrawTop.cpp - the landscape draw function of GfxEngine.dll (original entry 0x18C230F0, cdecl, two stack
 * arguments, returns bool in al), assembled from its parts:
 *   prologue        S4R_GfxLandscapePrologue      0x18C230F0..0x18C231A5 (GfxLandscapeDraw.cpp)
 *   view setup      S4R_GfxLandscapeView          0x18C231A5..0x18C234EE (GfxLandscapeDraw.cpp)
 *   surface call    here                          0x18C23529..0x18C2354B (non-Direct3D path only)
 *   body            S4R_GfxLandscapeRun           0x18C23568.. (GfxLandscapeRun.cpp, blocks in the other files)
 *
 * The parts share one LandscapeBodyState: st.S[N / 4] = [esp+N] of the original after its prologue.
 * NOT HOOKED YET in this file; the hook (GfxEngineHooks.cpp) calls S4R_GfxLandscapeDraw.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeDrawFrame.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

bool S4R_GfxLandscapePrologue(bool &enterBody);
int S4R_GfxLandscapeView(uint32_t arg2, LandscapeDrawFrame &f);

namespace {

/* thiscall, three stack arguments, callee cleans; the landscape surface wrapper's slot 7 (+0x1C), called at 0x18C23546 */
typedef uint32_t(CC_THISCALL *SurfaceCall3Fn)(void *self, void *a1, void *a2, uint32_t a3);

inline void **VTableOf(void *obj) { return *(void ***)obj; }

} // namespace

/* 0x18C230F0 (rebuilt as a whole). arg1 is [P+0x104], arg2 is [P+0x108] */
bool S4R_GfxLandscapeDraw(uint32_t arg1, uint32_t arg2)
{
    /* 0x18C230F0..0x18C231A5: the prologue; a false or early true returns the value of the original */
    bool enterBody = false;
    bool early = S4R_GfxLandscapePrologue(enterBody);
    if (!enterBody)
        return early;

    /* 0x18C231A5..0x18C234EE: the view setup, which ends at the dispatch */
    LandscapeDrawFrame f;
    for (unsigned i = 0; i < sizeof f / sizeof(int32_t); i++)
        reinterpret_cast<int32_t *>(&f)[i] = 0;
    if (S4R_GfxLandscapeView(arg2, f) == 1)
        return true;                                       /* 0x18C23490: mov al,1 */

    /* the view's results go to the stack slots the body reads */
    LandscapeBodyState st;
    for (unsigned i = 0; i < sizeof st.S / sizeof st.S[0]; i++)
        st.S[i] = 0;
    st.eax = st.ebx = st.ecx = st.edx = st.ebp = st.edi = st.esi = 0;
    st.cl = st.al = st.dl = 0;
    st.result = false;
    uint32_t *S = st.S;
    uint8_t *B = reinterpret_cast<uint8_t *>(S);
    S[0x104 / 4] = arg1;
    S[0x108 / 4] = arg2;
    S[0xF4 / 4] = LayerCells();           /* 0x18C23112 */
    S[0xE4 / 4] = (uint32_t)f.scaleX;
    S[0xA0 / 4] = (uint32_t)f.offsetX;
    S[0x38 / 4] = (uint32_t)f.offsetY;
    S[0xC0 / 4] = (uint32_t)f.width;
    S[0xD0 / 4] = (uint32_t)f.rowsEnd;
    S[0xDC / 4] = (uint32_t)f.colStart;
    S[0x50 / 4] = (uint32_t)f.rowStart;
    for (unsigned i = 0; i < 4; i++) {
        S[0x54 / 4 + i] = (uint32_t)f.dst[i];
        S[0xA8 / 4 + i] = (uint32_t)f.src[i];
    }
    B[0x2F] = f.flag2f;

    /* 0x18C2351B: bit 0 of the mode byte picks the Direct3D entry of the body (0x18C23620) */
    if ((LandscapeHwBit()) != 0)
        return S4R_GfxLandscapeRun(0x18C23620u, st);

    /* 0x18C23529..0x18C2354B: the non-Direct3D path calls the landscape surface (slot 7, +0x1C) with the out-pointers
     * [P+0xFC] and [P+0xF0] and the flag 1. Pushes: 1, &[P+0xF0], &[P+0xFC] (the last one is the first argument). */
    uint8_t *device = reinterpret_cast<uint8_t *>(GfxDevice::Current());
    void *surface = *(void **)(device + 0x38);
    uint32_t hr = ((SurfaceCall3Fn)VTableOf(surface)[0x1C / 4])(surface, &S[0xFC / 4], &S[0xF0 / 4], 1u);
    if (hr != 0) {
        ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C3A5C0)));   /* 0x18C2354D */
        return false;                                       /* 0x18C2355B */
    }

    /* 0x18C23568: the body, the non-Direct3D entry (the grid setter first) */
    return S4R_GfxLandscapeRun(0x18C23568u, st);
}

} // namespace engine::gfxengine
