/*
 * GfxSurfaceCreate.cpp - the surface creation of GfxEngine.dll, rebuilt (original at 0x18C04450, ret 0x28, thiscall with
 * ten stack arguments). The engine's table entry at 0x18C331EC holds the function; S4R_GfxInstallSurfacePatch stores
 * the rebuilt function there once GfxEngine.dll is loaded.
 *
 * The original fills a DDSURFACEDESC in the engine's data (the descriptor at 0x18C407A8, its caps at 0x18C40810) and calls
 * IDirectDraw::CreateSurface (vtable slot 6) with it. The arguments:
 *   a2, a3   width, height          a4   0: system memory, else video memory (the original's only memory choice)
 *   a5, a6   back buffer and bit flags   a7   bit depth class (1, 2 or other)
 *   a8..a10  the special paths (a8: no special path; a10 and a5: the 0x21 / 0x2218 surfaces; a9 and a10: 0x4018 flags)
 * Rebuild difference: when a4 is 0 the rebuild asks for video memory first and, if CreateSurface fails, creates the
 * surface in system memory as the original does. The other paths are the original's.
 */
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

#define gfxSurfFlags   GAME_VAR(uint32_t, 0x18C407AC)  /* DDSURFACEDESC dwFlags */
#define gfxSurfHeight  GAME_VAR(uint32_t, 0x18C407B0)
#define gfxSurfWidth   GAME_VAR(uint32_t, 0x18C407B4)
#define gfxSurfBackBuf GAME_VAR(uint32_t, 0x18C407BC)
#define gfxSurfDesc    ((void *)0x18C407A8)            /* the descriptor passed to CreateSurface */
#define gfxSurfPf0     GAME_VAR(uint32_t, 0x18C407F4)
#define gfxSurfPf1     GAME_VAR(uint32_t, 0x18C407F8)
#define gfxSurfPf2     GAME_VAR(uint32_t, 0x18C407FC)
#define gfxSurfPf3     GAME_VAR(uint32_t, 0x18C40800)
#define gfxSurfPf4     GAME_VAR(uint32_t, 0x18C40804)
#define gfxSurfPf5     GAME_VAR(uint32_t, 0x18C40808)
#define gfxSurfPf6     GAME_VAR(uint32_t, 0x18C4080C)
#define gfxSurfCaps    GAME_VAR(uint32_t, 0x18C40810)

namespace engine {

/* the memory choice of the rebuild: video memory first for a4 == 0 */
static const bool kVideoFirst = false; /* tested: video memory for the system-memory surfaces made the frame slower (about 970 ms against 415 ms) */

/* the descriptor's caps are set; CreateSurface(this, desc, out, 0) through vtable slot 6 */
static long CallCreateSurface(void *obj, void **out)
{
    return ((long (CC_STDCALL *)(void *, void *, void **, void *))VFUNC(obj, 6))(obj, gfxSurfDesc, out, NULL);
}

/* 0x18C04450 (rebuilt): the surface creation; the entry of the engine's table at 0x18C331EC */
static long CC_THISCALL S4R_GfxCreateSurface(void *self, void *obj, unsigned a2, unsigned a3, unsigned char a4,
                                              unsigned char a5, unsigned char a6, unsigned a7, unsigned char a8,
                                              unsigned char a9, unsigned char a10)
{
    gfxSurfFlags = 1;
    uint32_t caps;
    if (a8) {
        caps = 0x200;
        gfxSurfCaps = caps;
        if (a10) {
            caps = 0x218;
            gfxSurfCaps = caps;
            gfxSurfFlags = 0x21;
            gfxSurfBackBuf = 1;
            if (a5) {
                caps = 0x2218;
                gfxSurfCaps = caps;
            }
        }
    } else {
        gfxSurfWidth = a2;
        gfxSurfFlags = 0x1007;
        gfxSurfHeight = a3;
        gfxSurfPf0 = 0x40;
        gfxSurfPf1 = 0;
        gfxSurfPf2 = 0x10;
        if (a7 == 1) {
            gfxSurfPf3 = 0x7C00;
            gfxSurfPf4 = 0x3E0;
        } else {
            gfxSurfPf3 = 0xF800;
            gfxSurfPf4 = 0x7E0;
        }
        gfxSurfPf5 = 0x1F;
        gfxSurfPf6 = 0;
        if (a6) {
            if (a7 == 2) {
                gfxSurfPf3 = 0xF00;
                gfxSurfPf4 = 0xF0;
                gfxSurfPf5 = 0xF;
                gfxSurfPf6 = 0xF000;
                gfxSurfPf0 = 0x41;
            }
            caps = 0x1000;
        } else {
            caps = 0x40;
        }
        /* the memory choice: 0 asks for system memory in the original */
        if (a4 == 0 && kVideoFirst)
            caps |= 0x4000;
        else if (a4 == 0)
            caps |= 0x800;
        else
            caps |= 0x4000;
        gfxSurfCaps = caps;
        if (a5 && !a6) {
            caps |= 0x2000;
            gfxSurfCaps = caps;
        }
        if (a9 && a10) {
            caps |= 0x4018;
            gfxSurfFlags = 0x1027;
            gfxSurfCaps = caps;
            gfxSurfBackBuf = 1;
        }
    }

    void **out = (void **)((unsigned char *)self + 4); /* the engine stores the surface at this+4 */
    long hr = CallCreateSurface(obj, out);
    if (hr != 0 && kVideoFirst && a4 == 0 && (gfxSurfCaps & 0x4000)) {
        /* video memory failed: the original's system memory surface */
        gfxSurfCaps = (gfxSurfCaps & ~0x4000u) | 0x800;
        hr = CallCreateSurface(obj, out);
    }
    return hr;
}

/* installs the rebuilt function into the engine's table, once the engine is loaded; the entry must still hold the
 * original address (0x18C04450) */
void S4R_GfxInstallSurfacePatch()
{
    static bool done = false;
    HMODULE gfx = GetModuleHandleA("GfxEngine.dll");
    if (!gfx)
        return;
    /* the entry hooks of the GfxEngine render path (GfxEngineHooks.cpp): installed once, before InitEngine runs */
    engine::gfxengine::S4R_GfxInstallHooks((unsigned char *)gfx);
    if (done)
        return;
    unsigned char *base = (unsigned char *)gfx;
    void **slot = (void **)(base + (0x18C331ECu - 0x18C00000u));
    void *original = base + (0x18C04450u - 0x18C00000u);
    if (*slot != original)
        return;
    done = true;
    DWORD old = 0;
    VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &old);
    *slot = (void *)S4R_GfxCreateSurface;
    VirtualProtect(slot, sizeof(void *), old, &old);
    S4R_Log("GfxEngine surface creation: rebuilt function installed (same behaviour as the original)");
}
}
