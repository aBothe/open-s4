/* game/GuiRefreshBuildings.hpp - GUI refresh functions of the building statistics (the eye catcher statistic of dialog 0xF; see
   GuiRefreshBuildings.cpp). Free functions, as GuiRefresh.hpp. All are cdecl without arguments. */
#ifndef S4R_GUIREFRESHBUILDINGS_HPP
#define S4R_GUIREFRESHBUILDINGS_HPP

#include "msvc6.h"

/* 0x5281C0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the image of the statistic
   (0x5706B0 with the race and type bytes, control 0x1D6), the text of the type (0x571A90, control 0x1D3), the signed count 0x794658
   as "%u" (control 0x1D4), the signed count 0x794657 as "+%u" when above 0 (control 0x1D5, visible then; hidden otherwise), the flag
   byte 0x794652 as visibility of control 0x1D7, and for types 0x28, 0x29 and 0x2A the free count 0x79465B as "%u" (control 0x1D8). */
void CC_CDECL S4R_RefreshEyeCatcherStats(void);

#endif
