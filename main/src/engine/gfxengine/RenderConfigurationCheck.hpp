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

    /* 0x18C0FE60 (IGfxEngine::CheckRenderConfiguration, exported, stdcall, ret 0x2C: the engine and the configuration by
     * value). GUESS for the class: the check belongs with Run. Returns al. */
    static bool CheckRenderConfiguration(engine::IGfxEngine *self, engine::SGfxRenderConfiguration cfg);

private:
    /* the size of the resolution mode, read from the immediates of the original's switch (they stay in place behind
     * the hook): a patched GfxEngine.dll (1920x1080 in place of 1024x768) keeps its size */
    static void ResolutionSize(uint32_t mode, int32_t &width, int32_t &height);
};

/* hook entry of 0x18C0FE60 (stdcall, ret 0x2C) */
bool CC_STDCALL S4R_RenderConfigurationCheck_CheckRenderConfiguration(engine::IGfxEngine *self,
                                                                      engine::SGfxRenderConfiguration cfg);

} // namespace engine::gfxengine

#endif
