/* game/GuiRefreshDialog38.hpp - GUI refresh function of dialog 0x38 (see GuiRefreshDialog38.cpp). A free function: no owner class is
   known; it reads the eight records at 0x7941B0 that the other refreshes of the game write. */
#ifndef S4R_GUIREFRESHDIALOG38_HPP
#define S4R_GUIREFRESHDIALOG38_HPP

#include "msvc6.h"

/* 0x552310 (cdecl, no arguments; plain ret, the switch table at 0x5524C8): nothing when the GUI engine does not exist (0xA32A0C).
   Otherwise, for the eight records of 16 bytes at 0x7941B0 (kind at +0, value1 at +4, value2 at +0xC): both values are printed with
   "%u" (0x62CC14). When the kind is 0..7, value1 is the text of control 0x3AC + kind and value2 the text of control 0x3B4 + kind on
   dialog 0x38. Other kinds set nothing. Called through kTypeRefresh (CGuiEventHandler_Panels.cpp). The eax left after the last
   SetText is not reproduced; the callers checked do not read it. */
void CC_CDECL S4R_RefreshDialog38Texts(void);

#endif
