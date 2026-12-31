/*
 * RenderDeviceCreation.hpp - 0x18C0F350, the creation of the device object during InitEngine.
 */
#pragma once

namespace engine::gfxengine {

class RenderDeviceCreation {
public:
    /* 0x18C0F350 (cdecl, no arguments, bool in al): false when a device exists already or cannot be made */
    static bool Run();
};

} // namespace engine::gfxengine
