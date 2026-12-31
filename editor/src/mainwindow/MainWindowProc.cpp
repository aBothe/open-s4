/* MainWindowProc.cpp - 0x406550, see MainWindowLargeFunctions.hpp. */
#include "mainwindow/MainWindowLargeFunctions.hpp"

#include "Original.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "WindowMessage.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor::mainwindow {

namespace {

/* the class (and title) of the map view window, filled at run time */
const char *MapViewClassName() { return ::editor::application::SecondWindowClassBuffer(); }

LONG Height(const RECT &rectangle) { return rectangle.bottom - rectangle.top; }

/* places the map view between the tool bar and the status bar */
void PlaceMapView(const RECT &client, LONG toolBarHeight, LONG statusBarHeight)
{
    SetWindowPos(MapViewWindow(), nullptr, client.left, client.top + toolBarHeight, client.right - client.left,
                 client.bottom - client.top - statusBarHeight - toolBarHeight, SWP_NOOWNERZORDER);
}

void Create(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    /* the instance is the global of the language module (0x46CE6C) */
    MapViewWindow() = CreateWindowExA(WS_EX_CLIENTEDGE, MapViewClassName(), MapViewClassName(), WS_CHILD | WS_VISIBLE,
                                      client.left, client.top, client.right - client.left, client.bottom - client.top,
                                      window, nullptr, LanguageModule(), nullptr);
    RECT toolBar;
    GetWindowRect(ToolBarWindow(), &toolBar);
    const LONG toolBarHeight = Height(toolBar) - 3;
    RECT statusBar;
    GetWindowRect(StatusBarWindow(), &statusBar);
    PlaceMapView(client, toolBarHeight, Height(statusBar));
}

void Moved(HWND window)
{
    if (IsZoomed(window) || IsIconic(window))
        return;
    RECT rectangle;
    GetWindowRect(window, &rectangle);
    UserSettings().mainWindowLeft = rectangle.left;
    UserSettings().mainWindowTop = rectangle.top;
    if (MapViewWindow() == nullptr)
        return;
    POINT origin = {0, 0};
    ClientToScreen(MapViewWindow(), &origin);
    /* GfxEngine.dll IGfxEngine::SetWindowPosition */
    ::editor::imports::gfxengine::SetWindowPosition()(GfxEngineObject(), origin.x, origin.y);
}

void Sized(HWND window, WPARAM sizeType)
{
    SendMessageA(ToolBarWindow(), WM_USER + 0x21 /* TB_AUTOSIZE */, 0, 0);
    SizeChangeByte() = 0;
    SendMessageA(StatusBarWindow(), WM_SIZE, 0, 0);
    RedrawRequested() = 1;

    RECT toolBar;
    GetWindowRect(ToolBarWindow(), &toolBar);
    const LONG toolBarHeight = Height(toolBar) - 3;
    RECT statusBar;
    GetWindowRect(StatusBarWindow(), &statusBar);
    RECT client;
    GetClientRect(window, &client);
    PlaceMapView(client, toolBarHeight, Height(statusBar));

    if (sizeType == SIZE_MAXIMIZED)
        UserSettings().mainWindowMaximized = 1;
    else if (sizeType == SIZE_RESTORED)
        UserSettings().mainWindowMaximized = 0;
    if (!IsIconic(window) && !IsZoomed(window)) {
        RECT rectangle;
        GetWindowRect(window, &rectangle);
        UserSettings().mainWindowWidth = rectangle.right - rectangle.left;
        UserSettings().mainWindowHeight = rectangle.bottom - rectangle.top;
    }
    WindowSizeChanged() = 1;
}

} // namespace

LRESULT WINAPI MainWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE:
        Create(window);
        return 0;
    case WM_DESTROY:
        DestroyWindow(MapViewWindow());
        PostQuitMessage(0);
        return 0;
    case WM_MOVE:
        Moved(window);
        return 0;
    case WM_SIZE:
        Sized(window, wParam);
        return 0;
    case WM_ACTIVATE:
        if (wParam > 0 && wParam <= 2)
            RedrawRequested() = 1;
        return 0;
    case WM_CLOSE:
        SendMessageA(MapViewWindow(), WM_CLOSE, 0, 0);
        return 0;
    case WindowMessage::Notify:
    case WindowMessage::Command:
    case WM_MOUSEWHEEL: /* the wheel goes to the window with the focus; the map view zooms */
        SendMessageA(MapViewWindow(), message, wParam, lParam);
        return 0;
    case WM_ENTERMENULOOP:
        InMenuLoop() = 1;
        return 0;
    case WM_EXITMENULOOP:
        InMenuLoop() = 0;
        return 0;
    case WM_ENTERSIZEMOVE:
        InSizeMove() = 1;
        return 0;
    case WM_EXITSIZEMOVE:
        InSizeMove() = 0;
        return 0;
    default:
        return DefWindowProcA(window, message, wParam, lParam);
    }
}

} // namespace editor::mainwindow
