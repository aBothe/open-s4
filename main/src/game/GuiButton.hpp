/* game/GuiButton.hpp - the control numbers of the game's GUI buttons. Each dialog has its own numbers, also for buttons that do the
   same, so a name starts with its panel. The names follow the game's tooltips, except where said.
   Trade: dialog 0x11, the panel of a marketplace. */
#pragma once

namespace game {

enum class GuiButton : int {
    TradeNextBuilding     = 0x401, /* "Next" */
    TradeCrushBuilding    = 0x402, /* "Crush building" */
    TradeStopProduction   = 0x403, /* "Stop Production"; shown selected while the building is stopped */
    TradeCargoSidebarMenu = 0x421, /* not seen on screen: named after the trade info it opens; hidden in the game modes 1 and 3 */
    TradeGoodsSidebarMenu = 0x424, /* "Sidebar menu": the goods to send */
    TradeSetTarget        = 0x425, /* "Set Target" */
};

} /* namespace game */
