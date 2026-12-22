/*
 * CameraBody.hpp - the body of the landscape draw (0x18C2C6A6 to the final ret). The blocks are in Body_*.cpp, one file per
 * address range; inside a range the original jumps are gotos.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_BODY_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_BODY_HPP

#include "engine/gfxengine/camera/CameraBodyState.hpp"

namespace engine::gfxengine::camera {

/* One landscape draw after the view setup: the state of the original's stack and registers, and its blocks. A block
 * method starts at addr (a block of its address range) and returns the address of the next block, or 0 when the draw has
 * returned (the value is in the state). No block calls another: Run is the loop, so the stack depth is constant. */
class CameraBody {
public:
    CameraBodyState &State() { return state_; }

    /* runs the blocks from addr until the draw returns; returns the draw's result */
    bool Run(uint32_t addr);

private:
    uint32_t BeginColumn(uint32_t addr);          /* [0x18C2C6A6, 0x18C2CC40) rows of a column, first corner tile */
    uint32_t SampleCorners(uint32_t addr);        /* [0x18C2CC40, 0x18C2CF1E) the next two corner tiles */
    uint32_t SelectFirstTexture(uint32_t addr);   /* [0x18C2CF1E, 0x18C2D362) */
    uint32_t EmitFirstTriangle(uint32_t addr);    /* [0x18C2D362, 0x18C2DA8A) */
    uint32_t SelectSecondTexture(uint32_t addr);  /* [0x18C2DA8A, 0x18C2DD80) */
    uint32_t EmitSecondTriangle(uint32_t addr);   /* [0x18C2DD80, 0x18C2E80C) and the advance to the next cell */

    CameraBodyState state_;
};

} // namespace engine::gfxengine::camera

#endif
