/*
 * SoftwareOnlyQuirk.hpp - SoftwareOnlyQuirk: backward compatibility with drivers that cannot run the hardware renderer
 * (seen: OpenGL 1.4 of the Intel Pineview netbooks), which draws into textures of the screen's size. A configuration
 * that asks for hardware rendering is drawn in software there. The game keeps its settings: its own fallback would set
 * the resolution to 800x600. No original counterpart.
 */
#pragma once

#include <windows.h>
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine::opengl::quirks {

class SoftwareOnlyQuirk {
public:
    /* true when the driver of the current context lacks what the hardware renderer needs */
    static bool Needed();
    /* takes the hardware rendering out of a configuration, when the driver needs it; the first call with a window makes
       its context and asks the driver */
    static void Apply(engine::SGfxRenderConfiguration &configuration);

private:
    static void Detect(HWND hwnd);

    static bool &Active()
    {
        static bool active = false;
        return active;
    }
};

} // namespace engine::gfxengine::opengl::quirks
