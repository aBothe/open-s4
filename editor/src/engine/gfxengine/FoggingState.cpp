/* FoggingState.cpp - see FoggingState.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/FoggingState.hpp"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/RowRange.hpp"

namespace engine::gfxengine {

/* 0x18C07CA0 */
void FoggingState::SetUpdateMode(uint32_t mode)
{
    Unk18CA11F4() = 0xF;
    UpdateMode() = mode;
}

/* 0x18C07C40: the step and the fixed value -50000 are stored first; when the step is unchanged the function ends.
 * Otherwise the redraw row range widens to the fogging range (signed compares), the step is kept and the redraw is
 * requested. */
void FoggingState::SetFadingStep(int32_t step)
{
    Unk18CA11F4() = step;
    UpdateMode() = 0xFFFF3CB0u;
    if (step == LastFadingStep())
        return;
    const RowRange &fogging = RowRange::Fogging();
    RowRange &redraw = RowRange::DeltaRedraw();
    if (fogging.first < redraw.first)
        redraw.first = fogging.first;
    if (fogging.last > redraw.last)
        redraw.last = fogging.last;
    LastFadingStep() = step;
    DeltaRows::Changed() = 1;
}

} // namespace engine::gfxengine
