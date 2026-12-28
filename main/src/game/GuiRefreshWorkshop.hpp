/* game/GuiRefreshWorkshop.hpp - GUI refresh of the workshop panel (dialog 0x18; see GuiRefreshWorkshop.cpp). Free function, as
   GuiRefreshBuildings.hpp. Reached from the panel dispatcher table of CGuiEventHandler_Panels.cpp (type 9, kTypeRefresh). */
#ifndef S4R_GUIREFRESHWORKSHOP_HPP
#define S4R_GUIREFRESHWORKSHOP_HPP

#include "msvc6.h"

/* 0x52C0B0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C; eax 0). Otherwise it fills dialog 0x18
   from the info record CVehicleProductionInfo (0x794698, see CWorkshopBuildingRole::Slot22). The value returned is the low byte of the
   eax the original leaves: 1 when the pending select flag (PendingSelectFlag, 0xA094F1) selected control 0x565 and the select succeeded, else 0. Two direct callers
   pass it on: the dispatcher at 0x52C4BE (which returns its own bool) and the ret 4 wrapper at 0x561972 (which returns eax). */
int32_t CC_CDECL S4R_RefreshWorkshopPanel(void);

namespace GuiRefreshWorkshop {

/* 0x00A094F4 */
inline uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094F4)); }

} /* namespace GuiRefreshWorkshop */

#endif
