/* game/GuiRefreshDialog11.hpp - GUI refresh function of dialog 0xB (see GuiRefreshDialog11.cpp). A free function: no owner class is
   known; it reads the row records at 0x793FB4 like the other row refreshes of GuiRefreshDialogs.cpp. */
#ifndef S4R_GUIREFRESHDIALOG11_HPP
#define S4R_GUIREFRESHDIALOG11_HPP

#include "game/InGameDialogState.hpp"
#include "game/info/SBuildingMenu.hpp"
#include "msvc6.h"

/* 0x555CA0 (cdecl, no arguments; plain ret): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA18210 is
   set, control 0x1CA of dialog 0xB is selected with the inverse of the byte 0x793FB1, then the ten row records at 0x793FB4 (key, value1,
   value2) whose key is one of the 15 keys of the switch are shown with S4R_SetRowValueTextsDialog11 on their pair of controls; other keys
   are skipped. The busy flag is cleared. Called through kSubTypeRefresh (CGuiEventHandler_Panels.cpp), directly from 0x555F30 (the
   procedure of dialog 0xB, which does not read eax after the call) and from 0x5619DE (the tail of 0x5618F0, which ends with ret 4). The
   original leaves an undefined value in eax; no caller found reads it. */
void CC_CDECL S4R_RefreshDialog11Rows(void);

namespace GuiRefreshDialog11 {

/* 0x00793FB1 */
inline uint8_t &Byte793FB1() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::SBuildingMenu::s_instance) + 0x9u)); }

} /* namespace GuiRefreshDialog11 */

namespace GuiRefreshDialog11 {

/* 0x00A18210 */
inline uint8_t &Byte18210() { return ::game::InGameDialogState::Instance().dialog11Busy; }

} /* namespace GuiRefreshDialog11 */

#endif
