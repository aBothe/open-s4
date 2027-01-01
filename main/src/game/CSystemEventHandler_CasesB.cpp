/* CSystemEventHandler_CasesB.cpp - case bodies of the event switch of CSystemEventHandler (0x4E9F30), see the header.
 * Ported here: the default forward 0x4EA51C, the event-0 case 0x4EA506, and the cases 0x19, 0x16, 0x03, 0x11 and 0x04.
 * Not ported: the other cases and the switch itself. The listener at 0x7B93D4 has no class yet; its vtable slot 2 takes
 * the event. The flags 0x7B8D58 and 0x6556E0 have no owner yet (names from their use, see below). */

#include "engine/CEvn_Window.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "msvc6.h"
#include "game/CGameStateHandler_Render.hpp"
#include "Win32Imports.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ScreenMode.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "util/SAppGlobals.hpp"
#include "msvc6_string.h"
#include "game/CSystemEventHandler_CasesB.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

using engine::gfxengine::opengl::VirtualScreen;

namespace game {
namespace system_event {

namespace {

/* the listener (0x7B93D4): the current state gets the events the switch does not handle (HandleEvent, slot 2) */
::game::states::CGameState *Listener()
{
    return ::game::states::CGameState::Current();
}

/* the flag of case 0x19 (0x7B8D58): read there, cleared when the "netgame" value differs; its meaning is not known */
int32_t &CommandLineFlag()
{
    return ::game::states::lobby::CStateLobbyMultiplayerType::Flag();
}

/* the flag of case 0x16 (0x6556E0): 1 after a non-zero wParam, 0 after a zero one. Meaning is a guess from WM_ACTIVATE */
uint8_t &WindowActiveFlag()
{
    static uint8_t active = 1; /* 0x006556E0 */
    return active;
}

/* the render configuration the game hands to GfxEngine (0x7B9398); the same block as the static RenderConfig in
 * CGameStateHandler_Render.cpp */
::engine::SGfxRenderConfiguration &GameRenderConfiguration()
{
    return ::game::CGameStateHandler::RenderConfiguration();
}

/* SW_MINIMIZE, the argument of ShowWindow in case 0x16 */
const int kShowMinimized = 6;

/* the texts of the error box of case 0x03 (0x6555EC and the caption 0x651AB4; the text is not read here) */
const char *RenderErrorText()
{
    return "Error re-initializing Graphic Interface!\nFehler beim Initialisieren der Grafikausgabe!";
}
const char *RenderErrorCaption()
{
    return "S4";
}

/* the "???" text the case 0x19 compares with (the literal at 0x65564C) */
const char kQuestionMarks[] = "???";

/* a std::string of the listing: its fields are set and the text is assigned (no _Tidy call, as the original does). The
 * allocator byte gets the caller's byte in the original; MSVCP60 never reads the allocator, so it is 0 here */
void AssignQuestionMarks(msvc6::MsvcString &text)
{
    text.allocator = 0;
    text.ptr = NULL;
    text.len = 0;
    text.res = 0;
    text.Assign(kQuestionMarks, 3);
}

/* the wParam of the event and the window handle of a window event */
uint32_t EventWParam(const uint8_t *event)
{
    return reinterpret_cast<const ::engine::CEvn_Event *>(event)->wParam;
}
HWND EventWindow(const uint8_t *event)
{
    return static_cast<HWND>(static_cast<const ::engine::CEvn_Window *>(reinterpret_cast<const ::engine::CEvn_Event *>(event))->hwnd);
}

/* a RECT of GetClientRect / GetWindowRect with all four edges zero */
bool IsEmptyRectangle(const RECT &rectangle)
{
    return rectangle.bottom == 0 && rectangle.left == 0 && rectangle.right == 0 && rectangle.top == 0;
}

} // namespace

/* 0x4EA51C: the listener's vtable slot 2 (thiscall, one argument: the event). Without a listener the listing returns al = 0 */
uint32_t CaseDefault(const uint8_t *event)
{
    ::game::states::CGameState *const listener = Listener();
    if (!listener)
        return 0;
    return listener->HandleEvent(reinterpret_cast<const engine::CEvn_Event *>(event)) ? 1u : 0u;
}

/* 0x4EA506: the case of event type 0. The configuration files are reloaded on the message 0x9C49, then the forward runs */
uint32_t CaseZero(const uint8_t *event)
{
    if ((EventWParam(event) & 0xFFFF) == 0x9C49)
        S4R_LoadConfigFiles();
    return CaseDefault(event);
}

/* 0x4EA58C: CStateGame::Begin on the current game; then, while the flag 0x7B8D58 is set, the config value
 * [COMMANDLINE] netgame (vtable slot 5 of the config manager, default "???") is compared with "???". The result strings
 * are released in the listing's order: the value, the default, the compare text. The listing's exception frame (states
 * 0xC to 0xE) that would release them on a throw is not reproduced. */
uint32_t Case19(const uint8_t *)
{
    ::game::states::game::CStateGame *state = ::game::states::game::CStateGame::Current();
    if (!state)
        return 1;
    S4R_CStateGame_Begin(state);
    if (CommandLineFlag() == 0)
        return 1;

    msvc6::MsvcString compareText;
    AssignQuestionMarks(compareText);
    msvc6::MsvcString defaultText;
    AssignQuestionMarks(defaultText);

    /* the config manager's vtable slot 5: GetString(out, section, key, default), thiscall; returns out */
    ::config::CConfigManager *config = ::config::CConfigManager::Current();
    msvc6::MsvcString value; /* the out buffer: the callee constructs it */
    msvc6::MsvcString *valuePointer =
        config->GetString(&value, "COMMANDLINE", "netgame", &defaultText);
    const bool differs = *valuePointer != compareText;

    value.ReleaseShared();
    defaultText.ReleaseShared();
    compareText.ReleaseShared();

    if (differs) {
        CommandLineFlag() = 0;
        S4R_SaveGameSettings();
    }
    return 1;
}

/* 0x4EA6F8: wParam 0 (the window is deactivated): in fullscreen the main window is minimized; the flag 0x6556E0 is cleared.
 * Otherwise the flag is set and, with both engines present, the GUI engine is resized to -1, -1, -1, -1 */
uint32_t Case16(const uint8_t *event)
{
    if (EventWParam(event) == 0) {
        if (::config::CConfigManager::Fullscreen() != 0)
            ShowWindow(util::SAppGlobals::MainWindow(), kShowMinimized);
        WindowActiveFlag() = 0;
        return 1;
    }
    WindowActiveFlag() = 1;
    if (!::engine::IGfxEngine::Current())
        return 1;
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    if (!gui)
        return 1;
    gui->Resize(-1, -1, -1, -1);
    return 1;
}

/* 0x4EA758: only in windowed mode (Fullscreen 0) and with a non-empty client rectangle. The window's client origin and
 * rectangle are sent as event 0x272 (wParam = pointer to the rectangle) through the event engine. Then the render
 * configuration block (0x7B9398) takes the origin (x, y), the size (right - left, bottom - top) and fullscreen 0, and
 * the engine rebuilds its environment; a false answer shows the error box and exits. The GUI engine is resized to
 * -1, -1, -1, -1, and the listener gets the event through CaseDefault. The listing passes the listener (not the
 * CStateGame) as the object of CStateGame::UpdateView (ECX is not set again) and returns 0 without a listener. */
uint32_t Case03(const uint8_t *event)
{
    if (::config::CConfigManager::Fullscreen() != 0)
        return CaseDefault(event);

    const HWND window = EventWindow(event);
    POINT origin = {0, 0};
    VirtualScreen::ClientToScreen(window, &origin);
    RECT rectangle = {0, 0, 0, 0};
    VirtualScreen::GetClientRect(window, &rectangle);
    if (IsEmptyRectangle(rectangle))
        return CaseDefault(event);

    ::engine::CEvn_Event message(0x272, (unsigned)(uintptr_t)&rectangle, 0);
    ::engine::IEventEngine::Current()->SendAMessage(message);

    ::engine::IGfxEngine *gfx = ::engine::IGfxEngine::Current();
    if (!gfx)
        return CaseDefault(event);

    ::engine::SGfxRenderConfiguration &configuration = GameRenderConfiguration();
    configuration.x = origin.x;
    configuration.y = origin.y;
    configuration.width = rectangle.right - rectangle.left;
    configuration.height = rectangle.bottom - rectangle.top;
    configuration.fullscreen = false;
    if (!gfx->RebuildRenderEnvironment(configuration)) {
        MessageBoxA(util::SAppGlobals::MainWindow(), RenderErrorText(), RenderErrorCaption(), MB_ICONWARNING);
        crt_exit(0);
    }

    if (::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current())
        gui->Resize(-1, -1, -1, -1);
    void *listener = Listener();
    if (!listener)
        return 0;
    if (::game::states::game::CStateGame::Current())
        S4R_CStateGame_UpdateView(reinterpret_cast<::game::states::game::CStateGame *>(listener));
    return CaseDefault(event);
}

/* 0x4EA8CC: SetGuiGfxMode(-1) (cdecl). The window's client origin on the screen and its rectangle (the window rectangle
 * in fullscreen, otherwise the client rectangle) give Resize(origin x, origin y, right, bottom) on the GUI engine */
uint32_t Case11(const uint8_t *event)
{
    S4R_SetGuiGfxMode(::engine::ScreenMode::kUnchanged);

    const HWND window = EventWindow(event);
    POINT origin = {0, 0};
    VirtualScreen::ClientToScreen(window, &origin);
    RECT rectangle = {0, 0, 0, 0};
    if (::config::CConfigManager::Fullscreen() != 0)
        VirtualScreen::GetWindowRect(window, &rectangle);
    else
        VirtualScreen::GetClientRect(window, &rectangle);

    if (::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current())
        gui->Resize(origin.x, origin.y, rectangle.right, rectangle.bottom);
    return 1;
}

/* 0x4EA947: PostQuitMessage(0) (USER32, stdcall, an import) */
uint32_t Case04(const uint8_t *)
{
    winapi::user32::PostQuitMessage(0);
    return 1;
}

} // namespace system_event
} // namespace game
