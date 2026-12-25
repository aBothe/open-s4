/* game/GuiRefreshDialog20.hpp - GUI refresh of dialog 0x20 (the panel of the type 31 in CGuiEventHandler_Panels.cpp). A free function:
   no owner class is known for its values. */
#ifndef S4R_GUIREFRESHDIALOG20_HPP
#define S4R_GUIREFRESHDIALOG20_HPP

#include "msvc6.h"

/* 0x55CE70 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the controls 0x2F3..0x2F7 are
   enabled with the byte 0x793FA4. Then the values of the dwords 0x793F78..0x793FA0 are shown: 0x2F0, 0x2FE and 0x2FF as "%u" when above 0
   (hidden otherwise), 0x2FA and 0x2FB as "%u" and 0x304 and 0x305 as "+%d" (a value below 0 as "%d"), both shown; 0x306 and 0x307 as
   "%d" without visibility change. The images of 0x2F1 (byte 0x793F9C: 0x1BB, else 0x1F6) and 0x2F2 (byte 0x793F8C: 0x1B5, else 0x1F4). */
void CC_CDECL S4R_RefreshDialog20Values(void);

#endif
