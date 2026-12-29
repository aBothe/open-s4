/*
 * GfxFrameMiniMap.hpp - the minimap part of RenderFrame (0x18C05A0A..0x18C05BBF in 0x18C055C0).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMEMINIMAP_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMEMINIMAP_HPP

#include <stdint.h>

namespace engine::gfxengine {

class GfxFrameMiniMap {
public:
    /* what RenderFrame does afterwards: go on, or return at once with true or false */
    enum class Result { Continue, ReturnTrue, ReturnFalse };

    /* status is replaced by the result of the blits, when they run */
    static Result Draw(uint32_t &status);
};

} /* namespace engine::gfxengine */

#endif
