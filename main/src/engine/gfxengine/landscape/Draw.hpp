/*
 * Draw.hpp - the landscape draw of GfxEngine.dll (0x18C230F0); see Draw.cpp.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_DRAW_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_DRAW_HPP

#include <stdint.h>
#include "engine/gfxengine/landscape/ViewFrame.hpp"

namespace engine::gfxengine::landscape {

class Draw {
public:
    /* 0x18C230F0: cdecl, two stack arguments, returns bool in al */
    static bool Run(uint32_t scrollX, uint32_t scrollY);

private:
    /* SetupView's results: go on to the body, or return true at once */
    static constexpr int kViewDispatch = 0;
    static constexpr int kViewReturnTrue = 1;

    /* returns false when the draw returns false at once; otherwise true, with enterBody set when the body must run */
    static bool Prologue(bool &enterBody);
    static int SetupView(uint32_t scrollY, ViewFrame &f);
};

} // namespace engine::gfxengine::landscape

#endif
