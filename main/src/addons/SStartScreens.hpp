/* addons/SStartScreens.hpp - the start screens' GUI set, loaded from "Menu\GUISetStartscreens.dat" */
#ifndef S4R_SSTARTSCREENS_HPP
#define S4R_SSTARTSCREENS_HPP

#include "msvc6.h"

namespace addons {
struct SStartScreens {
    /* 0x7B875C: the GUI set of the start screens (menu, video and add-on start screens); NULL when not loaded */
    static void *&GuiSet() { return GAME_VAR(void *, EXE_ADDRESS(0x007B875C)); }
};
}

#endif
