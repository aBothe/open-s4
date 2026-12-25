/* game/GuiRefreshDialog1A.hpp - GUI refresh of dialog 0x1A (the entry panel of the table at 0x7943A0: sliders, images and texts). A free
   function: the owner is not known, see GuiRefreshDialog1A.cpp. */
#ifndef S4R_GUIREFRESHDIALOG1A_HPP
#define S4R_GUIREFRESHDIALOG1A_HPP

#include "msvc6.h"

/* 0x55D780 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise eight controls of dialog 0x1A
   (0x308, 0x309, 0xB40, 0x30A .. 0x30E) are enabled when the count at 0x7943A0 is above 0. Then five entries (i = 0..4, pairs of dwords
   at 0x7943A8 + 8i): for an entry below the count, the value (dword at 0x7943AC + 8i) is kept in 0xA1823C[i] and the controls of the
   entry get their images (0x571720 of the owner at 0x7943A4 and the kind, image2 0), their text (0x571A90) and their visibility, and the
   slider of control 0x66173C[i] is set to the value. Otherwise the entry's controls 0x661764[i], 0x661728[i], 0x66173C[i] and
   0x661750[i] are hidden and the slider is set to 0. */
void CC_CDECL S4R_RefreshDialog1ASliders(void);

#endif
