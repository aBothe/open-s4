/*
 * DeltaBody.hpp - the landscape delta draw, 0x18C25610 ("RenderLandscapeDelta"): it redraws the cells marked as changed.
 * The blocks are in DeltaBody_*.cpp, one file per address range; inside a range the original jumps are gotos.
 */
#ifndef S4R_ENGINE_GFXENGINE_DELTA_DELTABODY_HPP
#define S4R_ENGINE_GFXENGINE_DELTA_DELTABODY_HPP

#include "engine/gfxengine/delta/DeltaBlock.hpp"
#include "engine/gfxengine/delta/DeltaBodyState.hpp"

namespace engine::gfxengine::delta {

/* One delta draw. A block method starts at addr (a block start of its range) and returns the address of the next block,
 * or 0 when the draw has returned (the value is in state_.result). No block calls another: Run is the loop. */
class DeltaBody {
public:
    /* 0x18C25610: cdecl, the two arguments of the original */
    static bool __cdecl Draw(uint32_t arg1, uint32_t arg2);

private:
    DeltaBlock Prologue(DeltaBlock addr);   /* [0x18C25610, 0x18C258C0) */
    DeltaBlock BeginCell(DeltaBlock addr);   /* [0x18C258C0, 0x18C25D38) */
    DeltaBlock SelectFirstTexture(DeltaBlock addr);   /* [0x18C25D38, 0x18C263A4) */
    DeltaBlock EmitFirstTriangle(DeltaBlock addr);   /* [0x18C263A4, 0x18C26AAA) */
    DeltaBlock SelectSecondTexture(DeltaBlock addr);   /* [0x18C26AAA, 0x18C26DB0) */
    DeltaBlock EmitSecondTriangle(DeltaBlock addr);   /* [0x18C26DB0, 0x18C2774A) */

    DeltaBodyState state_{};
};

} // namespace engine::gfxengine::delta

#endif
