/* WindowLayout.hpp - WindowLayout: not in the original, the standalone editor's arrangement of its windows at start. A
 * column at the left of the work area holds the tool settings at the top, the minimap at the bottom and the tool
 * selection between them; the map window takes the rest. */
#pragma once

#include <windows.h>

namespace editor::mainwindow {

class WindowLayout {
public:
    static void Arrange(HWND mainWindow);

private:
    /* the rectangle of the frame that is seen, inside GetWindowRect by the invisible resize borders */
    static RECT VisibleRectangle(HWND window);
    /* moves and sizes a window so that its visible frame covers `target` */
    static void Place(HWND window, const RECT &target);
};

} // namespace editor::mainwindow
