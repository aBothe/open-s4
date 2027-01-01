// engine/IGuiEngine_CreateCurrent.cpp - IGuiEngine::CreateCurrent, the creation of the global GuiEngine2 interface.
// 0x4D70A0 (dialog procedure 0x543DB0) and 0x4DF110 (dialog procedure 0x549870, the Mission CD 3 procedure) have the same
// listing apart from that procedure. Both are stdcall, one argument (the GUI set), ret 4, the result is al.
// The original has an exception frame whose one unwind action frees the new block when the constructor throws.
#include "msvc6.h"
#include "util/Traces.hpp"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "util/MessageBox.hpp"
#include "util/SAppGlobals.hpp"
#include "game/states/campaigns/CStateMD2Briefing.hpp"
#include "game/states/campaigns/CStateXMD3Briefing.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"
#include "engine/GuiDialog.hpp"

using engine::gfxengine::opengl::VirtualScreen;

namespace engine {

namespace {
/* the interface version GetGuiInterfaceVersion must return (0x78) */
constexpr unsigned kGuiInterfaceVersion = 0x78;
/* the dialog id of the GUI set that the original passes to Init (10) */
constexpr engine::GuiDialog kGuiSetDialog = engine::GuiDialog::Dialog0A;
} /* namespace */

/* 0x4D70A0 and 0x4DF110 (stdcall, one argument: the GUI set; ret 4; returns al) */
bool IGuiEngine::CreateCurrent(void *guiSet, GuiDialogProc proc)
{
    if (Current() != nullptr)
        return false;
    if (engine::IGuiEngine::InterfaceVersion() != kGuiInterfaceVersion) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Wrong version of GUI engine!", "Error:", 0x30);
        S4R_Trace("Wrong version of GUI engine!");
        return false;
    }

    /* the block is allocated before the constructor: a throw from the constructor frees it (the original's unwind action) */
    void *block = msvc6::OperatorNew(1); /* one byte: IGuiEngine has no fields */
    IGuiEngine *created = nullptr;
    {
        msvc6::UnwindGuard freeBlock([&] { msvc6::OperatorDelete(block); });
        if (block != nullptr)
            created = engine::IGuiEngine::Construct(block);
        freeBlock.Dismiss();
    }
    Current() = created;
    Current()->Init(IGfxEngine::Current(), resources::CGfxManager::Current(), guiSet, kGuiSetDialog, proc,
                    config::CConfigManager::Language());

    /* the client origin on the screen; the window size: the whole window in fullscreen, else the client area
     * (the original leaves the rectangle unset when the call fails; here it is zero) */
    POINT origin = {0, 0};
    VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &origin);
    RECT rectangle = {0, 0, 0, 0};
    if (config::CConfigManager::Fullscreen() != 0)
        VirtualScreen::GetWindowRect(util::SAppGlobals::MainWindow(), &rectangle);
    else
        VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rectangle);
    /* bug of the original kept (seen in the listing, not checked in the game): right and bottom go to Resize as the width and
     * height; with GetWindowRect they are screen coordinates, so the size is larger than the window by its origin */
    Current()->Resize(origin.x, origin.y, rectangle.right, rectangle.bottom);
    return true;
}

} /* namespace engine */

/* 0x4D70A0 (stdcall, one argument: the GUI set; ret 4; returns al) with the dialog procedure 0x543DB0 */
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc543DB0(void *guiSet)
{
    const bool created = engine::IGuiEngine::CreateCurrent(guiSet, &game::states::addons::CStateMD2Briefing::DialogProc /* 0x543DB0 */);
    S4R_NO_TAIL_JUMP();
    return created;
}

/* 0x4DF110 (stdcall, one argument: the GUI set; ret 4; returns al) with the dialog procedure 0x549870 */
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc549870(void *guiSet)
{
    const bool created = engine::IGuiEngine::CreateCurrent(guiSet, &game::states::addons::CStateXMD3Briefing::DialogProc /* 0x549870 */);
    S4R_NO_TAIL_JUMP();
    return created;
}
