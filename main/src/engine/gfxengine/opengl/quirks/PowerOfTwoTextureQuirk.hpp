/*
 * PowerOfTwoTextureQuirk.hpp - PowerOfTwoTextureQuirk: backward compatibility with OpenGL before 2.0. Such a driver (seen:
 * OpenGL 1.4 of the Intel Pineview netbooks) rejects a texture whose sides are not powers of two, such as one of the
 * screen's size, and the window stays white. The sides need not be equal. Newer drivers take any size and none of this
 * applies to them. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_QUIRKS_POWEROFTWOTEXTUREQUIRK_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_QUIRKS_POWEROFTWOTEXTUREQUIRK_HPP

#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace engine::gfxengine::opengl::quirks {

class PowerOfTwoTextureQuirk {
public:
    /* true for a driver older than 2.0 without ARB_texture_non_power_of_two. A context must be current */
    static bool Applies()
    {
        const char *version = reinterpret_cast<const char *>(glGetString(GL_VERSION));
        if (version != nullptr && atoi(version) >= 2)
            return false;
        const char *extensions = reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS));
        return extensions == nullptr || strstr(extensions, "GL_ARB_texture_non_power_of_two") == nullptr;
    }

    /* the texture side that such a driver takes for a picture side */
    static uint32_t TextureSide(uint32_t pictureSide)
    {
        uint32_t side = 1;
        while (side < pictureSide)
            side <<= 1;
        return side;
    }
};

} // namespace engine::gfxengine::opengl::quirks

#endif
