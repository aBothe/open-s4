/* TextMetrics.hpp - text measuring of GuiEngine2 (0x18807F80), on a memory DC with the GUI font. */
#ifndef S4R_GUI_TEXTMETRICS_HPP
#define S4R_GUI_TEXTMETRICS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

struct TextMetrics {
    /* 0x18807F80 (cdecl, 5 args): measures the text with font template `font`. `skip` chars are skipped first (when non-zero),
     * `maxChars` limits the count (negative: no limit). The size of the text goes to `size`. False when no DC can be made. */
    static bool Measure(int32_t font, const char *text, SIZE *size, int32_t skip, int32_t maxChars);
};

} /* namespace engine::guiengine */

#endif
