/* WindowLayout.cpp - see WindowLayout.hpp. */
#include "mainwindow/WindowLayout.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"

namespace editor::mainwindow {

RECT WindowLayout::VisibleRectangle(HWND window)
{
    RECT whole = {};
    GetWindowRect(window, &whole);
    using GetAttributeFunction = HRESULT(WINAPI *)(HWND, DWORD, void *, DWORD);
    const auto getAttribute = reinterpret_cast<GetAttributeFunction>(
        GetProcAddress(LoadLibraryA("dwmapi.dll"), "DwmGetWindowAttribute"));
    constexpr DWORD kExtendedFrameBounds = 9; /* DWMWA_EXTENDED_FRAME_BOUNDS */
    constexpr LONG kWidestBorder = 16;        /* more is not a border (scaled coordinates, say) */
    RECT seen = {};
    if (getAttribute == nullptr || getAttribute(window, kExtendedFrameBounds, &seen, sizeof seen) != S_OK)
        return whole;
    const LONG left = seen.left - whole.left, right = whole.right - seen.right, bottom = whole.bottom - seen.bottom;
    if (left < 0 || left > kWidestBorder || right < 0 || right > kWidestBorder || bottom < 0 || bottom > kWidestBorder)
        return whole;
    return seen;
}

void WindowLayout::Place(HWND window, const RECT &target)
{
    RECT whole = {};
    GetWindowRect(window, &whole);
    const RECT seen = VisibleRectangle(window);
    const LONG left = target.left - (seen.left - whole.left), top = target.top - (seen.top - whole.top);
    const LONG right = target.right + (whole.right - seen.right), bottom = target.bottom + (whole.bottom - seen.bottom);
    SetWindowPos(window, nullptr, left, top, right - left, bottom - top, SWP_NOZORDER | SWP_NOACTIVATE);
}

void WindowLayout::Arrange(HWND mainWindow)
{
    RECT work = {};
    if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0))
        return;
    const HWND settings = ToolSettingsWindow(), miniMap = MiniMapWindow(), selection = ToolSelectionWindow();

    /* the two dialogs of a fixed size give the column its width */
    LONG width = 0, settingsHeight = 0, miniMapHeight = 0;
    const HWND fixedSize[] = {settings, miniMap};
    for (const HWND dialog : fixedSize) {
        if (dialog == nullptr)
            continue;
        const RECT seen = VisibleRectangle(dialog);
        if (seen.right - seen.left > width)
            width = seen.right - seen.left;
        (dialog == settings ? settingsHeight : miniMapHeight) = seen.bottom - seen.top;
    }
    if (width == 0 && selection != nullptr) {
        const RECT seen = VisibleRectangle(selection);
        width = seen.right - seen.left;
    }

    if (settings != nullptr)
        Place(settings, {work.left, work.top, work.left + width, work.top + settingsHeight});
    if (miniMap != nullptr)
        Place(miniMap, {work.left, work.bottom - miniMapHeight, work.left + width, work.bottom});
    if (selection != nullptr)
        Place(selection, {work.left, work.top + settingsHeight, work.left + width, work.bottom - miniMapHeight});
    if (IsZoomed(mainWindow))
        ShowWindow(mainWindow, SW_SHOWNORMAL);
    Place(mainWindow, {work.left + width, work.top, work.right, work.bottom});
}

} // namespace editor::mainwindow
