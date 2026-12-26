/*
 * SoftwareOnlyQuirk.hpp - SoftwareOnlyQuirk: backward compatibility with drivers that cannot run the hardware renderer
 * (seen: OpenGL 1.4 of the Intel Pineview netbooks), which draws into textures of the screen's size. Hardware rendering
 * is reported as not available there, and a configuration that asks for it is drawn in software. The game keeps its
 * settings: its own fallback would set the resolution to 800x600. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_QUIRKS_SOFTWAREONLYQUIRK_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_QUIRKS_SOFTWAREONLYQUIRK_HPP

#include <windows.h>
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine::opengl::quirks {

class SoftwareOnlyQuirk {
public:
    /* true when the driver of the current context lacks what the hardware renderer needs */
    static bool Needed();
    /* makes the context of `hwnd` and remembers whether the quirk is needed; the result of the hardware probe */
    static bool Detect(HWND hwnd);
    /* takes the hardware rendering out of a configuration, when Detect found it necessary */
    static void Apply(engine::SGfxRenderConfiguration &configuration);

private:
    static bool &Active()
    {
        static bool active = false;
        return active;
    }
};

} // namespace engine::gfxengine::opengl::quirks

#endif
