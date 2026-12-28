/*
 * CameraDraw.hpp - the camera window landscape draw of GfxEngine.dll (0x18C2C240); see CameraDraw.cpp.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_CAMERADRAW_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_CAMERADRAW_HPP

#include <stdint.h>
#include "engine/gfxengine/landscape/ViewFrame.hpp"

namespace engine::gfxengine::camera {

class CameraDraw {
public:
    /* 0x18C2C240: cdecl, two stack arguments, returns bool in al */
    static bool Run(uint32_t scrollX, uint32_t scrollY);

private:
    /* SetupView's results: go on to the body, or return true at once */
    static constexpr int kViewDispatch = 0;
    static constexpr int kViewReturnTrue = 1;

    /* returns false when the draw returns false at once; otherwise true, with enterBody set when the body must run */
    static bool Prologue(bool &enterBody);
    static int SetupView(uint32_t scrollY, landscape::ViewFrame &f);
};

} // namespace engine::gfxengine::camera

#endif
