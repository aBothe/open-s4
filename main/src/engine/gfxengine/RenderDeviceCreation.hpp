/*
 * RenderDeviceCreation.hpp - 0x18C0F350, the creation of the device object during InitEngine.
 */
#ifndef S4R_ENGINE_GFXENGINE_RENDERDEVICECREATION_HPP
#define S4R_ENGINE_GFXENGINE_RENDERDEVICECREATION_HPP

namespace engine::gfxengine {

class RenderDeviceCreation {
public:
    /* 0x18C0F350 (cdecl, no arguments, bool in al): false when a device exists already or cannot be made */
    static bool Run();
};

} // namespace engine::gfxengine

#endif
