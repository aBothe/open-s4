/* StartupNotice.cpp - see StartupNotice.hpp. */
#include "mainwindow/StartupNotice.hpp"

namespace editor::mainwindow {

bool &StartupNotice::Pending()
{
    static bool pending;
    return pending;
}

void StartupNotice::Draw(HWND window, HDC context)
{
    RECT client;
    GetClientRect(window, &client);
    FillRect(context, &client, GetSysColorBrush(COLOR_BTNFACE));
    SetBkMode(context, TRANSPARENT);
    SetTextColor(context, GetSysColor(COLOR_BTNTEXT));
    const HGDIOBJ previousFont = SelectObject(context, GetStockObject(DEFAULT_GUI_FONT));
    DrawTextA(context, "Initializing the map view...", -1, &client, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(context, previousFont);
}

} // namespace editor::mainwindow
