/*
 * GfxDeviceCleanup.hpp - the release of the objects a GfxDevice holds after a failed or finished setup.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICECLEANUP_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICECLEANUP_HPP

#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

class GfxDeviceCleanup {
public:
    /* 0x18C01E90 (thiscall on the device, no stack arguments). Releases the landscape renderer, the primary and test surface
     * wrappers, the render target and the DirectDraw object, clearing each pointer; the global DirectDraw
     * pointer is cleared with the last one. */
    static void Release(GfxDevice *device);
    /* destroys and deletes a surface wrapper and clears the pointer; NULL is left alone */
    static void DestroyWrapper(GfxSurface *&wrapper);
};

} /* namespace engine::gfxengine */

#endif
