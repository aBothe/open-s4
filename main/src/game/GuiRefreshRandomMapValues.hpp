/* game/GuiRefreshRandomMapValues.hpp - the value refresh of the random map parameters dialog after an arrow (0x5478F0).
   A free function: see GuiRefreshRandomMapValues.cpp. */
#ifndef S4R_GUIREFRESHRANDOMMAPVALUES_HPP
#define S4R_GUIREFRESHRANDOMMAPVALUES_HPP

#include "msvc6.h"

/* 0x5478F0 (cdecl, no arguments; ret 0): the control 0x7D6 is set up with images, the flags of the add-on objects are sent as the
   events 0x4B and 0x4C (only with the event engine), and the texts of the dialog are set from the state block (the minerals, the cycle,
   the name, the map size, unk14, the land mass, the seed, the mineral resources, and the preview text when the flag 0xA171D0 is set). The last call of
   the original is the counts refresh 0x5477D0 (S4R_RefreshRandomMapCounts, GuiRefresh.hpp). */
void CC_CDECL S4R_RefreshRandomMapParameterValues(void);

#endif
