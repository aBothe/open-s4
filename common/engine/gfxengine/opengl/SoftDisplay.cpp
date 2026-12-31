/* SoftDisplay.cpp - see SoftDisplay.hpp. */
#include "engine/gfxengine/opengl/SoftDisplay.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

namespace engine::gfxengine::opengl {

SoftDisplay &SoftDisplay::Instance()
{
    /* no constructor code and no destructor: nothing runs at load or unload */
    static SoftDisplay display;
    return display;
}

void SoftDisplay::RemoveDirectDraw()
{
    if (--directDraws != 0)
        return;
    Unwatch();
    /* the virtual screen stays: the game removes and makes DirectDraw again to change the mode, and sizes its window
       in between */
}

void SoftDisplay::SetCooperativeLevel(HWND hwnd, bool exclusive)
{
    if (hwnd != NULL)
        window = hwnd;
    fullscreen = exclusive;
    if (fullscreen) {
        SetProcessDPIAware(); /* window and mouse coordinates are then the pixels of the display mode */
        Watch();
        CoverScreen();
    } else if (hwnd != NULL) {
        VirtualScreen::Disable(); /* a windowed game; the hardware probe passes no window */
    }
}

bool SoftDisplay::SetDisplayMode(uint32_t width, uint32_t height)
{
    /* borderless: the desktop keeps its mode, the picture of this size is scaled into it */
    if (window == NULL || width == 0 || height == 0)
        return false;
    VirtualScreen::Enable(window, width, height);
    CoverScreen();
    Watch();
    return true;
}

void SoftDisplay::Watch()
{
    if (window == NULL || watched == window)
        return;
    Unwatch();
    watched = window;
    gameProc = reinterpret_cast<WNDPROC>(
        SetWindowLongA(window, GWL_WNDPROC, reinterpret_cast<LONG>(&SoftDisplay::WindowProc)));
}

void SoftDisplay::Unwatch()
{
    /* only while our procedure is still the window's: a later subclass keeps calling it */
    if (watched != NULL && GetWindowLongA(watched, GWL_WNDPROC) == reinterpret_cast<LONG>(&SoftDisplay::WindowProc)) {
        SetWindowLongA(watched, GWL_WNDPROC, reinterpret_cast<LONG>(gameProc));
        watched = NULL;
    }
    active = true;
}

void SoftDisplay::Activate(bool on)
{
    /* the mode change and the window calls send messages back here; `active` is set first */
    if (on == active || !fullscreen)
        return;
    active = on;
    if (on) {
        ShowWindow(watched, SW_RESTORE);
        CoverScreen();
        Show();
    } else {
        SetWindowPos(watched, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        ShowWindow(watched, SW_MINIMIZE);
    }
}

LRESULT CALLBACK SoftDisplay::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    SoftDisplay &display = Instance();
    if (message == WM_ACTIVATEAPP)
        display.Activate(wParam != 0);
    lParam = VirtualScreen::MouseParameter(message, lParam);
    return CallWindowProcA(display.gameProc, hwnd, message, wParam, lParam);
}

void SoftDisplay::CoverScreen()
{
    if (window == NULL || !fullscreen || !active)
        return;
    /* a hidden window stays hidden here and is shown by SetWindowPos: a window made visible by its style bits alone
       gets no taskbar button */
    const LONG visible = GetWindowLongA(window, GWL_STYLE) & WS_VISIBLE;
    SetWindowLongA(window, GWL_STYLE, static_cast<LONG>(WS_POPUP) | visible);
    SetWindowPos(window, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
                 SWP_FRAMECHANGED | SWP_SHOWWINDOW);
}

void SoftDisplay::SetClipperWindow(HWND hwnd)
{
    if (window == NULL) {
        window = hwnd;
        if (fullscreen)
            Watch();
    }
}

uint32_t SoftDisplay::Width() const
{
    return VirtualScreen::Enabled() ? VirtualScreen::Width() : static_cast<uint32_t>(GetSystemMetrics(SM_CXSCREEN));
}

uint32_t SoftDisplay::Height() const
{
    return VirtualScreen::Enabled() ? VirtualScreen::Height() : static_cast<uint32_t>(GetSystemMetrics(SM_CYSCREEN));
}

void SoftDisplay::Forget(const SoftSurface *surface)
{
    if (primary == surface)
        primary = NULL;
}

void SoftDisplay::Written(const SoftSurface *surface)
{
    if (surface != primary)
        return;
    dirty = true;
    if (frameDepth == 0)
        Show();
}

void SoftDisplay::EndFrame()
{
    if (--frameDepth == 0 && dirty)
        Show();
}

void SoftDisplay::Show()
{
    dirty = false;
    if (primary != NULL && window != NULL && active)
        presenter.Show(window, *primary);
}

} // namespace engine::gfxengine::opengl
