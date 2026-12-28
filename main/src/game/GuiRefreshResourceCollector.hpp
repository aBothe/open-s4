/* game/GuiRefreshResourceCollector.hpp - GUI refresh of dialog 0x12 (the resource collector panel, type 2 of the table kTypeRefresh in
   CGuiEventHandler_Panels.cpp; see GuiRefreshResourceCollector.cpp). A free function, as GuiRefresh.hpp. */
#ifndef S4R_GUIREFRESHRESOURCECOLLECTOR_HPP
#define S4R_GUIREFRESHRESOURCECOLLECTOR_HPP

#include "msvc6.h"

/* 0x52AF70 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA094EC is set,
   the statistic image and type text of the record 0x793F20 are set (controls 0x445 and 0x43F), the count 0x793F30 as "%u" on control
   0x440, the count 0x793F2F as "+%u" on control 0x441 (visible when the byte 0x794657 is above 0, hidden otherwise), the enable, slider,
   selection and visibility controls 0x446, 0x448, 0x43C, 0x43E from their bytes, and for the index 0x793F34 above 0 the value 0x793F35 as
   "%u" on control 0x443, the image of the index on control 0x442 with its tooltip; the two are hidden otherwise. The busy flag is cleared. */
void CC_CDECL S4R_RefreshResourceCollectorPanel(void);

namespace GuiRefreshResourceCollector {

/* 0x00A094EC */
inline uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A094EC)); }

} /* namespace GuiRefreshResourceCollector */

#endif
