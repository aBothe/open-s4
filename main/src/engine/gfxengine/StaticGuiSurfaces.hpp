/*
 * StaticGuiSurfaces.hpp - 0x18C08A40, the creation of the static gui surfaces at the render object setup.
 */
#ifndef S4R_ENGINE_GFXENGINE_STATICGUISURFACES_HPP
#define S4R_ENGINE_GFXENGINE_STATICGUISURFACES_HPP

#include <stdint.h>
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

class StaticGuiSurfaces {
public:
    /* 0x18C08A40 (cdecl, one argument, plain ret, bool in al). With the render flag 0x40 two editor surfaces are made
     * (0: the output size, 1: 1024x1024), otherwise the surfaces of the table (StaticGuiSurfaceEntry). guiMode is set
     * while they are made; a failure leaves it set (as the original). */
    static bool Create(IGfxEngine *engine);

private:
    static bool CreateOne(IGfxEngine *engine, int index, int32_t width, int32_t height);
};

} // namespace engine::gfxengine

#endif
