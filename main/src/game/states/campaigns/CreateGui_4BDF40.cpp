/**
 * @file CreateGui_4BDF40.cpp
 * @brief S4R_CreateGui_4BDF40 (0x4BDF40, stdcall, ret 4; CreateGui_4BDF40.hpp)
 * @details
 *   Listing (verified): the first thing is the check that no GUI engine exists (IGuiEngine current, 0x78 version check
 *   through GetGuiInterfaceVersion; a wrong version shows the message box and stops). The engine is created with game_new(1)
 *   and its ctor, then Init(gfx engine, gfx manager, guiSet, dialog 10, procedure 0x52FC70, language). The window origin and size
 *   are resolved (ClientToScreen, then GetWindowRect when fullscreen, GetClientRect otherwise) and Resize follows.
 *   Those steps are exactly S4R_CreateGuiEngineWith (CStateMainMenu.cpp), so this is that body with its arguments.
 */
#include "msvc6.h"
#include "engine/GuiDialog.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateAOBriefing.hpp"
#include "game/states/campaigns/CreateGui_4BDF40.hpp"

namespace game {
namespace states {
namespace campaigns {

/* 0x4BDF40: dialog 10 with the Add-On briefing's procedure (0x52FC70, CStateAOBriefing::DialogProc). The argument is the GUI set;
 * the result is al (false when the engine exists or the version differs, true after Resize). */
bool CC_STDCALL S4R_CreateGui_4BDF40(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, engine::GuiDialog::Dialog0A, &::game::states::addons::CStateAOBriefing::DialogProc);
}

}
}
}
