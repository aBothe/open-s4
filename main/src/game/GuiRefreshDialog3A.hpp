/* game/GuiRefreshDialog3A.hpp - GUI refresh function of dialog 0x3A (see GuiRefreshDialog3A.cpp). A free function: the dialog is opened
   by CGuiEventHandler (case 4, procedure 0x55C0B0); the owner of the records is CStateGame (0xA32A04), read as the original does. */
#ifndef S4R_GUIREFRESHDIALOG3A_HPP
#define S4R_GUIREFRESHDIALOG3A_HPP

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

/* 0x55BE50 (cdecl, no arguments; plain ret): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA18220 is
   set; a negative selected index of CStateGame (+0x154) becomes 0. Then the eight rows of dialog 0x3A (four dwords at 0x661668: label,
   select, icon, icon2) are refreshed. A row whose index is not below the count (+0x150) hides its four controls. Any other row shows
   them, sets its text (record string), its icon (table 0x6616E8 by the record's +0x10), its font (0xD when the record's +0x19 byte is
   set, else 0xB), its second icon (table 0x661708 by +0x14), and selects its control with the record's +0x18 byte. A row that is not
   the selected one and has an icon2 index of 2 or less sets the flag; any other row disables and hides its select control. The footer
   controls 0x24B, 0x24C and 0x24D of dialog 0x3A get the flag as their enable state. The busy flag is cleared. The records are the
   0x1C-byte entries at +0x158 of CStateGame (CStateGame::Records158). Called from RefreshInfoPanel (CGuiEventHandler_Panels.cpp) and from
   the dialog 0x3A procedure 0x55C0B0 (its call is at 0x55C114). */
void CC_CDECL S4R_RefreshDialog3ARows(void);

namespace GuiRefreshDialog3A {

/* 0x00A18220 */
inline uint8_t &Dialog3ABusyFlag() { return ::game::InGameDialogState::Instance().dialog3ABusy; }

} /* namespace GuiRefreshDialog3A */

#endif
