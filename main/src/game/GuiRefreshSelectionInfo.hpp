/* game/GuiRefreshSelectionInfo.hpp - refresh of the selection info panel (dialog 0x14, the panel of object type 8 in the handler's
   table). Free function: the owner is a guess from the globals it reads (0x7944B0 .. 0x7944C0, written by the function 0x439AB0 from the
   selected object), see GuiRefreshSelectionInfo.cpp. */
#ifndef S4R_GUIREFRESHSELECTIONINFO_HPP
#define S4R_GUIREFRESHSELECTIONINFO_HPP

#include "msvc6.h"

/* 0x52CA20 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA094F8 is set,
   dialog 0x14 gets the statistic image (control 0x572), the type text (0x56E), the number of 0x7944B8 (0x56F), the "+n" text and the
   visibility of 0x570, the tooltip and images of the row 0x7944BC (0x574, 0x575), the font of 0x574 or 0x575 by the sign of 0x7944BD,
   the checkbox 0x56D, the visibility of 0x56D and 0x573, the number 0x7944C0 (0x577); the flag is cleared. */
void CC_CDECL S4R_RefreshSelectionInfo(void);

namespace GuiRefreshSelectionInfo {

/* 0x00A094F8 */
inline uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094F8)); }

} /* namespace GuiRefreshSelectionInfo */

#endif
