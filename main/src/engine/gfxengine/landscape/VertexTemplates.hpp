/*
 * VertexTemplates.hpp - the landscape vertex templates that GfxEngine.dll builds at start-up (0x18C27780) and the
 * texture slot reset that follows them (0x18C27890). Both are static: neither reads a `this`.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXTEMPLATES_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXTEMPLATES_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

class VertexTemplates {
public:
    /* 0x18C27780: fills the template records from 0x18CA08CC (a = 0..3, b = 0..3, c = 0..5; see the .cpp). The stack
     * argument is never read by the original (ret 4 only pops it), so arg is unused. Hooked as stdcall (ret 4). */
    static void Build(uint32_t arg);

    /* 0x18C27890: clears the texture slot and copies the slot 0 texel base and the table base into their globals.
     * No arguments, plain ret. */
    static void ResetTextureSlot();
};

} // namespace engine::gfxengine::landscape

#endif
