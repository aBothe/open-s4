/* game/GuiRefreshPanels.hpp - GUI refresh function of dialog 0x2E (GuiEngine2 enable, select and value texts). A free function: the
   original code belongs to no class that is known. The owner of the records at 0x794830 is not known, see GuiRefreshPanels.cpp. */
#ifndef S4R_GUIREFRESHPANELS_HPP
#define S4R_GUIREFRESHPANELS_HPP

#include "game/InGameDialogState.hpp"
#include "game/info/CWeaponSideBarInfo.hpp"
#include "msvc6.h"

/* 0x5530C0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA18140 is set,
   control 0x6F2 of dialog 0x2E is selected when the byte 0x794830 is 0, then the four 12-byte records at 0x794834 (code byte, value dword)
   are applied: the codes 3, 5, 6, 8, 0x22 and 0x26 enable two controls each with the byte 0x794830 and show the value with
   S4R_SetValueTextDialog2E on one control; other codes do nothing. The busy flag is cleared. */
void CC_CDECL S4R_RefreshDialog2EEnables(void);

namespace GuiRefreshPanels {

/* 0x00A18140 */
inline uint8_t &Dialog2EBusyFlag() { return ::game::InGameDialogState::Instance().dialog2EBusy; }

} /* namespace GuiRefreshPanels */

namespace GuiRefreshPanels {

/* 0x00794830 */
inline uint8_t &Dialog2EFlag() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CWeaponSideBarInfo::Instance()) + 0x8u)); }

} /* namespace GuiRefreshPanels */

#endif
