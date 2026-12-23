/*
 * RenderConfigurationCheck.hpp - 0x18C10520: reports the requested render configuration and corrects it.
 */
#ifndef S4R_ENGINE_GFXENGINE_RENDERCONFIGURATIONCHECK_HPP
#define S4R_ENGINE_GFXENGINE_RENDERCONFIGURATIONCHECK_HPP

#include <stdint.h>
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

class RenderConfigurationCheck {
public:
    /* 0x18C10520 (cdecl, plain ret, al = 1): with isNT4 the two hardware flags are cleared; with fullscreen the
     * position is 0 and the size is the one of the resolution mode; the size is at least 1 x 1. */
    static bool Run(engine::SGfxRenderConfiguration *cfg);

private:
    /* the size of the resolution mode, read from the immediates of the original's switch (they stay in place behind
     * the hook): a patched GfxEngine.dll (1920x1080 in place of 1024x768) keeps its size */
    static void ResolutionSize(uint32_t mode, int32_t &width, int32_t &height);
};

} // namespace engine::gfxengine

#endif
