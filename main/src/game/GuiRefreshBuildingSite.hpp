/* game/GuiRefreshBuildingSite.hpp - GUI refresh function of the building site statistic (dialog 0xE; see GuiRefreshBuildingSite.cpp).
   A free function, as GuiRefreshBuildings.hpp. */
#ifndef S4R_GUIREFRESHBUILDINGSITE_HPP
#define S4R_GUIREFRESHBUILDINGSITE_HPP

#include "msvc6.h"

/* 0x527850 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA094D0 is set,
   the image of the site (0x5706B0 with the race and the type, control 0x1A4), the text of the type (0x571A90, control 0x198), the signed
   count 0x794B00 as "%u" (control 0x199), the signed count 0x794AFF as "+%u" and visible above 0 (control 0x19A; hidden otherwise), then
   the three material gap rows (0x794B04..0x794B09) and the three pile rows (0x794B0A..0x794B0F), each with text, image, tooltip and
   font, then the slider 0x1A2 (byte 0x794AFE), the visibility of control 0x195 (byte 0x794AFD), the selection of control 0x197 (inverse
   of byte 0x794AFC) and of control 0x1A1 (byte 0x794B10). The busy flag is cleared. */
void CC_CDECL S4R_RefreshBuildingSitePanel(void);

namespace GuiRefreshBuildingSite {

/* 0x00A094D0 */
inline uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094D0)); }

} /* namespace GuiRefreshBuildingSite */

#endif
