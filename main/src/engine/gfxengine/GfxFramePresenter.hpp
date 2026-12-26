/*
 * GfxFramePresenter.hpp - GfxFramePresenter: 0x18C0EA50 (rebuilt), the frame blit of the device to the primary surface.
 * In the original a thiscall member of the device; ShowFrame calls it when videoModeActive is clear.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMEPRESENTER_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMEPRESENTER_HPP

#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"

namespace engine::gfxengine {

class GfxFramePresenter {
public:
    /* false when a clipper could not be set, or the blit or flip failed */
    static bool Present(GfxDevice *device);

private:
    /* the render flag 0x40: blit surfaces110[0] and, over it, the minimap. Sets `result` to the result of the first
     * blit; false when a clipper could not be set */
    static bool BlitWithMiniMap(GfxDeviceFields *device, uint32_t &result);
    static bool BlitMiniMap(GfxDeviceFields *device);
    static uint32_t BlitToView(GfxDeviceFields *device, GfxSurface *source);
    static bool CheckResult(GfxDeviceFields *device, uint32_t result);
};

/* hook entry of 0x18C0EA50 (thiscall) */
bool CC_THISCALL S4R_GfxFramePresenter_Present(GfxDevice *device);

} // namespace engine::gfxengine

#endif
