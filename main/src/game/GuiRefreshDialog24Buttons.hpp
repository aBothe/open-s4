/* game/GuiRefreshDialog24Buttons.hpp - the refresh of the buttons of dialog 0x24 (the in-game panel), from the fields of the game state. A free
   function: the owner of dialog 0x24 is a guess. */
#ifndef S4R_GUIREFRESHDIALOG24BUTTONS_HPP
#define S4R_GUIREFRESHDIALOG24BUTTONS_HPP

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

/* 0x564DD0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA30CA0 is set;
   the game state (0xA32A04, read without a null check as the original does) gives the enable flags of the buttons 0x490..0x496 and
   0x481..0x48B of dialog 0x24 (fields +0xF4, +0xF5, +0xFC, +0xFD, +0x104, +0x105, +0x10C, +0x10D), the buttons 0x481..0x483, 0x48D..0x48F
   are disabled when the dword +0xEC is below 1, 2 or 3, the radio group 0x48E is reset and the select of 0x48D, 0x48E or 0x48F follows the
   dword +0xE8 (2, 3, other); then the select flags of 0x495 or 0x494 (by +0xF8), 0x496 (by +0x108), 0x491 or 0x490 (by +0xF0) and 0x493 or 0x492
   (by +0x100) are set with SelectControl, after the radio groups 0x494, 0x490 and 0x492 are reset. The busy flag is cleared. */
void CC_CDECL S4R_RefreshDialog24Buttons(void);

namespace GuiRefreshDialog24Buttons {

/* 0x00A30CA0 */
inline uint8_t &Dialog24BusyFlag() { return ::game::InGameDialogState::Instance().dialog24Busy; }

} /* namespace GuiRefreshDialog24Buttons */

#endif
