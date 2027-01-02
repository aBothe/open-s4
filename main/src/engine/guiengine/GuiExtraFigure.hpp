/* GuiExtraFigure.hpp - not in the original: one figure that a dialog draws beside the ones of its GUI set, with a count and a
 * health bar under it that are copies of the controls of another row (GuiRenderDialog::SetExtraFigure). */
#pragma once

#include <stdint.h>

namespace engine::guiengine {

struct GuiExtraFigure {
    const uint16_t *pixels; /* width * height pixels in the surface's format, 0 is transparent */
    uint16_t x, y;          /* in the dialog */
    uint16_t width, height;
    int32_t countControl;   /* the count text and the bar of the row that is copied */
    int32_t barControl;
    int32_t shiftX;         /* how far to the right of that row the copies are drawn */
    int32_t count;          /* 0 or less: nothing is drawn */
    int32_t value;          /* of the bar, 0..100 */
};

} /* namespace engine::guiengine */
