/* StartupNotice.hpp - the standalone editor only: what its window shows while the graphics and the map are loaded, in place
 * of the white background. */
#pragma once

#include <windows.h>

namespace editor::mainwindow {

class StartupNotice {
public:
    /* set when the window is first shown, cleared by the first timer tick */
    static bool &Pending();
    static void Draw(HWND window, HDC context);
};

} // namespace editor::mainwindow
