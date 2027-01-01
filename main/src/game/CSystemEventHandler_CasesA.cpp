/* CSystemEventHandler_CasesA.cpp - cases 0x02, 0x0D, 0x14, 0x6C and 0x76 of the event switch of CSystemEventHandler (0x4E9F30).
 *
 * Each case is a plain C++ function that returns the value the original leaves in eax (0 or 1), or kJumpToDefaultBlock when the
 * original jumps to 0x4EA51C. The switch is in CSystemEventHandler_OnEvent.cpp.
 *
 * Callees: S4R_SaveJpegScreenshot, S4R_GetManualPath and S4R_ShowHtml are rebuilt; they are called by their rebuilt names. The
 * strings passed by value are destroyed by the callee (S4R_SaveJpegScreenshot and S4R_ShowHtml free their arguments), so the
 * cases release nothing themselves. Imports called directly: ClientToScreen (USER32, IAT 0x5C18A4) and
 * IGfxEngine::SetWindowPosition (GfxEngine, IAT 0x5C1188). The return values are 0 or 1 in al; the original's upper eax bits
 * are left over from its callees (bool returns) and are not reproduced.
 */

#include "game/CGameSettings.hpp"
#include "game/Screenshot.hpp"
#include "msvc6.h"
#include "Win32Imports.h"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/CEvn_Window.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CSystemEventHandler_CasesA.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

using engine::gfxengine::opengl::VirtualScreen;

namespace game {
namespace system_event {

namespace {

/* the wParam that case 0x14 and case 0x0D check (listing: cmp [ebx+8], 0x2C and 0x3F) */
constexpr unsigned kCase14RequiredWParam = 0x2C;
constexpr unsigned kCase0DRequiredWParam = 0x3F;
/* the lParam bit that case 0x14 tests (listing: test byte [ebx+0xC], 4) */
constexpr unsigned kCase14LParamFlag = 0x4;

} // namespace

/* 0x4EA54F (event 0x02) */
int32_t Case02(const engine::CEvn_Event *event)
{
    if (config::CConfigManager::Fullscreen() != 0)
        return 1;

    /* POINT of ClientToScreen: x at [ebp-0x18], y at [ebp-0x14] */
    int32_t clientOrigin[2] = {0, 0};
    /* the window handle is at +0x18, past the game's CEvn_Event: the CEvn_Window layout of the same record */
    void *window = reinterpret_cast<const engine::CEvn_Window *>(event)->hwnd;
    VirtualScreen::ClientToScreen(static_cast<HWND>(window), reinterpret_cast<POINT *>(clientOrigin));

    engine::IGfxEngine *graphics = engine::IGfxEngine::Current();
    if (graphics != nullptr)
        graphics->SetWindowPosition(clientOrigin[0], clientOrigin[1]);
    return kJumpToDefaultBlock;
}

/* 0x4EA022 (event 0x0D) */
int32_t Case0D(const engine::CEvn_Event *event)
{
    if (event->wParam != kCase0DRequiredWParam)
        return kJumpToDefaultBlock;

    /* the listing builds the empty parameter string first, then the manual's path is written into the second buffer, which is
     * not initialised before the call (it is the out argument of GetManualPath) */
    msvc6::MsvcString parameters;
    parameters.Init("");
    msvc6::MsvcString file;
    S4R_GetManualPath(&file);
    S4R_ShowHtml(file, parameters);
    return 1;
}

/* 0x4E9F72 (event 0x14) */
int32_t Case14(const engine::CEvn_Event *event)
{
    if (event->wParam != kCase14RequiredWParam)
        return kJumpToDefaultBlock;

    if (event->lParam & kCase14LParamFlag) {
        char &screenshotRequested = CGameStateHandler::ScreenshotRequested();
        screenshotRequested = (screenshotRequested == 0) ? 1 : 0;
        return 1;
    }

    msvc6::MsvcString name;
    name.Init("");
    S4R_SaveJpegScreenshot(name);
    return 0;
}

/* 0x4E9F92 (event 0x76) */
int32_t Case76(const engine::CEvn_Event *)
{
    return 1;
}

/* 0x4EA543 (event 0x6C) */
int32_t Case6C(const engine::CEvn_Event *)
{
    CGameStateHandler::QuitRequested() = 1;
    return 1;
}

} // namespace system_event
} // namespace game
