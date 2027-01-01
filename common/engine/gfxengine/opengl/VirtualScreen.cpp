/* VirtualScreen.cpp - see VirtualScreen.hpp. */
#include "engine/gfxengine/opengl/VirtualScreen.hpp"
#include <windowsx.h>
#include "engine/gfxengine/opengl/ScaledCursor.hpp"
#include "util/Log.hpp"

/* GameStart.cpp */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl {

namespace {

/* the pixel of `to` that holds the middle of pixel `value` of `from`. Going to the larger side and back returns the
   value, which the scrolling needs: it puts the cursor somewhere and measures from there */
int Scale(int value, int from, int to)
{
    if (value < 0)
        value = 0;
    else if (value >= from)
        value = from - 1;
    return (2 * value + 1) * to / (2 * from); /* screen sizes: far below the 32 bit range */
}

} /* namespace */

void VirtualScreen::Enable(HWND hwnd, uint32_t width, uint32_t height)
{
    window = hwnd;
    screenWidth = width;
    screenHeight = height;
    windowWidth = static_cast<int>(width);
    windowHeight = static_cast<int>(height);
    const RECT picture = Picture();
    /* the test scripts read this line (tools\test\common.ps1) */
    S4R_Log("virtual screen %u x %u shown at %d,%d size %d x %d", width, height, picture.left, picture.top,
            picture.right - picture.left, picture.bottom - picture.top);
    ScaledCursor::Refresh(window);
}

void VirtualScreen::Disable()
{
    if (window != NULL)
        S4R_Log("virtual screen off");
    window = NULL;
}

RECT VirtualScreen::Picture()
{
    const int desktopWidth = GetSystemMetrics(SM_CXSCREEN), desktopHeight = GetSystemMetrics(SM_CYSCREEN);
    if (stretched)
        return {0, 0, desktopWidth, desktopHeight};
    int width = desktopWidth, height = MulDiv(desktopWidth, screenHeight, screenWidth);
    if (height > desktopHeight) {
        height = desktopHeight;
        width = MulDiv(desktopHeight, screenWidth, screenHeight);
    }
    const int left = (desktopWidth - width) / 2, top = (desktopHeight - height) / 2;
    return {left, top, left + width, top + height};
}

POINT VirtualScreen::ToGame(POINT desktop)
{
    const RECT picture = Picture();
    return {Scale(desktop.x - picture.left, picture.right - picture.left, screenWidth),
            Scale(desktop.y - picture.top, picture.bottom - picture.top, screenHeight)};
}

POINT VirtualScreen::ToDesktop(POINT game)
{
    const RECT picture = Picture();
    return {picture.left + Scale(game.x, screenWidth, picture.right - picture.left),
            picture.top + Scale(game.y, screenHeight, picture.bottom - picture.top)};
}

BOOL VirtualScreen::GetCursorPos(POINT *point)
{
    if (!::GetCursorPos(point))
        return FALSE;
    if (Enabled())
        *point = ToGame(*point);
    return TRUE;
}

BOOL VirtualScreen::SetCursorPos(int x, int y)
{
    if (!Enabled())
        return ::SetCursorPos(x, y);
    const POINT desktop = ToDesktop({x, y});
    return ::SetCursorPos(desktop.x, desktop.y);
}

BOOL VirtualScreen::ClientToScreen(HWND hwnd, POINT *point)
{
    return Enabled() && hwnd == window ? TRUE : ::ClientToScreen(hwnd, point);
}

BOOL VirtualScreen::ScreenToClient(HWND hwnd, POINT *point)
{
    return Enabled() && hwnd == window ? TRUE : ::ScreenToClient(hwnd, point);
}

BOOL VirtualScreen::GetClientRect(HWND hwnd, RECT *rectangle)
{
    if (!Enabled() || hwnd != window)
        return ::GetClientRect(hwnd, rectangle);
    *rectangle = {0, 0, windowWidth, windowHeight};
    return TRUE;
}

BOOL VirtualScreen::GetWindowRect(HWND hwnd, RECT *rectangle)
{
    if (!Enabled() || hwnd != window)
        return ::GetWindowRect(hwnd, rectangle);
    return GetClientRect(hwnd, rectangle);
}

BOOL VirtualScreen::SetWindowPos(HWND hwnd, HWND after, int x, int y, int width, int height, UINT flags)
{
    if (!Enabled() || hwnd != window)
        return ::SetWindowPos(hwnd, after, x, y, width, height, flags);
    if (!(flags & SWP_NOSIZE)) {
        windowWidth = width;
        windowHeight = height;
    }
    return TRUE;
}

LPARAM VirtualScreen::MouseParameter(UINT message, LPARAM lParam)
{
    /* the wheel messages carry screen coordinates, the others the window's; both are the desktop's here */
    if (!Enabled() || message < WM_MOUSEFIRST || message > WM_MOUSELAST)
        return lParam;
    const POINT game = ToGame({GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
    return MAKELPARAM(game.x, game.y);
}

} // namespace engine::gfxengine::opengl
