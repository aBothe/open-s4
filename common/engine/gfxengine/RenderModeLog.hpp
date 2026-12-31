/*
 * RenderModeLog.hpp - RenderModeLog: a line in the log with the hardware options, the state of the sprite atlas and the
 * resolution, for the first frame and after every change. No original counterpart.
 */
#pragma once

namespace engine::gfxengine {

class RenderModeLog {
public:
    /* called for every frame */
    static void Update(bool landscapeHardware, bool objectHardware, int width, int height);
};

} // namespace engine::gfxengine
