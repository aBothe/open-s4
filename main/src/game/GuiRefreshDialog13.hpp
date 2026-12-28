/* game/GuiRefreshDialog13.hpp - GUI refresh of dialog 0x13 (the panel whose refresh function is 0x52B670; see GuiRefreshDialog13.cpp).
   A free function, as GuiRefreshBuildings.hpp: no owner class is known. cdecl without arguments; the caller pops nothing. */
#ifndef S4R_GUIREFRESHDIALOG13_HPP
#define S4R_GUIREFRESHDIALOG13_HPP

#include "msvc6.h"

/* 0x52B670 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the flag byte 0xA094F0 is set
   to 1 for the image call, the image 0x452 and the text 0x44C are set from the two state bytes 0x794AC1 and 0x794AC0, the count 0x794AC8
   is shown as "%u" on 0x44D, the count 0x794AC7 as "+%u" on 0x44E (visible when above 0, hidden otherwise), 0x453 follows the byte
   0x794AC2, the slider 0x471 is set from 0x794AC6 (0xFF hides it), 0x44B is selected when 0x794AC4 is zero and shown from 0x794AC3, the
   five rows at 0x794ACC and the ten rows at 0x794AD6 fill their control pairs (tables 0x5FB18C and 0x5FB1B4), control 0x472 is shown for
   0x794AC0 equal to 0x15 or 0x16, and it is selected and the pending select flag (PendingSelectFlag, 0xA094F1) cleared when that flag is nonzero. The flag 0xA094F0 is
   cleared at the end. */
void CC_CDECL S4R_RefreshDialog13Panel(void);

namespace GuiRefreshDialog13 {

/* 0x00A094F0 */
inline uint8_t &Dialog13BusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094F0)); }

} /* namespace GuiRefreshDialog13 */

#endif
