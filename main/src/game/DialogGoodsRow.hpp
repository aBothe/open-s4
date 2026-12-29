/* game/DialogGoodsRow.hpp - DialogGoodsRow: one row of the two goods tables of the in-game dialogs 0x35 and 0x36 (16 bytes; the
   names are guesses from the refreshes) */
#ifndef S4R_DIALOGGOODSROW_HPP
#define S4R_DIALOGGOODSROW_HPP

#include <stdint.h>

namespace game {

struct DialogGoodsRow {
    int32_t category;      /* 0 to 3, the button that shows the row */
    int32_t control;       /* the control of the value */
    int32_t secondControl; /* -1 when the row has no second control */
    int32_t value;         /* what the refresh shows */
};

} // namespace game

#endif
