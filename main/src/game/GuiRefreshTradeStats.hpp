/* game/GuiRefreshTradeStats.hpp - GUI refresh of the trade statistic panel (0x52A450, dialog 0x11; see GuiRefreshTradeStats.cpp).
   A free function, as GuiRefresh.hpp. cdecl, no arguments, ret 0. */
#ifndef S4R_GUIREFRESHTRADESTATS_HPP
#define S4R_GUIREFRESHTRADESTATS_HPP

#include "msvc6.h"

/* 0x52A450 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy byte 0xA094E4 is
   set to 1 while the panel is refreshed and cleared again at every exit. The statistic block of CTradingBuildingRole (race 0x794669,
   type 0x794668, counts 0x79466F and 0x794670, flags 0x79466A..0x79466C) fills dialog 0x11: the image (0x5706B0) and the type text
   (0x571A90) on controls 0x409 and 0x404, the counts as "%u" on 0x405 and "+%u" on 0x406 (visible above 0), control 0x403 selected
   when the working flag is 0, then 15 trade pairs (kind, value) at 0x794674 each fill one control pair of the table at 0x5FA8B4. The
   last step enables or shows 0x421 and 0x424 by the game mode (+0x290 of CGameSettings) and the type. */
void CC_CDECL S4R_RefreshTradeStatPanel(void);

namespace GuiRefreshTradeStats {

/* 0x00A094E4 */
inline uint8_t &TradeStatsBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094E4)); }

} /* namespace GuiRefreshTradeStats */

#endif
