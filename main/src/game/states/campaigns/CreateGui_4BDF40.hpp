/* game/states/campaigns/CreateGui_4BDF40.hpp - the GUI engine set-up 0x4BDF40 (stdcall, one argument: the GUI set; ret 4).
   Owner not known: a free function. It is the shared body S4R_CreateGuiEngineWith with dialog 10 and the Add-On briefing's
   dialog procedure (0x52FC70). */
#ifndef S4R_CREATEGUI_4BDF40_HPP
#define S4R_CREATEGUI_4BDF40_HPP

#include "msvc6.h"

namespace game {
namespace states {
namespace campaigns {

/* 0x4BDF40 (stdcall, one stack argument: the GUI set; ret 4): false when a GUI engine exists already, otherwise creates it
   with dialog 10 and procedure 0x52FC70 and resizes it to the window. */
bool CC_STDCALL S4R_CreateGui_4BDF40(void *guiSet);

}
}
}

#endif
