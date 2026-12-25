/*
 * Body.hpp - the body of the landscape draw (0x18C23568 to the final ret). The blocks are in Body_*.cpp, one file per
 * address range; inside a range the original jumps are gotos.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_BODY_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_BODY_HPP

#include "engine/gfxengine/landscape/BodyBlock.hpp"
#include "engine/gfxengine/landscape/BodyState.hpp"

namespace engine::gfxengine::landscape {

/* One landscape draw after the view setup: the state of the original's stack and registers, and its blocks. A block
 * method starts at addr (a block of its address range) and returns the address of the next block, or 0 when the draw has
 * returned (the value is in the state). No block calls another: Run is the loop, so the stack depth is constant. */
class Body {
public:
    BodyState &State() { return state_; }

    /* runs the blocks from addr until the draw returns; returns the draw's result */
    bool Run(BodyBlock addr);

private:
    BodyBlock BeginColumn(BodyBlock addr);          /* [0x18C23568, 0x18C23ADB) rows of a column, first corner tile */
    BodyBlock SampleCorners(BodyBlock addr);        /* [0x18C23ADB, 0x18C23DB9) the next two corner tiles */
    BodyBlock SelectFirstTexture(BodyBlock addr);   /* [0x18C23DB9, 0x18C24203) */
    BodyBlock EmitFirstTriangle(BodyBlock addr);    /* [0x18C24203, 0x18C2492B) */
    BodyBlock SelectSecondTexture(BodyBlock addr);  /* [0x18C2492B, 0x18C24C21) */
    BodyBlock EmitSecondTriangle(BodyBlock addr);   /* [0x18C24C21, 0x18C255D2) and the advance to the next cell */

    BodyState state_;
};

} // namespace engine::gfxengine::landscape

#endif
