/*
 * VertexTemplates.hpp - the landscape vertex templates that GfxEngine.dll builds at start-up (0x18C27780) and the
 * texture slot reset that follows them (0x18C27890), and the corner builder 0x18C2BB80 they use. All are static: none reads a `this`.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXTEMPLATES_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_VERTEXTEMPLATES_HPP

#include <stdint.h>

#include "msvc6.h"

namespace engine::gfxengine::landscape {

class VertexTemplates {
public:
    /* 0x18C27780: fills the template records from 0x18CA08CC (a = 0..3, b = 0..3, c = 0..5; see the .cpp). The stack
     * argument is never read by the original (ret 4 only pops it), so arg is unused. Hooked as stdcall (ret 4). */
    static void Build(uint32_t arg);

    /* 0x18C27890: clears the texture slot and copies the slot 0 texel base and the table base into their globals.
     * No arguments, plain ret. */
    static void ResetTextureSlot();

    /* 0x18C2BB80 (cdecl, four stack arguments, plain ret): writes the three corners of a template record into out
     * (0x60 bytes, the u/v pairs at +0x18, +0x38 and +0x58). c selects one of six corner layouts (0..5); any other c
     * returns with out untouched. b and a are the grid column and row, as floats. */
    static void CC_CDECL BuildCorner(float *out, float b, float a, int32_t c);
};

} // namespace engine::gfxengine::landscape

/* hook entry of 0x18C2BB80 (cdecl, four stack arguments) */
namespace engine::gfxengine {
void CC_CDECL S4R_VertexTemplates_BuildCorner(float *out, float b, float a, int32_t c);
} // namespace engine::gfxengine

#endif
