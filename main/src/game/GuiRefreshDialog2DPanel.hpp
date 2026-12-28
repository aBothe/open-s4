/* game/GuiRefreshDialog2DPanel.hpp - the refresh of dialog 0x2D (the panel of object type 18): the percent rows, the two count texts and the
   enable and select state of control 0x5A4. A free function: the owner is a guess from the dialog number. */
#ifndef S4R_GUIREFRESHDIALOG2DPANEL_HPP
#define S4R_GUIREFRESHDIALOG2DPANEL_HPP

#include "msvc6.h"

/* 0x52D170 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the nine percent rows of the
   three groups (S4R_RefreshPercentRow2D on the rows at 0x794A28.., 0x794A4C.. and 0x794A70.., with the controls of the pairs at 0x5FBE1C..),
   then the rows at 0x794A94 (controls 0x58D, 0x59C) and 0x794AA0 (0x5A2, 0x5A3). When both dwords of the row at 0x794AA0 are zero, the
   pending flag 0xA094FF sends two messages (0x1CC as CEvn_Logic, then 0x260) and is cleared, and control 0x5A4 is disabled; otherwise it
   is enabled. The row select flag 0xA09500 clears when control 0x5A4 is disabled, and selects 0x5A4 when set. Texts "%u%%" of 0x794AAC on
   0x5A5 and of 0x794AB0 on 0x58E, "%u" of 0x794AB4 on 0x5A8. The original's SEH frame holds only trivial event objects (nothing to unwind). */
void CC_CDECL S4R_RefreshDialog2DPanel(void);

namespace GuiRefreshDialog2DPanel {

/* 0x00A094FF */
inline uint8_t &PendingMessageFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094FF)); }

} /* namespace GuiRefreshDialog2DPanel */

namespace GuiRefreshDialog2DPanel {

/* 0x00A09500 */
inline uint8_t &RowSelectFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A09500)); }

} /* namespace GuiRefreshDialog2DPanel */

#endif
