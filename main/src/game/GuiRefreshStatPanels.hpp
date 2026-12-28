/* game/GuiRefreshStatPanels.hpp - GUI refresh functions of the building statistic panels of the storage (dialog 0x17) and of the barracks
   (dialog 0x16); see GuiRefreshStatPanels.cpp. Free functions, as GuiRefreshBuildings.hpp. Both are cdecl without arguments. */
#ifndef S4R_GUIREFRESHSTATPANELS_HPP
#define S4R_GUIREFRESHSTATPANELS_HPP

#include "msvc6.h"

/* 0x52E060 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy byte 0xA09508 is set,
   the image of the statistic (0x5706B0 with the race and type of CStorageBuildingRole, control 0x64E), the type text (0x571A90, control
   0x648), the signed count 0x7945A8 as "%u" (control 0x649), the signed count 0x7945A7 as "+%u" above 0 (control 0x64A; shown then, hidden
   otherwise), the control 0x647 selected when the working byte is 0 and shown when the byte 0x7945A3 is set; then the ten pairs at 0x7945AC
   (key byte, amount byte) fill the rows of 0x5FC368 (text control, image control); the busy byte is cleared, and control 0x657 is selected
   when the pending byte 0xA0950B was set (the byte is cleared then). */
void CC_CDECL S4R_RefreshStorageStats(void);

/* 0x526F00 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy byte 0xA094CC is set,
   the image of the statistic (0x5706B0, control 0x151), the type text (0x571A90, control 0x14B), the counts 0x794240 ("%u", control 0x14C) and
   0x79423F ("+%u" above 0, control 0x14D), the control 0x14A selected when the working byte is 0 and shown when the byte 0x79423B is set;
   controls 0x14F and 0x14E are hidden; then the five pairs at 0x794244 (key byte, amount byte) fill the rows of 0x5F9898; the busy byte is
   cleared, and control 0x158 is selected when the pending select flag (PendingSelectFlag, 0xA094F1) was set (the flag is cleared then). */
void CC_CDECL S4R_RefreshBarracksStats(void);

namespace GuiRefreshStatPanels {

/* 0x00A094CC */
inline uint8_t &BarracksBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094CC)); }

} /* namespace GuiRefreshStatPanels */

namespace GuiRefreshStatPanels {

/* 0x00A09508 */
inline uint8_t &StorageBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A09508)); }

} /* namespace GuiRefreshStatPanels */

namespace GuiRefreshStatPanels {

/* 0x00A0950B */
inline uint8_t &StoragePendingFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A0950B)); }

} /* namespace GuiRefreshStatPanels */

#endif
