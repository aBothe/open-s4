/*
 * GuiSurfaceSlots.hpp - the 14 GUI surface slots of the device (GfxSurface pointers at +0x110) and the calls of their
 * wrappers. The wrapper is called thiscall through its vtable; the slot names are guesses from the call sites:
 *   +0x04 Restore, +0x08 IsLost, +0x0C fill of a rectangle (left, top, right, bottom, DdBltFx), +0x10 fill (DdBltFx),
 *   +0x1C lock (lockArg, &out, 1), +0x20 unlock, +0x24 GetDC (HDC *), +0x28 ReleaseDC (HDC).
 */
#ifndef S4R_ENGINE_GFXENGINE_GUISURFACESLOTS_HPP
#define S4R_ENGINE_GFXENGINE_GUISURFACESLOTS_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

class GfxDevice;

class GuiSurfaceSlots {
public:
    static constexpr int kCount = 0xE;

    static bool IsValidIndex(int index) { return index >= 0 && index < kCount; }
    static GfxSurface **Of(GfxDevice *device);
    /* the surface of the slot, or NULL without a device or with a bad index */
    static GfxSurface *At(GfxDevice *device, int index);
    /* as At, and NULL when the rendering is stopped (renderingStopped) */
    static GfxSurface *Usable(GfxDevice *device, int index);

    static bool IsLost(GfxSurface *surface);   /* IsLost answers DDERR_SURFACELOST */
    /* restores every lost surface and sets rebuiltSinceLastCheck; a failed Restore is reported, stops the rendering and gives false */
    static bool RestoreLost(GfxDevice *device);

    /* the trace of BB_Support with level 0 */
    static void TraceLevel0(const char *text);

    /* the vtable slot at byte offset 'offset' of the wrapper, as the function pointer type Fn */
    template <typename Fn>
    static Fn Method(const GfxSurface *surface, uint32_t offset)
    {
        return (Fn)(*(void *const *)((const uint8_t *)surface->vtable + offset));
    }

    typedef uint32_t(CC_THISCALL *NoArgFn)(GfxSurface *self);
    typedef uint32_t(CC_THISCALL *OneArgFn)(GfxSurface *self, uint32_t a);
    typedef uint32_t(CC_THISCALL *LockFn)(GfxSurface *self, uint32_t lockArg, uint32_t *out, uint32_t flags);
    typedef uint32_t(CC_THISCALL *FillRectFn)(GfxSurface *self, uint32_t left, uint32_t top, uint32_t right,
                                              uint32_t bottom, void *fx);
};

} /* namespace engine::gfxengine */

#endif
