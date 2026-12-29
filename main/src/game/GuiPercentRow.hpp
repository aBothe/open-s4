/* game/GuiPercentRow.hpp - one row of a GuiEngine2 dialog: a slider that shows a percentage and a text that shows a count. The rows
 * are the 12-byte entries of the tables at 0x794A4C and 0x794558 (drawn by S4R_RefreshPercentRow2D and 2C, GuiRefresh.hpp).
 * Field names are guesses from the calls. */
#ifndef S4R_GUIPERCENTROW_HPP
#define S4R_GUIPERCENTROW_HPP

#include <stdint.h>

namespace game {

struct GuiPercentRow {
    int32_t part;  /* +0: the slider shows part * 100 / (part + rest) */
    int32_t rest;  /* +4: the other part of the sum */
    int32_t count; /* +8: printed as an unsigned number; zero or less hides the row */
};
static_assert(sizeof(GuiPercentRow) == 0xC, "GuiPercentRow");

} /* namespace game */

#endif
